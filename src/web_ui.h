#pragma once
#include <pgmspace.h>

const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>ESP32-S3 OLED Studio</title>
<style>
  :root{--bg:#0b0d12;--card:#151922;--bd:#232a38;--acc:#2563eb;--acc2:#0ea5e9;--txt:#f1f5f9;--mut:#94a3b8}
  *{box-sizing:border-box}
  body{font-family:system-ui,-apple-system,sans-serif;background:var(--bg);color:var(--txt);max-width:500px;margin:0 auto;padding:14px}
  .hdr{position:sticky;top:0;z-index:9;background:rgba(11,13,18,.92);backdrop-filter:blur(8px);padding:8px 0 10px;border-bottom:1px solid var(--bd);margin-bottom:12px;display:flex;justify-content:space-between;align-items:center;gap:8px}
  .hdr h2{margin:0;font-size:17px;letter-spacing:.3px}
  .pill{font-size:12px;color:#7dd3fc;background:#0c233a;border:1px solid #1e3a5f;padding:4px 10px;border-radius:999px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;max-width:210px}
  .card{background:var(--card);border:1px solid var(--bd);border-radius:12px;padding:12px;margin-bottom:10px}
  .ttl{font-size:12px;text-transform:uppercase;letter-spacing:.7px;color:var(--mut);font-weight:700;margin-bottom:8px}
  .row{display:flex;flex-wrap:wrap;gap:6px}
  button{flex:1 1 22%;padding:9px 6px;border:1px solid #2b3446;border-radius:8px;background:#1e2433;color:var(--txt);font-size:13px;font-weight:500;cursor:pointer;transition:.12s}
  button:disabled{opacity:.5;cursor:default}
  p[hidden]{display:none}
  p{font-size:12px;color:var(--mut)}
  button:active{transform:scale(.96)}
  button.primary{background:linear-gradient(135deg,var(--acc),var(--acc2));border-color:transparent;color:#fff;font-weight:600}
  button.on{background:var(--acc);border-color:var(--acc2);color:#fff}
  input[type=text],input[type=number]{flex:1;min-width:110px;padding:8px 10px;border-radius:8px;border:1px solid var(--bd);background:#0d1017;color:#fff;font-size:13px}
  input[type=file]{width:100%;font-size:12px;color:var(--mut)}
  canvas{display:block;width:256px;height:128px;image-rendering:pixelated;background:#000;border:1px solid #334155;margin:10px auto 6px;border-radius:6px;touch-action:none}
  input[type=range]{width:100%;accent-color:var(--acc2)}
  label{font-size:12px;color:var(--mut);display:inline-flex;align-items:center;gap:5px;margin:4px 10px 0 0}
</style>
</head>
<body>
  <div class="hdr">
    <h2>ESP32-S3 OLED</h2>
    <div class="pill" id="st">Ready</div>
  </div>

  <div class="card">
    <div class="ttl">Modes & Dashboards</div>
    <div class="row">
      <button onclick="cmd('/mode?m=eyes',this)">Eyes</button>
      <button onclick="cmd('/mode?m=gif',this)">Photo / GIF</button>
      <button class="primary" onclick="cmd('/mode?m=clock',this)">Clock 12h</button>
      <button onclick="cmd('/mode?m=flipclock',this)">Flip Clock</button>
      <button onclick="cmd('/mode?m=aclock',this)">Analog</button>
      <button class="primary" onclick="cmd('/mode?m=hud',this)">Desk HUD</button>
      <button class="primary" onclick="showWeather(false,this)">Khulna Weather</button>
      <button onclick="showCrypto(this)">BTC / USD</button>
      <button onclick="cmd('/mode?m=playlist',this)">Desk Playlist</button>
      <button onclick="cmd('/mode?m=sys',this)">PC Monitor</button>
      <button onclick="cmd('/mode?m=media',this)">Now Playing</button>
      <button onclick="cmd('/blink',this)">Blink</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Robot Expressions</div>
    <div class="row">
      <button class="primary" onclick="cmd('/mood?v=auto',this)">Auto</button>
      <button onclick="cmd('/mood?v=24',this)">Firefly</button>
      <button onclick="cmd('/mood?v=25',this)">Aperture</button>
      <button onclick="cmd('/mood?v=26',this)">Giggle</button>
      <button onclick="cmd('/mood?v=27',this)">Hello Wave</button>
      <button onclick="cmd('/mood?v=0',this)">Normal</button>
      <button onclick="cmd('/mood?v=1',this)">Happy</button>
      <button onclick="cmd('/mood?v=2',this)">Angry</button>
      <button onclick="cmd('/mood?v=3',this)">Surprised</button>
      <button onclick="cmd('/mood?v=4',this)">Sleepy</button>
      <button onclick="cmd('/mood?v=5',this)">Love</button>
      <button onclick="cmd('/mood?v=6',this)">Dizzy</button>
      <button onclick="cmd('/mood?v=7',this)">Wink</button>
      <button onclick="cmd('/mood?v=8',this)">Sad</button>
      <button onclick="cmd('/mood?v=9',this)">Sus</button>
      <button onclick="cmd('/mood?v=10',this)">Scan</button>
      <button onclick="cmd('/mood?v=11',this)">Dead</button>
      <button onclick="cmd('/mood?v=12',this)">Star</button>
      <button onclick="cmd('/mood?v=13',this)">Money</button>
      <button onclick="cmd('/mood?v=14',this)">Cool</button>
      <button onclick="cmd('/mood?v=15',this)">Blush</button>
      <button onclick="cmd('/mood?v=16',this)">Cry</button>
      <button onclick="cmd('/mood?v=17',this)">Shock</button>
      <button onclick="cmd('/mood?v=18',this)">Error</button>
      <button onclick="cmd('/mood?v=19',this)">Charge</button>
      <button onclick="cmd('/mood?v=20',this)">Focus</button>
      <button onclick="cmd('/mood?v=21',this)">Silly</button>
      <button onclick="cmd('/mood?v=22',this)">Evil</button>
      <button onclick="cmd('/mood?v=23',this)">Radar</button>
    </div>
    <p id="lookLabel">Lookout &middot; Choose where the robot looks for three seconds.</p>
    <div class="row" role="group" aria-labelledby="lookLabel">
      <button onclick="cmd('/look?d=left',this)">Left</button>
      <button onclick="cmd('/look?d=up',this)">Up</button>
      <button onclick="cmd('/look?d=center',this)">Center</button>
      <button onclick="cmd('/look?d=down',this)">Down</button>
      <button onclick="cmd('/look?d=right',this)">Right</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Text Banner & Countdown</div>
    <div class="row">
      <input type="text" id="txt" placeholder="Message / &#2476;&#2494;&#2434;&#2482;&#2494;">
      <button class="primary" style="flex:0 0 68px" onclick="sendTxt()">Show</button>
    </div>
    <label><input type="checkbox" id="scr" checked> Scroll Banner</label>
    <div class="row" style="margin-top:8px">
      <input type="number" id="countdownMinutes" min="1" max="1440" value="10" aria-label="Countdown minutes">
      <button class="primary" onclick="startCountdown()">Start countdown</button>
      <button onclick="cmd('/timer?m=25',this)">25m Focus</button>
      <button onclick="cmd('/timer?m=5&kind=break',this)">5m Break</button>
      <button onclick="cmd('/timer?m=1',this)">1m Test</button>
    </div>
    <div class="row" style="margin-top:6px">
      <button onclick="cmd('/timerctl?a=pause')">Pause</button>
      <button onclick="cmd('/timerctl?a=resume')">Resume</button>
      <button onclick="cmd('/timerctl?a=reset')">Reset countdown</button>
      <button onclick="cmd('/mode?m=eyes',this)">Stop</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Stopwatch</div>
    <div class="row">
      <button class="primary" onclick="cmd('/stopwatch',this)">Start / Reset</button>
      <button onclick="cmd('/stopwatchctl?a=pause')">Pause</button>
      <button onclick="cmd('/stopwatchctl?a=resume')">Resume</button>
      <button onclick="cmd('/stopwatchctl?a=reset')">Reset</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Now Playing & Music EQ</div>
    <div class="row">
      <input type="text" id="npt" placeholder="Song / Video title">
      <input type="text" id="npa" placeholder="Artist" style="flex:.55">
      <button class="primary" style="flex:0 0 64px" onclick="sendNP()">Show</button>
    </div>
    <div class="row" style="margin-top:8px">
      <input type="file" id="aud" accept="audio/*">
      <button id="mic" onclick="startMic()">Mic EQ</button>
      <button onclick="stopEQ()">Stop EQ</button>
    </div>
    <p id="micHint" hidden>Live mic needs a secure connection. Choose an audio file for EQ here.</p>
    <audio id="player" controls style="width:100%;margin-top:8px;display:none"></audio>
  </div>

  <div class="card">
    <div class="ttl">Games & Screensavers (Arrows / Space)</div>
    <div class="row">
      <button class="primary" onclick="cmd('/pong',this)">Pong AI</button>
      <button class="primary" onclick="cmd('/dino',this)">Dino</button>
      <button onclick="cmd('/jump',this)">Jump</button>
      <button class="primary" onclick="cmd('/snake',this)">Snake</button>
      <button onclick="cmd('/fx?t=0',this)">Matrix</button>
      <button onclick="cmd('/fx?t=1',this)">Stars</button>
      <button onclick="cmd('/fx?t=2',this)">DVD</button>
      <button onclick="cmd('/fx?t=3',this)">Wireframe Cube</button>
      <button onclick="cmd('/fx?t=4',this)">Pixel Train</button>
      <button onclick="cmd('/fx?t=5',this)">Rain Window</button>
      <button onclick="cmd('/fx?t=6',this)">River Boat</button>
      <button onclick="cmd('/fx?t=7',this)">Cable Car</button>
      <button onclick="cmd('/fx?t=8',this)">Night City</button>
      <button onclick="cmd('/fx?t=9',this)">Rocket Launch</button>
      <button onclick="cmd('/fx?t=10',this)">Bicycle Ride</button>
      <button onclick="cmd('/fx?t=11',this)">Lighthouse</button>
      <button onclick="cmd('/aquarium',this)">Pixel Aquarium</button>
      <button id="feedFish" hidden onclick="cmd('/feedfish')">Feed fish</button>
      <button onclick="cmd('/lander',this)">Lunar Lander</button>
      <button id="burn" hidden onclick="cmd('/thrust')">Thrust</button>
    </div>
    <p id="flightHint" hidden>Tap Thrust or Space to brake. Touch down at speed 7 or below. Select Lunar Lander to restart.</p>
    <div class="row" style="margin-top:6px">
      <button onclick="cmd('/dir?d=3')">Up</button>
      <button onclick="cmd('/dir?d=1')">Down</button>
      <button onclick="cmd('/dir?d=2')">Left</button>
      <button onclick="cmd('/dir?d=0')">Right</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Desktop Pet</div>
    <div class="row">
      <button onclick="cmd('/pet?a=kind&v=dog',this)">Dog</button>
      <button onclick="cmd('/pet?a=kind&v=cat',this)">Cat</button>
      <button onclick="cmd('/pet?a=kind&v=rabbit',this)">Rabbit</button>
    </div>
    <div class="row">
      <button onclick="cmd('/pet?a=feed',this)">Feed</button>
      <button onclick="cmd('/pet?a=pet',this)">Pet</button>
      <button onclick="cmd('/pet?a=play',this)">Play</button>
      <button onclick="cmd('/pet?a=sleep',this)">Sleep</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Live Drawing Pad</div>
    <canvas id="pad" width="128" height="64"></canvas>
    <div class="row">
      <button onclick="clearPad()">Clear</button>
      <button class="primary" onclick="sendPad()">Send Now</button>
    </div>
  </div>

  <div class="card">
    <div class="ttl">Photo / GIF / Video Stream</div>
    <div class="row"><input type="file" id="f" accept="image/*"></div>
    <div style="margin-top:6px;font-size:12px;color:var(--mut)">
      Threshold: <span id="tv">128</span>
      <input type="range" id="th" min="20" max="235" value="128">
      <label><input type="checkbox" id="dith"> Dither</label>
      <label><input type="checkbox" id="inv"> Invert</label>
    </div>
    <canvas id="cv" width="128" height="64"></canvas>
    <div class="row"><button class="primary" onclick="upload()">Upload & Play</button></div>
    <div class="row" style="margin-top:8px">
      <input type="file" id="vid" accept="video/*">
      <button id="screen" onclick="startScreen()">Screen</button>
      <button onclick="stopVid()">Stop Video</button>
    </div>
    <p id="screenHint" hidden>For screen mirroring on Windows run <code>.\pc_monitor.ps1 -Mode screen</code>. You can also choose a video file.</p>
    <video id="vplay" muted playsinline style="width:100%;max-height:110px;margin-top:6px;display:none"></video>
  </div>

  <div class="card">
    <div class="ttl">Display Settings</div>
    <div style="font-size:12px;color:var(--mut)">
      Brightness: <input type="range" id="br" min="5" max="255" value="200" onchange="cmd('/cfg?b='+this.value)">
      GIF Speed: <input type="range" id="sp" min="30" max="250" value="100" onchange="cmd('/cfg?sp='+this.value)">
      <label><input type="checkbox" id="night" onchange="cmd('/cfg?night='+(this.checked?1:0))"> Night dimming (10 pm to 7 am, Dhaka)</label>
      <label><input type="checkbox" id="flp" onchange="cmd('/cfg?f='+(this.checked?1:0))"> Flip 180°</label>
    </div>
  </div>

<script>
const cv = document.getElementById('cv'), ctx = cv.getContext('2d');
const pad = document.getElementById('pad'), pctx = pad.getContext('2d');
const st = document.getElementById('st'), th = document.getElementById('th');
const dith = document.getElementById('dith'), inv = document.getElementById('inv');
let frames = [], rawFile = null, drawing = false, padDirty = false;
let session = 0, current = '', liveTimer, capture, micNode, fileURL;
let audioContext, playerSource, playerAnalyser;
let controls = Promise.resolve();
const video = document.getElementById('vplay'), player = document.getElementById('player');
for (const [button, api] of [['mic', 'getUserMedia'], ['screen', 'getDisplayMedia']]) {
  const available = window.isSecureContext && typeof navigator.mediaDevices?.[api] === 'function';
  document.getElementById(button).disabled = !available;
  document.getElementById(button + 'Hint').hidden = available;
}

function select(name) {
  ++session;
  current = name;
  document.getElementById('feedFish').hidden = name !== '/aquarium';
  document.getElementById('burn').hidden = document.getElementById('flightHint').hidden = name !== '/lander';
  clearTimeout(liveTimer);
  if (micNode) { micNode.disconnect(); micNode = null; }
  if (capture) { capture.getTracks().forEach(t => t.stop()); capture = null; }
  video.pause(); player.pause(); video.srcObject = null;
  if (fileURL) { URL.revokeObjectURL(fileURL); fileURL = null; }
  drawing = false;
  document.querySelectorAll('button.on').forEach(b => b.classList.remove('on'));
  return session;
}
window.addEventListener('pagehide', () => select(''));

async function request(url, options) {
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 10000);
  try {
    const r = await fetch(url, {...options, signal:controller.signal});
    if (!r.ok) throw new Error((await r.text()) || ('HTTP ' + r.status));
  } finally { clearTimeout(timeout); }
}
function command(id, url, options) {
  const run = controls.then(() => id === session ? request(url, options) : undefined);
  controls = run.catch(() => {});
  return run;
}
function report(id, error) {
  if (id === session) st.textContent = error.message || 'Request failed';
}
async function pump(id, interval, send) {
  if (id !== session) return;
  try { await send(); }
  catch (err) {
    if (id === session) { select(''); st.textContent = err.message; }
    return;
  }
  if (id === session) liveTimer = setTimeout(() => pump(id, interval, send), interval);
}

pctx.fillStyle = '#000'; pctx.fillRect(0, 0, 128, 64);

function padPos(e) {
  const r = pad.getBoundingClientRect();
  const pt = e.touches ? e.touches[0] : e;
  return [(pt.clientX - r.left) * 128 / r.width, (pt.clientY - r.top) * 64 / r.height];
}
function drawDot(e) {
  const [x, y] = padPos(e);
  pctx.fillStyle = '#fff';
  pctx.fillRect(Math.round(x)-1, Math.round(y)-1, 3, 3);
  padDirty = true;
}
pad.onpointerdown = e => { sendPad(); drawing = true; pad.setPointerCapture(e.pointerId); drawDot(e); };
pad.onpointermove = e => { if (drawing) drawDot(e); };
window.onpointerup = () => { drawing = false; };
function clearPad() { pctx.fillStyle = '#000'; pctx.fillRect(0, 0, 128, 64); sendPad(); }
async function sendPad() {
  padDirty = true;
  if (current === 'pad') return;
  const id = select('pad');
  try {
    await command(id, '/mode?m=live');
    pump(id, 140, () => {
      if (!padDirty) return;
      padDirty = false;
      return postFrames([{ delay: 100, xbm: padBitmap() }], '/live', id);
    });
  } catch (err) { if (id === session) { current = ''; report(id, err); } }
}
function padBitmap() {
  const d = pctx.getImageData(0, 0, 128, 64).data;
  const xbm = new Uint8Array(1024);
  for (let y = 0; y < 64; y++)
    for (let x = 0; x < 128; x++)
      if (d[(y*128+x)*4] > 127) xbm[y*16 + (x>>3)] |= (1 << (x&7));
  return xbm;
}

[th, dith, inv].forEach(el => el.oninput = () => {
  document.getElementById('tv').textContent = th.value;
  if (rawFile) decodeFile(rawFile);
});
document.getElementById('f').onchange = e => {
  rawFile = e.target.files[0];
  if (rawFile) decodeFile(rawFile);
  else { ++decodeVersion; frames = []; }
};

async function cmd(url, btn) {
  const path = url.split('?')[0];
  const selectsMode = !['/cfg', '/jump', '/dir', '/feedfish', '/thrust',
    '/timerctl', '/stopwatchctl'].includes(path);
  const id = selectsMode ? select(path) : session;
  try {
    await command(id, url);
    if (id !== session) return;
    if (btn && selectsMode) btn.classList.add('on');
    st.textContent = 'Ready';
  } catch (err) { report(id, err); }
}
function startCountdown() {
  const input = document.getElementById('countdownMinutes');
  const minutes = Number(input.value);
  if (!Number.isInteger(minutes) || minutes < 1 || minutes > 1440) {
    st.textContent = 'Enter 1 to 1440 minutes';
    return;
  }
  return cmd('/timer?m=' + minutes);
}
// The browser shapes Bengali conjuncts before packing the pixels for the SH1106.
function textBitmap(kind, title, artist, scroll) {
  const media = kind === 'media', height = media ? 36 : 64;
  const canvas = document.createElement('canvas');
  const pen = canvas.getContext('2d');
  const font = '16px "Nirmala UI", "Noto Sans Bengali", sans-serif';
  pen.font = font;
  let lines = media ? [title, artist] : [title];
  if (!media && !scroll) {
    lines = [''];
    for (const word of title.trim().split(/\s+/)) {
      const last = lines.length - 1, joined = [lines[last], word].filter(Boolean).join(' ');
      if (pen.measureText(word).width > 124) throw new Error('Enable Scroll Banner for long words');
      if (pen.measureText(joined).width <= 124) lines[last] = joined;
      else lines.push(word);
    }
    if (lines.length > 3) throw new Error('Enable Scroll Banner for this message');
  }
  const width = media || scroll
    ? Math.max(1, Math.ceil(Math.max(...lines.map(line => pen.measureText(line).width))) + 4)
    : 128;
  if (width > 1024) throw new Error('Text too long for the display. Shorten the message.');
  canvas.width = width; canvas.height = height;
  pen.font = font; pen.fillStyle = 'white';
  const lineHeight = media ? 18 : 20;
  lines.forEach((line, i) => {
    const x = media || scroll ? 2 : (width - pen.measureText(line).width) / 2;
    pen.fillText(line, x, (height - lines.length * lineHeight) / 2 + i * lineHeight + 14);
  });
  const rgba = pen.getImageData(0,0,width,height).data, stride = Math.ceil(width / 8);
  const bits = new Uint8Array(stride * height);
  for (let y = 0; y < height; y++)
    for (let x = 0; x < width; x++)
      if (rgba[(y * width + x) * 4 + 3] >= 96) bits[y * stride + (x >> 3)] |= 1 << (x & 7);
  return {width, bits};
}
async function sendRaster(kind, title, artist, scroll) {
  const id = select(kind);
  try {
    const {width,bits} = textBitmap(kind, title, artist, scroll);
    const fd = new FormData();
    fd.append('bitmap', new Blob([bits]), 'text.bin');
    await command(id, '/raster?kind=' + kind + '&w=' + width + '&s=' + Number(scroll),
                  {method:'POST', body:fd});
    if (id === session) st.textContent = 'Showing text';
  } catch (err) { report(id, err); }
}
function sendTxt() {
  const text = document.getElementById('txt').value;
  const scroll = document.getElementById('scr').checked;
  if (/[^\x20-\x7e]/.test(text)) return sendRaster('banner', text, '', scroll);
  return cmd('/text?t=' + encodeURIComponent(text) + '&s=' + Number(scroll));
}

function canvasToXBM() {
  const img = ctx.getImageData(0, 0, 128, 64), d = img.data;
  const cut = +th.value, useDith = dith.checked, doInv = inv.checked;
  const lum = new Float32Array(128 * 64);
  for (let i = 0; i < lum.length; i++) {
    const k = i * 4;
    lum[i] = 0.299*d[k] + 0.587*d[k+1] + 0.114*d[k+2];
  }
  const xbm = new Uint8Array(1024);
  for (let y = 0; y < 64; y++) {
    for (let x = 0; x < 128; x++) {
      const idx = y * 128 + x, oldP = lum[idx];
      let on = oldP >= cut;
      if (useDith) {
        const err = oldP - (on ? 255 : 0);
        if (x + 1 < 128) lum[idx + 1] += err * 7 / 16;
        if (y + 1 < 64) {
          if (x > 0) lum[idx + 127] += err * 3 / 16;
          lum[idx + 128] += err * 5 / 16;
          if (x + 1 < 128) lum[idx + 129] += err * 1 / 16;
        }
      }
      if (doInv) on = !on;
      if (on) xbm[y * 16 + (x >> 3)] |= (1 << (x & 7));
      const k = idx * 4, v = on ? 255 : 0;
      d[k] = d[k+1] = d[k+2] = v; d[k+3] = 255;
    }
  }
  ctx.putImageData(img, 0, 0);
  return xbm;
}

function drawFit(src, sw, sh) {
  ctx.fillStyle = '#000'; ctx.fillRect(0, 0, 128, 64);
  const s = Math.min(128 / sw, 64 / sh), dw = sw * s, dh = sh * s;
  ctx.drawImage(src, (128 - dw) / 2, (64 - dh) / 2, dw, dh);
}

function parseGIF(buf) {
  const b = new Uint8Array(buf);
  let p = 6;
  const gw = b[p] | (b[p+1]<<8), gh = b[p+2] | (b[p+3]<<8), pf = b[p+4]; p += 7;
  if (!gw || !gh || gw * gh > 4194304) throw new Error("GIF canvas too large or empty");
  const readCT = n => { const c = b.slice(p, p + 3*n); p += 3*n; return c; };
  const gct = (pf & 0x80) ? readCT(1 << ((pf & 7) + 1)) : null;
  const comp = document.createElement('canvas'); comp.width = gw; comp.height = gh;
  const cctx = comp.getContext('2d'), out = [];
  let delay = 100, trans = -1, disp = 0;

  while (p < b.length && out.length < 60) {
    const blk = b[p++];
    if (blk === 0x3B) break;
    if (blk === 0x21) {
      const lbl = b[p++];
      if (lbl === 0xF9) {
        const gpf = b[p+1]; disp = (gpf >> 2) & 7;
        delay = Math.max(30, (b[p+2] | (b[p+3]<<8)) * 10);
        trans = (gpf & 1) ? b[p+4] : -1;
      }
      while (b[p]) p += b[p] + 1;
      p++;
    } else if (blk === 0x2C) {
      const ix = b[p]|(b[p+1]<<8), iy = b[p+2]|(b[p+3]<<8);
      const iw = b[p+4]|(b[p+5]<<8), ih = b[p+6]|(b[p+7]<<8), ipf = b[p+8]; p += 9;
      if (!iw || !ih || ix + iw > gw || iy + ih > gh) throw new Error("Invalid GIF frame");
      const lct = (ipf & 0x80) ? readCT(1 << ((ipf & 7) + 1)) : gct;
      const minCode = b[p++], lzw = [];
      if (!lct || minCode < 2 || minCode > 8) throw new Error("Invalid GIF encoding");
      while (b[p]) { const sz = b[p++]; for (let i=0;i<sz;i++) lzw.push(b[p++]); }
      p++;
      const idx = lzwDecode(minCode, lzw, iw * ih);
      let prev = (disp === 3) ? cctx.getImageData(0, 0, gw, gh) : null;
      const img = cctx.getImageData(ix, iy, iw, ih), d = img.data;
      const rows = [];
      if (ipf & 0x40) {
        for (const [start, step] of [[0,8], [4,8], [2,4], [1,2]])
          for (let row = start; row < ih; row += step) rows.push(row);
      }
      for (let i = 0; i < idx.length; i++) {
        const ci = idx[i];
        if (ci === trans) continue;
        const k = (rows.length ? rows[Math.floor(i / iw)] * iw + i % iw : i) * 4;
        d[k] = lct[ci*3]; d[k+1] = lct[ci*3+1]; d[k+2] = lct[ci*3+2]; d[k+3] = 255;
      }
      cctx.putImageData(img, ix, iy);
      drawFit(comp, gw, gh);
      out.push({ delay, xbm: canvasToXBM() });
      if (disp === 2) cctx.clearRect(ix, iy, iw, ih);
      else if (disp === 3 && prev) cctx.putImageData(prev, 0, 0);
      delay = 100; trans = -1; disp = 0;
    }
  }
  return out;
}

function lzwDecode(minBits, data, pixelCount) {
  const clear = 1 << minBits, eoi = clear + 1;
  let codeSize = minBits + 1, nextCode = eoi + 1, dict = [];
  const reset = () => {
    dict = Array.from({length: clear}, (_, i) => [i]);
    dict[clear] = []; dict[eoi] = []; codeSize = minBits + 1; nextCode = eoi + 1;
  };
  reset();
  let bitPos = 0, prev = null, op = 0;
  const out = new Uint8Array(pixelCount);
  const readCode = () => {
    let v = 0;
    for (let i = 0; i < codeSize; i++) {
      const bp = bitPos >> 3;
      if (bp >= data.length) return eoi;
      v |= ((data[bp] >> (bitPos & 7)) & 1) << i;
      bitPos++;
    }
    return v;
  };
  while (op < pixelCount) {
    const c = readCode();
    if (c === eoi) break;
    if (c === clear) { reset(); prev = null; continue; }
    let entry = dict[c] ? dict[c] : (c === nextCode && prev ? [...prev, prev[0]] : null);
    if (!entry) break;
    for (let i = 0; i < entry.length && op < pixelCount; i++) out[op++] = entry[i];
    if (prev && nextCode < 4096) {
      dict[nextCode++] = [...prev, entry[0]];
      if (nextCode === (1 << codeSize) && codeSize < 12) codeSize++;
    }
    prev = entry;
  }
  return out;
}

let decodeVersion = 0;
async function decodeFile(file) {
  const version = ++decodeVersion;
  frames = [];
  st.textContent = 'Processing...';
  try {
    const buf = await file.arrayBuffer();
    if (version !== decodeVersion) return;
    const hdr = String.fromCharCode(...new Uint8Array(buf).subarray(0,3));
    if (hdr === 'GIF') frames = parseGIF(buf);
    else {
      const bmp = await createImageBitmap(file);
      try {
        if (version !== decodeVersion) return;
        drawFit(bmp, bmp.width, bmp.height);
        frames = [{ delay: 1000, xbm: canvasToXBM() }];
      } finally { bmp.close(); }
    }
    if (!frames.length) throw new Error('Image has no frames');
    st.textContent = 'Ready: ' + frames.length + ' frame(s)';
  } catch (err) { if (version === decodeVersion) st.textContent = err.message; }
}

function postFrames(list, path, id) {
  const payload = new Uint8Array(1 + list.length * 1026);
  payload[0] = list.length;
  let off = 1;
  for (const fr of list) {
    const delay = Math.min(65535, fr.delay);
    payload[off++] = delay & 0xFF;
    payload[off++] = delay >> 8;
    payload.set(fr.xbm, off);
    off += 1024;
  }
  const fd = new FormData();
  fd.append('gif', new Blob([payload]), 'anim.bin');
  const options = { method: 'POST', body: fd };
  return command(id, path, options);
}

async function upload() {
  if (!frames.length) { st.textContent = 'Select photo/GIF'; return; }
  const id = select('gif');
  st.textContent = 'Uploading...';
  try {
    await postFrames(frames, '/gif', id);
    if (id === session) st.textContent = 'Playing';
  } catch (err) { report(id, err); }
}

window.onkeydown = e => {
  if (e.target?.closest('input,textarea,select,[contenteditable=true]')) return;
  const map = { ArrowRight:0, ArrowDown:1, ArrowLeft:2, ArrowUp:3 };
  if ((current === '/snake' || current === '/pong') && e.key in map) {
    e.preventDefault(); cmd('/dir?d=' + map[e.key]);
  }
  if (current === '/dino' && e.code === 'Space') { e.preventDefault(); cmd('/jump'); }
  if (current === '/lander' && e.code === 'Space') {
    e.preventDefault();
    if (!e.repeat) cmd('/thrust');
  }
};

function stopVid() { if (current === 'video') cmd('/mode?m=eyes'); }
async function startVideo(file) {
  const id = select('video');
  try {
    if (file) { fileURL = URL.createObjectURL(file); video.src = fileURL; }
    else {
      const stream = await navigator.mediaDevices.getDisplayMedia({video:true});
      if (id !== session) { stream.getTracks().forEach(t => t.stop()); return; }
      capture = stream; video.srcObject = stream;
      stream.getVideoTracks()[0].onended = () => { if (id === session) stopVid(); };
    }
    video.style.display = 'block';
    await video.play();
    await command(id, '/mode?m=live');
    pump(id, 140, () => {
      if (video.paused || !video.videoWidth) return;
      drawFit(video, video.videoWidth, video.videoHeight);
      return postFrames([{delay:100, xbm:canvasToXBM()}], '/live', id);
    });
  } catch (err) { if (id === session) { select(''); st.textContent = err.message; } }
}
document.getElementById('vid').onchange = e => { if (e.target.files[0]) startVideo(e.target.files[0]); };
function startScreen() { return startVideo(null); }

function wmoIcon(c) { return c <= 1 ? 0 : (c === 2 ? 1 : (c <= 48 ? 2 : 3)); }
async function showWeather(bg, btn) {
  const id = bg ? session : select('weather');
  try {
    if (!bg) st.textContent = 'Fetching Khulna...';
    const url = 'https://api.open-meteo.com/v1/forecast?latitude=22.8456&longitude=89.5403&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,rain,showers&daily=weather_code,temperature_2m_max,temperature_2m_min&timezone=Asia%2FDhaka&forecast_days=3';
    const j = await (await fetch(url)).json();
    const cur = j.current, d = j.daily, days = ['SUN','MON','TUE','WED','THU','FRI','SAT'];
    const qs = [
      't=' + Math.round(cur.temperature_2m),
      'f=' + Math.round(cur.apparent_temperature),
      'h=' + Math.round(cur.relative_humidity_2m),
      'rain=' + Number([51,53,55,56,57,61,63,65,66,67,80,81,82].includes(cur.weather_code) || cur.rain > 0 || cur.showers > 0),
      'c=' + wmoIcon(cur.weather_code)
    ];
    for (let i = 0; i < 3; i++) {
      const dn = days[new Date(d.time[i] + 'T00:00:00').getDay()];
      qs.push(`d${i}=${dn},${Math.round(d.temperature_2m_min[i])},${Math.round(d.temperature_2m_max[i])},${wmoIcon(d.weather_code[i])}`);
    }
    if (bg) fetch('/weather?bg=1&' + qs.join('&')).catch(()=>{});
    else if (id === session) await cmd('/weather?' + qs.join('&'), btn);
  } catch (e) { if (!bg && id === session) st.textContent = 'Weather failed'; }
}

function sendNP() {
  const title = document.getElementById('npt').value;
  const artist = document.getElementById('npa').value;
  if (/[^\x20-\x7e]/.test(title + artist)) return sendRaster('media', title, artist, false);
  return cmd('/np?t=' + encodeURIComponent(title) + '&a=' + encodeURIComponent(artist));
}

async function showCrypto(btn) {
  const id = select('crypto');
  try {
    st.textContent = 'Fetching BTC/USD...';
    const [cg, fx] = await Promise.all([
      fetch('https://api.coingecko.com/api/v3/coins/bitcoin?localization=false&tickers=false&community_data=false&developer_data=false&sparkline=true').then(r => r.json()),
      fetch('https://open.er-api.com/v6/latest/USD').then(r => r.json())
    ]);
    const btc = Math.round(cg.market_data.current_price.usd);
    const chg = cg.market_data.price_change_percentage_24h.toFixed(1) + '%';
    const usd = fx.rates.BDT.toFixed(1);
    const raw = cg.market_data.sparkline_7d.price.slice(-24);
    const mn = Math.min(...raw), mx = Math.max(...raw) || (mn + 1);
    const sp = raw.map(v => Math.round((v - mn) * 24 / (mx - mn || 1))).join(',');
    if (id === session) await cmd(`/crypto?btc=${btc}&chg=${encodeURIComponent(chg)}&usd=${usd}&sp=${sp}`, btn);
  } catch (e) { if (id === session) st.textContent = 'Crypto failed'; }
}

function stopEQ() { if (current === 'eq') cmd('/mode?m=eyes'); }
async function startEQ(file) {
  const id = select('eq');
  try {
    if (!audioContext) audioContext = new AudioContext();
    await audioContext.resume();
    if (id !== session) return;
    let analyser;
    if (file) {
      if (!playerSource) {
        playerSource = audioContext.createMediaElementSource(player);
        playerAnalyser = audioContext.createAnalyser();
        playerSource.connect(playerAnalyser); playerAnalyser.connect(audioContext.destination);
      }
      analyser = playerAnalyser;
      fileURL = URL.createObjectURL(file);
      player.src = fileURL; player.style.display = 'block';
      await player.play();
    } else {
      const stream = await navigator.mediaDevices.getUserMedia({audio:true});
      if (id !== session) { stream.getTracks().forEach(t => t.stop()); return; }
      capture = stream;
      analyser = audioContext.createAnalyser();
      micNode = audioContext.createMediaStreamSource(stream); micNode.connect(analyser);
      stream.getAudioTracks()[0].onended = () => { if (id === session) stopEQ(); };
    }
    await command(id, '/mode?m=eq');
    analyser.fftSize = 128;
    const data = new Uint8Array(analyser.frequencyBinCount);
    pump(id, 90, () => {
      analyser.getByteFrequencyData(data);
      const bars = Array.from(data.subarray(1,17), v => Math.min(64, Math.round(v * 64 / 190)));
      return command(id, '/eq?v=' + bars.join(','));
    });
  } catch (err) { if (id === session) { select(''); st.textContent = err.message; } }
}
document.getElementById('aud').onchange = e => { if (e.target.files[0]) startEQ(e.target.files[0]); };
function startMic() { return startEQ(null); }

// Auto-sync Khulna weather in background on page load so Clock 12h & HUD always show temp
showWeather(true);
setInterval(() => showWeather(true), 15 * 60 * 1000);
</script>
</body>
</html>
)rawliteral";
