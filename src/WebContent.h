//
// Created by User on 01.04.2026.
//

#ifndef LINE_FOLLOWER_WEBCONTENT_H
#define LINE_FOLLOWER_WEBCONTENT_H
#include <pgmspace.h>



const char PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>PID Tuner</title>
<style>
  @import url('https://fonts.googleapis.com/css2?family=JetBrains+Mono:wght@400;600;800&family=Space+Grotesk:wght@400;600;700&display=swap');

  :root {
    --bg: #0a0a0b;
    --surface: #141416;
    --border: #2a2a2e;
    --text: #e8e8ec;
    --dim: #6b6b76;
    --accent: #ff6b35;
    --accent-glow: rgba(255, 107, 53, 0.15);
    --green: #22c55e;
    --red: #ef4444;
    --blue: #3b82f6;
  }

  * { margin: 0; padding: 0; box-sizing: border-box; }

  body {
    font-family: 'JetBrains Mono', monospace;
    background: var(--bg);
    color: var(--text);
    min-height: 100vh;
    padding: 20px;
  }

  .header {
    display: flex;
    align-items: center;
    gap: 12px;
    margin-bottom: 24px;
    padding-bottom: 16px;
    border-bottom: 1px solid var(--border);
  }

  .header h1 {
    font-size: 20px;
    font-weight: 800;
    letter-spacing: -0.5px;
  }

  .header .dot {
    width: 8px; height: 8px;
    border-radius: 50%;
    background: var(--red);
    animation: pulse 2s infinite;
  }

  .header .dot.connected { background: var(--green); }

  @keyframes pulse {
    0%, 100% { opacity: 1; }
    50% { opacity: 0.4; }
  }

  .status {
    font-size: 11px;
    color: var(--dim);
    margin-left: auto;
  }

  .grid {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 12px;
    margin-bottom: 16px;
  }

  .card {
    background: var(--surface);
    border: 1px solid var(--border);
    border-radius: 8px;
    padding: 16px;
  }

  .card.full { grid-column: 1 / -1; }

  .card-label {
    font-size: 10px;
    text-transform: uppercase;
    letter-spacing: 1.5px;
    color: var(--dim);
    margin-bottom: 10px;
  }

  .param-row {
    display: flex;
    align-items: center;
    gap: 10px;
    margin-bottom: 12px;
  }

  .param-row:last-child { margin-bottom: 0; }

  .param-name {
    font-weight: 800;
    font-size: 16px;
    min-width: 28px;
    color: var(--accent);
  }

  .param-name.kp { color: var(--accent); }
  .param-name.ki { color: var(--green); }
  .param-name.kd { color: var(--blue); }

  input[type="range"] {
    width: 100%;
    -webkit-appearance: none;
    appearance: none;
    height: 12px;
    border-radius: 6px;
    background: var(--border);
    outline: none;
  }

  input[type="range"]::-webkit-slider-thumb {
    -webkit-appearance: none;
    width: 34px; height: 34px;
    border-radius: 50%;
    background: var(--text);
    cursor: pointer;
    border: 3px solid var(--bg);
    box-shadow: 0 0 8px rgba(255,255,255,0.2);
  }
  input[type="range"]::-moz-range-thumb {
    width: 34px; height: 34px;
    border-radius: 50%;
    background: var(--text);
    cursor: pointer;
    border: 3px solid var(--bg);
    box-shadow: 0 0 8px rgba(255,255,255,0.2);
  }

  /* one parameter = label+nudgers on top, full-width slider below */
  .param { margin-bottom: 20px; }
  .param:last-child { margin-bottom: 0; }

  .param-head {
    display: flex;
    align-items: center;
    gap: 8px;
    margin-bottom: 12px;
  }

  .nudge {
    display: flex;
    align-items: center;
    gap: 6px;
    margin-left: auto;
  }

  .nudge button {
    min-width: 42px;
    height: 42px;
    border: 1px solid var(--border);
    border-radius: 6px;
    background: var(--surface);
    color: var(--text);
    font-family: inherit;
    font-size: 16px;
    font-weight: 700;
    cursor: pointer;
    -webkit-tap-highlight-color: transparent;
    user-select: none;
  }
  .nudge button:active { background: var(--accent); color: var(--bg); border-color: var(--accent); }
  .nudge button.coarse { font-size: 12px; color: var(--dim); }

  .param-val {
    font-size: 18px;
    font-weight: 600;
    min-width: 64px;
    text-align: center;
    font-variant-numeric: tabular-nums;
  }

  .sensor-bar-container {
    display: flex;
    gap: 6px;
    align-items: flex-end;
    height: 80px;
  }

  .sensor-col {
    flex: 1;
    display: flex;
    flex-direction: column;
    align-items: center;
    height: 100%;
  }

  .sensor-bar {
    width: 100%;
    border-radius: 3px 3px 0 0;
    background: var(--accent);
    transition: height 0.15s ease;
    margin-top: auto;
    min-height: 2px;
  }

  .sensor-label {
    font-size: 9px;
    color: var(--dim);
    margin-top: 4px;
  }

  .motor-display {
    display: flex;
    gap: 20px;
    justify-content: center;
    align-items: center;
  }

  .motor {
    text-align: center;
  }

  .motor-val {
    font-size: 28px;
    font-weight: 800;
  }

  .motor-label {
    font-size: 10px;
    color: var(--dim);
    text-transform: uppercase;
    letter-spacing: 1px;
  }

  .error-display {
    text-align: center;
  }

  .error-val {
    font-size: 32px;
    font-weight: 800;
    font-variant-numeric: tabular-nums;
  }

  .btn-row {
    display: flex;
    gap: 8px;
    margin-top: 12px;
  }

  .btn {
    flex: 1;
    padding: 10px;
    border: 1px solid var(--border);
    border-radius: 6px;
    background: var(--surface);
    color: var(--text);
    font-family: inherit;
    font-size: 12px;
    font-weight: 600;
    cursor: pointer;
    text-transform: uppercase;
    letter-spacing: 1px;
    transition: all 0.15s;
  }

  .btn:hover { border-color: var(--accent); color: var(--accent); }
  .btn.save { background: var(--accent); color: var(--bg); border-color: var(--accent); }
  .btn.save:hover { opacity: 0.85; }

  .divider {
    width: 1px;
    height: 40px;
    background: var(--border);
  }

  .btn-go {
    width: 100%;
    padding: 20px;
    border: none;
    border-radius: 8px;
    font-family: inherit;
    font-size: 20px;
    font-weight: 800;
    letter-spacing: 3px;
    text-transform: uppercase;
    cursor: pointer;
    transition: transform 0.08s, background 0.15s;
    background: var(--green);
    color: var(--bg);
    -webkit-tap-highlight-color: transparent;
    user-select: none;
  }
  .btn-go.running { background: var(--red); }
  .btn-go:active { transform: scale(0.98); }

  .line-state {
    font-size: 20px;
    font-weight: 800;
    letter-spacing: 1px;
    color: var(--dim);
  }

  .btn-secondary {
    width: 100%;
    padding: 14px;
    border: 1px solid var(--border);
    border-radius: 8px;
    background: var(--surface);
    color: var(--text);
    font-family: inherit;
    font-size: 15px;
    font-weight: 700;
    letter-spacing: 1px;
    cursor: pointer;
    -webkit-tap-highlight-color: transparent;
  }
  .btn-secondary:active { background: var(--accent); color: var(--bg); }

  .log-box {
    display: none;
    margin-top: 12px;
    background: #0a0a0a;
    border: 1px solid var(--border);
    border-radius: 6px;
    padding: 10px;
    font-family: ui-monospace, Menlo, Consolas, monospace;
    font-size: 11px;
    line-height: 1.4;
    color: #c8c8c8;
    white-space: pre;
    overflow: auto;
    max-height: 320px;
  }
  .log-box.open { display: block; }  .log-box .lost { color: var(--red); font-weight: 700; }
  .log-controls { display: none; gap: 8px; margin-top: 8px; }
  .log-controls.open { display: flex; }
  .log-controls button { flex: 1; }

  .calib-box {
    display: none;
    margin-top: 12px;
    font-family: ui-monospace, Menlo, Consolas, monospace;
    font-size: 12px;
  }
  .calib-box.open { display: block; }
  .calib-row {
    display: flex;
    justify-content: space-between;
    padding: 4px 8px;
    border-bottom: 1px solid var(--border);
  }
  .calib-row.bad { color: var(--red); font-weight: 700; }
  .calib-row .ch { color: var(--dim); }
