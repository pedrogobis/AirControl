#pragma once

#include <Arduino.h>

const char WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>AirControl — Vix AS-09UW2RLDDK00</title>
  <style>
    :root {
      --bg: #0f172a;
      --card: #1e293b;
      --card-2: #273549;
      --text: #f8fafc;
      --muted: #94a3b8;
      --accent: #38bdf8;
      --accent-2: #0284c7;
      --heat: #fb923c;
      --ok: #22c55e;
      --danger: #ef4444;
    }
    * { box-sizing: border-box; margin: 0; padding: 0; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
    body { background: var(--bg); color: var(--text); min-height: 100vh; display: flex; justify-content: center; padding: 16px; }
    .app { width: 100%; max-width: 420px; display: flex; flex-direction: column; gap: 14px; }
    .header { display: flex; justify-content: space-between; align-items: center; }
    .title h1 { font-size: 1.25rem; font-weight: 700; }
    .title p { font-size: 0.78rem; color: var(--muted); }
    .badge { font-size: 0.72rem; padding: 5px 10px; border-radius: 999px; background: var(--card); color: var(--muted); border: 1px solid #334155; }
    .badge.ok { color: #86efac; border-color: #166534; }
    .card { background: var(--card); border-radius: 18px; padding: 18px; border: 1px solid #334155; }
    .temp-display { display: flex; align-items: center; justify-content: space-between; gap: 12px; margin-bottom: 14px; }
    .temp-btn { width: 56px; height: 56px; border-radius: 16px; border: none; background: var(--card-2); color: var(--text); font-size: 1.8rem; cursor: pointer; active: scale(0.95); }
    .temp-btn:active { transform: scale(0.94); }
    .temp-val { text-align: center; }
    .temp-val .num { font-size: 3.4rem; font-weight: 800; line-height: 1; letter-spacing: -2px; }
    .temp-val .unit { font-size: 1.2rem; color: var(--muted); vertical-align: super; }
    .temp-val .sub { font-size: 0.8rem; color: var(--muted); margin-top: 4px; }
    .power-btn { width: 100%; padding: 14px; border-radius: 14px; border: none; font-size: 1rem; font-weight: 700; cursor: pointer; transition: 0.15s; background: #334155; color: var(--text); }
    .power-btn.on { background: var(--ok); color: #052e16; }
    .section-label { font-size: 0.75rem; text-transform: uppercase; letter-spacing: 0.06em; color: var(--muted); margin-bottom: 10px; }
    .grid-5 { display: grid; grid-template-columns: repeat(5, 1fr); gap: 8px; }
    .grid-4 { display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; }
    .grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; }
    .pill { padding: 10px 4px; border-radius: 12px; border: 1px solid #334155; background: var(--card-2); color: var(--text); font-size: 0.78rem; font-weight: 600; cursor: pointer; text-align: center; }
    .pill.active { background: var(--accent); color: #082f49; border-color: var(--accent); }
    .pill.heat.active { background: var(--heat); color: #431407; border-color: var(--heat); }
    details summary { cursor: pointer; font-size: 0.85rem; color: var(--muted); font-weight: 600; }
    .proto-row { display: flex; gap: 8px; margin-top: 12px; }
    select { flex: 1; padding: 10px; border-radius: 10px; background: var(--card-2); color: var(--text); border: 1px solid #475569; font-size: 0.9rem; }
    .btn-small { padding: 10px 14px; border-radius: 10px; border: none; background: var(--accent-2); color: white; font-weight: 600; cursor: pointer; }
    .meta { font-size: 0.75rem; color: var(--muted); display: flex; justify-content: space-between; margin-top: 10px; flex-wrap: wrap; gap: 6px; }
    .toast { position: fixed; bottom: 18px; left: 50%; transform: translateX(-50%); background: #020617; color: var(--text); padding: 9px 16px; border-radius: 999px; border: 1px solid #334155; font-size: 0.8rem; opacity: 0; pointer-events: none; transition: opacity 0.2s; }
    .toast.show { opacity: 1; }
  </style>
</head>
<body>
  <div class="app">
    <div class="header">
      <div class="title">
        <h1>AirControl</h1>
        <p>Vix Inverter AS-09UW2RLDDK00</p>
      </div>
      <div id="sinricBadge" class="badge">Alexa: ...</div>
    </div>

    <div class="card">
      <div class="temp-display">
        <button class="temp-btn" onclick="changeTemp(-1)">−</button>
        <div class="temp-val">
          <span id="tempVal" class="num">23</span><span class="unit">°C</span>
          <div id="stateSub" class="sub">Desligado</div>
        </div>
        <button class="temp-btn" onclick="changeTemp(1)">+</button>
      </div>
      <button id="powerBtn" class="power-btn" onclick="togglePower()">Ligar</button>
    </div>

    <div class="card">
      <div class="section-label">Modo de Operação</div>
      <div class="grid-5">
        <button class="pill" data-mode="COOL" onclick="setMode('COOL')">Frio</button>
        <button class="pill heat" data-mode="HEAT" onclick="setMode('HEAT')">Quente</button>
        <button class="pill" data-mode="AUTO" onclick="setMode('AUTO')">Auto</button>
        <button class="pill" data-mode="DRY" onclick="setMode('DRY')">Secar</button>
        <button class="pill" data-mode="FAN" onclick="setMode('FAN')">Vent.</button>
      </div>
    </div>

    <div class="card">
      <div class="section-label">Ventilador</div>
      <div class="grid-4">
        <button class="pill" data-fan="0" onclick="setFan(0)">Auto</button>
        <button class="pill" data-fan="1" onclick="setFan(1)">Baixa</button>
        <button class="pill" data-fan="2" onclick="setFan(2)">Média</button>
        <button class="pill" data-fan="3" onclick="setFan(3)">Alta</button>
      </div>
    </div>

    <div class="card">
      <div class="section-label">Extras</div>
      <div class="grid-3">
        <button id="swingBtn" class="pill" onclick="toggleField('swingV')">Swing</button>
        <button id="ecoBtn" class="pill" onclick="toggleField('eco')">Eco</button>
        <button id="lightBtn" class="pill" onclick="toggleField('displayLight')">Visor LED</button>
      </div>
    </div>

    <div class="card">
      <details>
        <summary>Calibrar Protocolo IR (Hisense/Vix)</summary>
        <p style="font-size:0.78rem;color:var(--muted);margin-top:8px;">
          Aponte o emissor IR para o ar-condicionado e teste os protocolos abaixo até o aparelho emitir o bip de confirmação.
        </p>
        <div class="proto-row">
          <select id="protoSelect">
            <option value="KELON168">KELON168 (Padrão Hisense/Vix R-32)</option>
            <option value="KELON">KELON (Hisense clássico)</option>
            <option value="COOLIX">COOLIX</option>
            <option value="MIDEA">MIDEA</option>
            <option value="GREE">GREE</option>
            <option value="TCL112AC">TCL112AC</option>
          </select>
          <button class="btn-small" onclick="saveProtocol(true)">Testar</button>
        </div>
      </details>
      <div class="meta">
        <span id="metaIp">IP: ...</span>
        <span id="metaRssi">Wi-Fi: ...</span>
        <span id="metaProto">IR: ...</span>
      </div>
    </div>
  </div>

  <div id="toast" class="toast"></div>

  <script>
    let st = { power: false, temperature: 23, mode: 'COOL', fan: 0, swingV: false, eco: false, displayLight: true, protocol: 'KELON168' };

    function showToast(msg) {
      const t = document.getElementById('toast');
      t.textContent = msg;
      t.classList.add('show');
      setTimeout(() => t.classList.remove('show'), 1800);
    }

    function render() {
      document.getElementById('tempVal').textContent = st.temperature;
      document.getElementById('stateSub').textContent = st.power ? ('Ligado • ' + st.mode) : 'Desligado';

      const pBtn = document.getElementById('powerBtn');
      pBtn.classList.toggle('on', !!st.power);
      pBtn.textContent = st.power ? 'Desligar Ar-Condicionado' : 'Ligar Ar-Condicionado';

      document.querySelectorAll('[data-mode]').forEach(b => {
        b.classList.toggle('active', b.dataset.mode === st.mode && st.power);
      });
      document.querySelectorAll('[data-fan]').forEach(b => {
        b.classList.toggle('active', Number(b.dataset.fan) === Number(st.fan));
      });
      document.getElementById('swingBtn').classList.toggle('active', !!st.swingV);
      document.getElementById('ecoBtn').classList.toggle('active', !!st.eco);
      document.getElementById('lightBtn').classList.toggle('active', !!st.displayLight);
      document.getElementById('protoSelect').value = st.protocol;
      document.getElementById('metaProto').textContent = 'IR: ' + st.protocol;

      const badge = document.getElementById('sinricBadge');
      if (st.sinricConfigured) {
        badge.textContent = st.sinricConnected ? 'Alexa: Online' : 'Alexa: Reconectando';
        badge.classList.toggle('ok', !!st.sinricConnected);
      } else {
        badge.textContent = 'Modo Local';
        badge.classList.remove('ok');
      }
      if (st.ip) document.getElementById('metaIp').textContent = 'IP: ' + st.ip;
      if (st.rssi !== undefined) document.getElementById('metaRssi').textContent = 'Wi-Fi: ' + st.rssi + ' dBm';
    }

    async function fetchStatus() {
      try {
        const res = await fetch('/api/status');
        st = await res.json();
        render();
      } catch (e) {
        console.error(e);
      }
    }

    async function sendControl(patch) {
      try {
        const res = await fetch('/api/control', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(patch)
        });
        st = await res.json();
        render();
        showToast('Comando IR enviado');
      } catch (e) {
        showToast('Erro de conexão');
      }
    }

    function togglePower() { sendControl({ power: !st.power }); }
    function changeTemp(delta) {
      const next = Math.min(30, Math.max(16, Number(st.temperature) + delta));
      sendControl({ temperature: next, power: true });
    }
    function setMode(mode) { sendControl({ mode, power: true }); }
    function setFan(fan) { sendControl({ fan }); }
    function toggleField(field) { sendControl({ [field]: !st[field] }); }

    async function saveProtocol(testSend) {
      const protocol = document.getElementById('protoSelect').value;
      try {
        const res = await fetch('/api/protocol', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify({ protocol, test: testSend })
        });
        st = await res.json();
        render();
        showToast('Protocolo ' + protocol + ' enviado!');
      } catch (e) {
        showToast('Falha ao trocar protocolo');
      }
    }

    fetchStatus();
    setInterval(fetchStatus, 5000);
  </script>
</body>
</html>
)rawliteral";
