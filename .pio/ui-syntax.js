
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