</style>
</head>
<body>

<div class="header">
  <div class="dot" id="statusDot"></div>
  <h1>PID TUNER</h1>
  <span class="status" id="statusText">connecting...</span>
</div>

<!-- Run control -->
<div class="card full" style="margin-bottom:16px;">
  <button class="btn-go" id="goBtn" onclick="toggleGo()">&#9654; Start</button>
  <button class="btn-secondary" style="margin-top:10px;" onclick="calibrate()">&#9737; Calibrate (place on line first)</button>
</div>

<!-- PID Gains -->
<div class="card full">
  <div class="card-label">PID Gains</div>

  <div class="param">
    <div class="param-head">
      <span class="param-name kp">Kp</span>
      <div class="nudge">
        <button class="coarse" onclick="nudge('Kp',-5)">&minus;5</button>
        <button onclick="nudge('Kp',-0.5)">&minus;</button>
        <span class="param-val" id="KpVal">48.0</span>
        <button onclick="nudge('Kp',0.5)">+</button>
        <button class="coarse" onclick="nudge('Kp',5)">+5</button>
      </div>
    </div>
    <input type="range" id="Kp" min="0" max="100" step="0.5" value="48">
  </div>

  <div class="param">
    <div class="param-head">
      <span class="param-name ki">Ki</span>
      <div class="nudge">
        <button class="coarse" onclick="nudge('Ki',-0.05)">&minus;.05</button>
        <button onclick="nudge('Ki',-0.005)">&minus;</button>
        <span class="param-val" id="KiVal">0.000</span>
        <button onclick="nudge('Ki',0.005)">+</button>
        <button class="coarse" onclick="nudge('Ki',0.05)">+.05</button>
      </div>
    </div>
    <input type="range" id="Ki" min="0" max="1" step="0.001" value="0">
  </div>

  <div class="param">
    <div class="param-head">
      <span class="param-name kd">Kd</span>
      <div class="nudge">
        <button class="coarse" onclick="nudge('Kd',-10)">&minus;10</button>
        <button onclick="nudge('Kd',-1)">&minus;</button>
        <span class="param-val" id="KdVal">96.0</span>
        <button onclick="nudge('Kd',1)">+</button>
        <button class="coarse" onclick="nudge('Kd',10)">+10</button>
      </div>
    </div>
    <input type="range" id="Kd" min="0" max="200" step="1" value="96">
  </div>
