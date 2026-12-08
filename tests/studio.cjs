// Run with node tests/studio.cjs. Set CHROME_PATH for a nonstandard Chromium install.
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {pathToFileURL} = require('node:url');
const {spawnSync} = require('node:child_process');

function mockDevice() {
  window.requests = [];
  window.fetch = async (url, options) => {
    if (url.startsWith('https://')) throw new Error('Weather offline in test');
    requests.push({url, options});
    if (url.startsWith('/eq?')) await new Promise(resolve => window.finishSample = resolve);
    return new Response('OK');
  };
}

async function checkStudio() {
  function check(condition, message) { if (!condition) throw new Error(message); }
  function byteAt(frame, x, y) { return (frame.xbm[y * 16 + (x >> 3)] >> (x & 7)) & 1; }
  // 1x8 GIF: on disk the interlace passes contain four black then four white pixels.
  const header = [71,73,70,56,57,97,1,0,8,0,128,0,0,0,0,0,255,255,255];
  const codes = [4,0,4,0,4,0,4,0,4,1,4,1,4,1,4,1,5];
  const packed = [];
  let bit = 0;
  for (const code of codes) for (let i = 0; i < 3; i++, bit++)
    packed[bit >> 3] = (packed[bit >> 3] || 0) | ((code >> i & 1) << (bit & 7));
  const record = [44,0,0,0,0,1,0,8,0,64,2,packed.length,...packed,0];
  const gif = [...header,...Array.from({length:60}, () => record).flat(),44,0,59];
  const decoded = parseGIF(Uint8Array.from(gif).buffer);
  check(decoded.length === 60, '60-frame cap');
  for (let row = 0; row < 8; row++)
    check(byteAt(decoded[0], 64, row * 8 + 4) === row % 2, 'Interlace row ' + row);

  document.getElementById('txt').value = 'Hello';
  await sendTxt();
  check(requests.at(-1).url.startsWith('/text?t=Hello'), 'ASCII banner');
  document.getElementById('txt').value = 'শুভ সকাল';
  for (const scroll of [true, false]) {
    document.getElementById('scr').checked = scroll;
    await sendTxt();
    const sent = requests.at(-1), url = new URL(sent.url, location.href);
    check(url.pathname.endsWith('/raster') && url.searchParams.get('s') === String(+scroll), 'Bengali mode');
    const bytes = new Uint8Array(await sent.options.body.get('bitmap').arrayBuffer());
    check(bytes.length === Math.ceil(+url.searchParams.get('w') / 8) * 64 && bytes.some(Boolean), 'Bengali pixels');
  }
  document.getElementById('npt').value = 'আমার গান';
  document.getElementById('npa').value = 'শিল্পী';
  await sendNP();
  check(requests.at(-1).url.includes('kind=media'), 'Bengali Now Playing');

  const buttons = Array.from(document.querySelectorAll('button'));
  for (const [name, url] of [['Firefly','/mood?v=24'], ['Aperture','/mood?v=25'],
    ['Giggle','/mood?v=26'], ['Hello Wave','/mood?v=27'], ['Wireframe Cube','/fx?t=3'],
    ['Pixel Train','/fx?t=4'], ['Flip Clock','/mode?m=flipclock'], ['Rain Window','/fx?t=5'],
    ['Pixel Aquarium','/aquarium'], ['Feed fish','/feedfish'], ['Lunar Lander','/lander'], ['Thrust','/thrust']]) {
    const button = buttons.find(b => b.textContent === name);
    check(button && !button.hidden, name + ' available');
    button.click(); await controls;
    check(requests.at(-1).url === url, name + ' control');
  }
  check(current === '/lander' && document.getElementById('feedFish').hidden, 'Lander owns its controls');
  document.body.dispatchEvent(new KeyboardEvent('keydown', {code:'Space', bubbles:true, cancelable:true}));
  await controls;
  check(requests.at(-1).url === '/thrust', 'Space fires thruster');
  for (const button of document.querySelectorAll('[aria-labelledby="lookLabel"] button')) {
    button.click(); await controls;
    check(requests.at(-1).url === '/look?d=' + button.textContent.toLowerCase(), 'Lookout direction');
  }

  await cmd('/snake');
  check(document.getElementById('burn').hidden, 'Leave Lander');
  const input = document.getElementById('txt');
  const arrow = () => new KeyboardEvent('keydown', {key:'ArrowLeft', bubbles:true, cancelable:true});
  check(input.dispatchEvent(arrow()), 'Arrows must move the caret');
  check(!document.body.dispatchEvent(arrow()), 'Game must consume arrows');
  await controls;
  check(requests.at(-1).url === '/dir?d=2', 'Game direction');

  const track = {stopped:false, stop() { this.stopped = true; }};
  const stream = {getTracks:() => [track], getAudioTracks:() => [track]};
  Object.defineProperty(navigator, 'mediaDevices', {value:{getUserMedia:async () => stream}});
  window.AudioContext = class {
    async resume() {}
    createAnalyser() { return {frequencyBinCount:64, getByteFrequencyData() {}}; }
    createMediaStreamSource() { return {connect() {}, disconnect() {}}; }
  };
  await startMic();
  await new Promise(resolve => setTimeout(resolve, 240));
  check(requests.filter(r => r.url.startsWith('/eq?')).length === 1, 'EQ backpressure');
  const switchToClock = cmd('/mode?m=clock');
  check(track.stopped, 'Release microphone on switch');
  window.finishSample();
  await switchToClock;
  await new Promise(resolve => setTimeout(resolve, 140));
  check(requests.at(-1).url === '/mode?m=clock', 'Stale EQ after Clock');
  document.body.textContent = 'STUDIO_TEST_PASSED';
}

const chrome = [process.env.CHROME_PATH, 'C:/Program Files/Google/Chrome/Application/chrome.exe',
  'C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', '/usr/bin/chromium',
  '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'].find(p => p && fs.existsSync(p));
if (!chrome) throw new Error('Set CHROME_PATH to a Chromium browser');
const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'oled-studio-'));
try {
  const source = fs.readFileSync(path.join(__dirname, '../src/web_ui.h'), 'utf8');
  const html = source.match(/<!DOCTYPE html>[\s\S]*?<\/html>/)[0]
    .replace('<script>', '<script>(' + mockDevice + ')();</script><script>')
    .replace('</body>', '<script>(' + checkStudio + ')().catch(e => document.body.textContent = "FAILED " + e.stack);</script></body>');
  const page = path.join(dir, 'test.html');
  fs.writeFileSync(page, html);
  const result = spawnSync(chrome, ['--headless', '--disable-gpu', '--disable-background-networking',
    '--user-data-dir=' + path.join(dir, 'profile'), '--dump-dom', '--virtual-time-budget=2000',
    pathToFileURL(page).href], {encoding:'utf8', timeout:45000, windowsHide:true});
  if (!result.stdout?.includes('<body>STUDIO_TEST_PASSED</body>'))
    throw new Error(result.error?.message || result.stdout?.match(/<body>FAILED[\s\S]*?<\/body>/)?.[0]
      || result.stderr?.slice(-1200) || 'Browser did not finish the test');
  console.log('Studio passed: GIF, shaped text, keyboard, stream pacing and microphone release.');
} finally {
  if (path.dirname(dir) === os.tmpdir() && path.basename(dir).startsWith('oled-studio-'))
    fs.rmSync(dir, {recursive:true, force:true, maxRetries:5, retryDelay:200});
}