</div>

<!-- Speed -->
<div class="card full">
  <div class="card-label">Speed</div>

  <div class="param">
    <div class="param-head">
      <span class="param-name" style="color:var(--text)">Base</span>
      <div class="nudge">
        <button class="coarse" onclick="nudge('baseSpd',-5)">&minus;5</button>
        <button onclick="nudge('baseSpd',-1)">&minus;</button>
        <span class="param-val" id="baseSpdVal">70</span>
        <button onclick="nudge('baseSpd',1)">+</button>
        <button class="coarse" onclick="nudge('baseSpd',5)">+5</button>
      </div>
    </div>
    <input type="range" id="baseSpd" min="0" max="255" step="1" value="70">
  </div>

  <div class="param">
    <div class="param-head">
      <span class="param-name" style="color:var(--text)">Max</span>
      <div class="nudge">
        <button class="coarse" onclick="nudge('maxSpd',-5)">&minus;5</button>
        <button onclick="nudge('maxSpd',-1)">&minus;</button>
        <span class="param-val" id="maxSpdVal">90</span>
        <button onclick="nudge('maxSpd',1)">+</button>
        <button class="coarse" onclick="nudge('maxSpd',5)">+5</button>
      </div>
    </div>
    <input type="range" id="maxSpd" min="0" max="255" step="1" value="90">
  </div>
</div>

<!-- Live data -->
<div class="grid">
  <div class="card">
    <div class="card-label">Motors</div>
    <div class="motor-display">
      <div class="motor">
        <div class="motor-val" id="leftMotor">0</div>
        <div class="motor-label">Left</div>
      </div>
      <div class="divider"></div>
      <div class="motor">
        <div class="motor-val" id="rightMotor">0</div>
        <div class="motor-label">Right</div>
      </div>
    </div>
  </div>
  <div class="card">
    <div class="card-label">Error</div>
    <div class="error-display">
      <div class="error-val" id="errorVal">0</div>
    </div>
  </div>
</div>

<!-- Line state -->
<div class="card full" style="margin-bottom:16px;">
  <div class="card-label">Line</div>
  <div class="line-state" id="lineState">&#9679; &mdash;</div>
</div>

<!-- Logs -->
<div class="card full" style="margin-bottom:16px;">
  <button class="btn-secondary" id="logToggle" onclick="toggleLogs()">&#9776; See Logs</button>
  <div class="log-controls" id="logControls">
    <button class="btn-secondary" onclick="refreshLogs()">Refresh</button>
    <button class="btn-secondary" onclick="clearLogs()">Clear</button>
  </div>
  <div class="log-box" id="logBox"></div>
</div>

<!-- Calibration -->
<div class="card full" style="margin-bottom:16px;">
  <button class="btn-secondary" onclick="refreshCalib()">&#9737; Show Calibration</button>
  <div class="calib-box" id="calibBox"></div>
</div>

<!-- Sensors -->
<div class="card full">
  <div class="card-label">Sensors (0–7)</div>
  <div class="sensor-bar-container" id="sensorBars">
    <div class="sensor-col"><div class="sensor-bar" id="s0"></div><div class="sensor-label">0</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s1"></div><div class="sensor-label">1</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s2"></div><div class="sensor-label">2</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s3"></div><div class="sensor-label">3</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s4"></div><div class="sensor-label">4</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s5"></div><div class="sensor-label">5</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s6"></div><div class="sensor-label">6</div></div>
    <div class="sensor-col"><div class="sensor-bar" id="s7"></div><div class="sensor-label">7</div></div>
  </div>
</div>

<!-- Buttons -->
<div class="btn-row">
  <button class="btn save" onclick="saveParams()">Save to Flash</button>
  <button class="btn" onclick="resetIntegral()">Reset I</button>
</div>

<script>
  const sliders = ['Kp', 'Ki', 'Kd', 'baseSpd', 'maxSpd'];
  let connected = false;
  let sendTimer = null;

  function fmt(id, v) {
    v = parseFloat(v);
    if (id === 'Ki') return v.toFixed(3);
    if (id === 'baseSpd' || id === 'maxSpd') return String(Math.round(v));
    return v.toFixed(1);
  }

  function updateVal(id) {
    document.getElementById(id + 'Val').textContent =
      fmt(id, document.getElementById(id).value);
  }

  function nudge(id, delta) {
    const el  = document.getElementById(id);
    const min = parseFloat(el.min), max = parseFloat(el.max), step = parseFloat(el.step);
    let v = parseFloat(el.value) + delta;
    v = Math.max(min, Math.min(max, v));
    v = Math.round(v / step) * step;          // snap to step, kill float drift
    el.value = v;
    updateVal(id);
    debouncedSend();
  }

  sliders.forEach(id => {
    const el = document.getElementById(id);
    el.addEventListener('input', () => {
      updateVal(id);
      debouncedSend();
    });
  });

  function debouncedSend() {
    if (sendTimer) clearTimeout(sendTimer);
    sendTimer = setTimeout(sendParams, 100);
  }

  function sendParams() {
    const params = new URLSearchParams({
      Kp: document.getElementById('Kp').value,
      Ki: document.getElementById('Ki').value,
      Kd: document.getElementById('Kd').value,
      baseSpd: document.getElementById('baseSpd').value,
      maxSpd: document.getElementById('maxSpd').value,
    });
    fetch('/set?' + params).catch(() => {});
  }

  function saveParams() {
    fetch('/save').then(() => {
      const btn = document.querySelector('.btn.save');
      btn.textContent = 'SAVED!';
      setTimeout(() => btn.textContent = 'Save to Flash', 1500);
    }).catch(() => {});
  }

  function resetIntegral() {
    fetch('/resetI').catch(() => {});
  }

  let logsOpen = false;
  function toggleLogs() {
    logsOpen = !logsOpen;
    document.getElementById('logBox').classList.toggle('open', logsOpen);
    document.getElementById('logControls').classList.toggle('open', logsOpen);
    document.getElementById('logToggle').innerHTML =
      logsOpen ? '\u2715 Hide Logs' : '\u2630 See Logs';
    if (logsOpen) refreshLogs();
  }

  function refreshLogs() {
    fetch('/logs')
      .then(r => r.text())
      .then(t => {
        // highlight LOST markers/frames, escape the rest
        const html = t.split('\n').map(l => {
          const e = l.replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');
          return (l.indexOf('LOST_BEGIN') >= 0 || l.indexOf('lost=1') >= 0)
            ? '<span class="lost">' + e + '</span>' : e;
        }).join('\n');
        const box = document.getElementById('logBox');
        box.innerHTML = html;
        box.scrollTop = box.scrollHeight;   // jump to newest
      })
      .catch(() => {});
  }

  function clearLogs() {
    fetch('/clearlogs').then(() => refreshLogs()).catch(() => {});
  }

  function calibrate() {
    if (!confirm('Place the robot ON the line, then OK. It will spin to calibrate.')) return;
    fetch('/calibrate').catch(() => {});
  }

  function refreshCalib() {
    fetch('/calib')
      .then(r => r.json())
      .then(d => {
        const box = document.getElementById('calibBox');
        box.classList.add('open');
        if (!d.valid) {
          box.innerHTML = '<div class="calib-row bad">No calibration stored — place on line and Calibrate.</div>';
          return;
        }
        let html = '';
        for (let i = 0; i < 8; i++) {
          const span = d.hi[i] - d.lo[i];
          const bad = span < 600;
          const rawv = (d.raw && d.raw[i] !== undefined) ? d.raw[i] : '?';
          html += '<div class="calib-row' + (bad ? ' bad' : '') + '">' +
                  '<span class="ch">ch' + i + '</span>' +
                  '<span>lo ' + d.lo[i] + '</span>' +
                  '<span>hi ' + d.hi[i] + '</span>' +
                  '<span>span ' + span + (bad ? ' \u26A0' : '') + '</span>' +
                  '<span>raw ' + rawv + '</span></div>';
        }
        box.innerHTML = html;
      })
      .catch(() => {});
  }

  function toggleGo() {
    fetch('/toggle')
      .then(r => r.json())
      .then(d => updateGoBtn(d.go))
      .catch(() => {});
  }

  function updateGoBtn(go) {
    const b = document.getElementById('goBtn');
    if (go) { b.innerHTML = '&#9632; Stop';  b.classList.add('running'); }
    else    { b.innerHTML = '&#9654; Start'; b.classList.remove('running'); }
  }

  function pollStatus() {
    fetch('/status')
      .then(r => r.json())
      .then(d => {
        connected = true;
        document.getElementById('statusDot').classList.add('connected');
        document.getElementById('statusText').textContent = 'live';

        if (d.go !== undefined) updateGoBtn(d.go);

        const ls = document.getElementById('lineState');
        if (d.lost) {
          ls.textContent = '\u25CF LOST #' + d.lostId;
          ls.style.color = 'var(--red)';
        } else if (d.err === 7777) {
          ls.textContent = '\u25CF Crossing';
          ls.style.color = 'var(--accent)';
        } else if (d.err === 5555) {
          ls.textContent = '\u25CF Corner \u2192';
          ls.style.color = 'var(--accent)';
        } else if (d.err === 4444) {
          ls.textContent = '\u25CF Corner \u2190';
          ls.style.color = 'var(--accent)';
        } else if (d.err === 8888) {
          ls.textContent = '\u25CF Recovering';
          ls.style.color = 'var(--accent)';
        } else {
          ls.textContent = '\u25CF Tracking';
          ls.style.color = 'var(--green)';
        }

        document.getElementById('leftMotor').textContent = d.lSpd;
        document.getElementById('rightMotor').textContent = d.rSpd;
        document.getElementById('errorVal').textContent = d.err;

        for (let i = 0; i < 8; i++) {
          const pct = (d.s[i] / 1000) * 100;   // values are normalized 0..1000
          document.getElementById('s' + i).style.height = Math.min(100, pct) + '%';
        }
      })
      .catch(() => {
        connected = false;
        document.getElementById('statusDot').classList.remove('connected');
        document.getElementById('statusText').textContent = 'disconnected';
      });
  }

  setInterval(pollStatus, 200);

  // sync sliders on load
  fetch('/status').then(r => r.json()).then(d => {
    if (d.Kp !== undefined) {
      ['Kp','Ki','Kd','baseSpd','maxSpd'].forEach(id => {
        if (d[id] !== undefined) {
          document.getElementById(id).value = d[id];
          updateVal(id);
        }
      });
    }
  }).catch(() => {});
</script>

</body>
</html>
)rawliteral";


#endif //LINE_FOLLOWER_WEBCONTENT_H