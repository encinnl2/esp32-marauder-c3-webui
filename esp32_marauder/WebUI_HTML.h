#pragma once
#ifndef WebUI_HTML_h
#define WebUI_HTML_h

static const char WEBUI_HTML[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Marauder C3</title>
<style>
  :root { --grn:#00ff6a; --dim:#0a5c30; --bg:#050705; --panel:#0b100c; --red:#ff4040; --amber:#ffb000; --cyan:#38d6ff; --purple:#c86bff; --txt:#c9ffd8; }
  * { box-sizing:border-box; }
  body { margin:0; padding:12px; background:var(--bg); color:var(--grn); font-family:'Courier New',ui-monospace,monospace; font-size:13px; background-image:radial-gradient(circle at 50% 0%, #071a0d 0%, #050705 70%); }
  h1 { font-size:17px; letter-spacing:2px; margin:0; }
  h1 span { font-size:11px; color:#5a9; letter-spacing:1px; }
  header { display:flex; flex-wrap:wrap; gap:8px; align-items:center; justify-content:space-between; margin-bottom:8px; }
  .pills { display:flex; flex-wrap:wrap; gap:6px; }
  .pill { border:1px solid var(--dim); border-radius:3px; padding:3px 8px; font-size:11px; color:#8fd6a8; background:#071008; }
  .banner { border:1px solid var(--dim); border-radius:4px; padding:8px 10px; margin-bottom:8px; font-size:12px; }
  .banner.warn { border-color:var(--amber); color:var(--amber); background:#1a1200; }
  .banner.busy { border-color:var(--cyan); color:var(--cyan); background:#031018; }
  .banner .hint { color:#8fd6a8; font-size:11px; margin-top:4px; }
  .banner .brow { display:flex; justify-content:space-between; gap:10px; }
  .bar { height:8px; border:1px solid var(--dim); background:#020402; margin-top:6px; }
  .bar > div { height:100%; width:0%; background:var(--cyan); transition:width .25s; }
  nav.tabs { display:flex; flex-wrap:wrap; gap:6px; margin-bottom:10px; }
  nav.tabs button { text-transform:uppercase; }
  nav.tabs button.active { background:var(--grn); color:#000; box-shadow:0 0 10px var(--grn); }
  .tab { display:none; }
  .tab.active { display:block; }
  .panel { background:var(--panel); border:1px solid var(--dim); border-radius:4px; padding:10px; margin-bottom:12px; box-shadow:0 0 12px rgba(0,255,106,.06); }
  .panel h2 { font-size:12px; margin:0 0 8px; text-transform:uppercase; letter-spacing:1px; border-bottom:1px dashed var(--dim); padding-bottom:5px; color:var(--grn); }
  button { background:transparent; color:var(--grn); border:1px solid var(--grn); padding:6px 10px; border-radius:3px; cursor:pointer; font-family:inherit; font-size:11px; text-transform:uppercase; letter-spacing:.4px; }
  button:hover { background:var(--grn); color:#000; box-shadow:0 0 8px var(--grn); }
  button.danger { border-color:var(--red); color:var(--red); }
  button.danger:hover { background:var(--red); color:#000; box-shadow:0 0 8px var(--red); }
  button.small { padding:3px 7px; font-size:10px; }
  button:disabled { opacity:.35; cursor:not-allowed; }
  select, input[type=text], input[type=number] { background:#020402; color:var(--grn); border:1px solid var(--dim); padding:6px 8px; border-radius:3px; font-family:inherit; font-size:12px; }
  input[type=text]:focus, input[type=number]:focus, select:focus { outline:1px solid var(--grn); }
  select { border-color:var(--grn); }
  .grid { display:flex; flex-wrap:wrap; gap:6px; }
  .row { display:flex; flex-wrap:wrap; gap:6px; align-items:center; }
  .muted { color:#5a9; font-size:11px; }
  .hidden { display:none !important; }
  .table-wrap { overflow:auto; max-height:340px; margin-top:6px; }
  table { width:100%; border-collapse:collapse; font-size:12px; }
  th, td { text-align:left; padding:5px 4px; border-bottom:1px solid #123; white-space:nowrap; }
  th { color:#5a9; font-weight:normal; text-transform:uppercase; font-size:10px; }
  td.num, th.num { text-align:right; }
  .badge { display:inline-block; font-size:10px; border:1px solid var(--dim); border-radius:2px; padding:0 4px; margin-right:3px; color:#8fd6a8; }
  .badge.hs { border-color:var(--amber); color:var(--amber); }
  .badge.wps { border-color:var(--cyan); color:var(--cyan); }
  pre#consoleOut { background:#020402; border:1px solid var(--dim); padding:8px; min-height:120px; max-height:360px; overflow:auto; white-space:pre-wrap; color:var(--txt); font-size:12px; margin:8px 0 0; }
  .toast { position:fixed; bottom:12px; left:50%; transform:translateX(-50%); background:#071a0d; border:1px solid var(--grn); padding:8px 14px; border-radius:3px; font-size:12px; opacity:0; transition:opacity .2s; pointer-events:none; z-index:99; }
  .toast.show { opacity:1; }
  .sep { border-top:1px dashed var(--dim); margin:10px 0; }
</style>
</head>
<body>
<header>
  <h1>ESP32 <span>MARAUDER // C3 WEBUI</span></h1>
  <div class="pills">
    <span class="pill" id="pillAp">AP: -</span>
    <span class="pill" id="pillHeap">Heap: -</span>
    <span class="pill" id="pillUp">Up: -</span>
    <span class="pill" id="pillSel">Targets: 0 AP / 0 STA</span>
  </div>
</header>

<div id="connBanner" class="banner warn hidden">Connection to the ESP32 AP lost — waiting for it to return...</div>

<div id="radioBanner" class="banner busy hidden">
  <div class="brow"><b id="radioLabel">-</b><span id="radioTime"></span></div>
  <div class="bar"><div id="radioBar"></div></div>
  <div class="hint" id="radioHint"></div>
</div>

<nav class="tabs">
  <button data-tab="wifi" class="active">Wi-Fi</button>
  <button data-tab="attacks">Attacks</button>
  <button data-tab="bt">Bluetooth</button>
  <button data-tab="console">Console</button>
  <button data-tab="system">System</button>
</nav>

<!-- ======================= WI-FI ======================= -->
<section class="tab active" id="tab-wifi">
  <div class="panel">
    <h2>Quick Wi-Fi Discovery <span class="muted">(keeps this AP online)</span></h2>
    <div class="row">
      <button onclick="quickStart()">Start</button>
      <button class="danger" onclick="quickStop()">Stop</button>
      <span class="muted" id="quickStatus">idle</span>
    </div>
    <div class="table-wrap">
      <table id="quickTable">
        <thead><tr><th>SSID</th><th>BSSID</th><th class="num">RSSI</th><th class="num">Ch</th><th>Security</th><th></th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
    <div class="muted" style="margin-top:6px">Uses the normal Wi-Fi scan API so the AP stays up. Results are a snapshot, not Marauder's packet engine.</div>
  </div>

  <div class="panel">
    <h2>Marauder Wi-Fi Scans <span class="muted">(AP drops while running, then auto-restores)</span></h2>
    <div class="row" style="margin-bottom:8px">
      <label class="muted">Duration</label>
      <select id="wifiDur">
        <option value="10">10 s</option>
        <option value="15">15 s</option>
        <option value="20" selected>20 s</option>
        <option value="30">30 s</option>
        <option value="60">60 s</option>
      </select>
      <span class="muted" id="wifiChanLabel">Channel: -</span>
    </div>
    <div class="grid">
      <button onclick="startPreset('ap_scan')">AP / Beacon scan</button>
      <button onclick="startPreset('ap_sta_scan')">AP + Station scan</button>
      <button onclick="startPreset('probe_scan')">Probe scan</button>
      <button onclick="startPreset('deauth_scan')">Deauth scan</button>
      <button onclick="startPreset('pmkid_scan')">PMKID / EAPOL scan</button>
      <button onclick="startPreset('raw_scan')">Raw sniff</button>
      <button onclick="startPreset('pwn_scan')">Pwnagotchi scan</button>
      <button onclick="startPreset('pine_scan')">PineAP scan</button>
      <button onclick="startPreset('multissid_scan')">MultiSSID scan</button>
      <button onclick="startPreset('sae_scan')">SAE commit scan</button>
      <button onclick="startPreset('remoteid_scan')">Remote ID scan</button>
      <button onclick="startPreset('mactrack_scan')">MAC tracker</button>
      <button onclick="startPreset('packetcount_scan')">Packet count</button>
      <button class="danger" onclick="stopRadio()">STOP</button>
    </div>
    <div class="sep"></div>
    <div class="row">
      <label class="muted">Scan channel (1-14)</label>
      <input type="number" id="chanInput" min="1" max="14" value="1" style="width:70px">
      <button onclick="setChannel()">Set channel</button>
      <span class="muted">Used by attacks and fixed-channel scans. The WebUI AP always stays on channel 1.</span>
    </div>
  </div>

  <div class="panel">
    <h2>Access Points <span class="muted" id="apCount"></span></h2>
    <div class="row" style="margin-bottom:6px">
      <button class="small" onclick="selectAllAps(true)">Select all</button>
      <button class="small" onclick="selectAllAps(false)">Deselect all</button>
      <button class="small danger" onclick="clearList('ap')">Clear AP list</button>
    </div>
    <div class="table-wrap">
      <table id="apTable">
        <thead><tr><th>#</th><th>Sel</th><th>SSID</th><th>BSSID</th><th class="num">RSSI</th><th class="num">Ch</th><th>Security</th><th class="num">Pkts</th><th>Flags</th><th></th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
  </div>

  <div class="panel">
    <h2>Stations <span class="muted" id="staCount"></span></h2>
    <div class="row" style="margin-bottom:6px">
      <button class="small" onclick="selectAllStations(true)">Select all</button>
      <button class="small" onclick="selectAllStations(false)">Deselect all</button>
      <button class="small danger" onclick="clearList('sta')">Clear station list</button>
    </div>
    <div class="table-wrap">
      <table id="staTable">
        <thead><tr><th>#</th><th>Sel</th><th>MAC</th><th class="num">AP #</th><th class="num">Pkts</th><th class="num">Seen</th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
  </div>

  <div class="panel">
    <h2>Probe Requests <span class="muted" id="probeCount"></span></h2>
    <div class="row" style="margin-bottom:6px">
      <button class="small danger" onclick="clearList('probes')">Clear probe list</button>
    </div>
    <div class="table-wrap">
      <table id="probeTable">
        <thead><tr><th>#</th><th>SSID</th><th class="num">Requests</th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
  </div>

  <div class="panel">
    <h2>SSID List <span class="muted" id="ssidCount"></span></h2>
    <div class="row" style="margin-bottom:6px">
      <input type="text" id="ssidName" placeholder="SSID name" maxlength="32" style="flex:1; min-width:140px">
      <button onclick="addSsid()">Add SSID</button>
    </div>
    <div class="row" style="margin-bottom:6px">
      <label class="muted">Generate</label>
      <input type="number" id="ssidGenCount" min="1" max="50" value="10" style="width:70px">
      <button onclick="genSsids()">Generate random</button>
      <button class="small danger" onclick="clearList('ssid')">Clear SSID list</button>
    </div>
    <div class="table-wrap">
      <table id="ssidTable">
        <thead><tr><th>#</th><th>SSID</th><th class="num">Ch</th><th></th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
  </div>
</section>

<!-- ======================= ATTACKS ======================= -->
<section class="tab" id="tab-attacks">
  <div class="panel">
    <h2>Attack Duration</h2>
    <div class="row">
      <select id="atkDur">
        <option value="5">5 s</option>
        <option value="10" selected>10 s</option>
        <option value="15">15 s</option>
        <option value="20">20 s</option>
        <option value="30">30 s</option>
        <option value="60">60 s</option>
      </select>
      <span class="muted">Every attack stops automatically and the AP is restored. Selected targets: <b id="atkSelLabel">0 AP / 0 STA</b></span>
    </div>
    <div class="muted" style="margin-top:6px">Select target APs/stations on the Wi-Fi tab first. The WebUI AP goes offline while the radio is attacking.</div>
  </div>

  <div class="panel">
    <h2>Deauthentication</h2>
    <div class="grid">
      <button onclick="startPreset('deauth_selected')">Deauth selected APs</button>
      <button onclick="startPreset('deauth_targeted')">Deauth selected APs to selected stations</button>
    </div>
    <div class="row" style="margin-top:8px">
      <input type="text" id="manualBssid" placeholder="AA:BB:CC:DD:EE:FF" maxlength="17" style="width:180px">
      <button onclick="deauthManual()">Deauth BSSID (manual)</button>
    </div>
  </div>

  <div class="panel">
    <h2>Beacon Spam</h2>
    <div class="grid">
      <button onclick="startPreset('beacon_ssid')">From SSID list</button>
      <button onclick="startPreset('beacon_random')">Random SSIDs</button>
      <button onclick="startPreset('beacon_aps')">From selected APs</button>
      <button onclick="startPreset('rickroll')">Rickroll</button>
      <button onclick="startPreset('funny')">Funny SSIDs</button>
    </div>
  </div>

  <div class="panel">
    <h2>Probe Spam</h2>
    <div class="grid">
      <button onclick="startPreset('probe_spam')">Probe request spam (selected APs)</button>
    </div>
  </div>

  <div class="panel">
    <h2>Targeted Frame Attacks</h2>
    <div class="grid">
      <button onclick="startPreset('badmsg_all')">Bad Msg (all)</button>
      <button onclick="startPreset('badmsg_targeted')">Bad Msg (targeted)</button>
      <button onclick="startPreset('sleep_all')">Sleep (all)</button>
      <button onclick="startPreset('sleep_targeted')">Sleep (targeted)</button>
    </div>
  </div>

  <div class="panel">
    <h2>Other Wi-Fi Attacks</h2>
    <div class="grid">
      <button onclick="startPreset('sae_attack')">SAE commit spam</button>
      <button onclick="startPreset('csa_attack')">Channel Switch (CSA)</button>
      <button onclick="startPreset('quiet_attack')">Quiet Time</button>
      <button class="danger" onclick="stopRadio()">STOP</button>
    </div>
  </div>
</section>

<!-- ======================= BLUETOOTH ======================= -->
<section class="tab" id="tab-bt">
  <div class="panel">
    <h2>Bluetooth Duration</h2>
    <div class="row">
      <select id="btDur">
        <option value="10">10 s</option>
        <option value="15">15 s</option>
        <option value="20" selected>20 s</option>
        <option value="30">30 s</option>
        <option value="60">60 s</option>
      </select>
      <span class="muted">BLE uses the shared radio but keeps the WebUI AP online.</span>
    </div>
  </div>

  <div class="panel">
    <h2>BLE Scanning</h2>
    <div class="grid">
      <button onclick="startPreset('bt_scan_all')">All devices</button>
      <button onclick="startPreset('bt_scan_airtag')">AirTag</button>
      <button onclick="startPreset('bt_scan_ibeacon')">iBeacon</button>
      <button onclick="startPreset('bt_scan_flipper')">Flipper</button>
      <button onclick="startPreset('bt_scan_flock')">Flock</button>
      <button onclick="startPreset('bt_scan_meta')">Meta / Rayban</button>
      <button onclick="startPreset('bt_scan_skim')">CC Skimmers</button>
      <button class="danger" onclick="stopRadio()">STOP</button>
    </div>
  </div>

  <div class="panel">
    <h2>BLE Spam</h2>
    <div class="grid">
      <button onclick="startPreset('bt_spam_sourapple')">Sour Apple</button>
      <button onclick="startPreset('bt_spam_applejuice')">Apple Juice</button>
      <button onclick="startPreset('bt_spam_windows')">Swiftpair / Windows</button>
      <button onclick="startPreset('bt_spam_samsung')">Samsung</button>
      <button onclick="startPreset('bt_spam_google')">Google</button>
      <button onclick="startPreset('bt_spam_flipper')">Flipper</button>
      <button onclick="startPreset('bt_spam_all')">All</button>
    </div>
  </div>

  <div class="panel">
    <h2>BLE Devices <span class="muted" id="bleCount"></span></h2>
    <div class="row" style="margin-bottom:6px">
      <button class="small danger" onclick="clearList('ble')">Clear BLE list</button>
    </div>
    <div class="table-wrap">
      <table id="bleTable">
        <thead><tr><th>#</th><th>Name</th><th>MAC</th><th class="num">RSSI</th><th>Type</th><th class="num">Seen</th></tr></thead>
        <tbody></tbody>
      </table>
    </div>
  </div>
</section>

<!-- ======================= CONSOLE ======================= -->
<section class="tab" id="tab-console">
  <div class="panel">
    <h2>Marauder Command Console</h2>
    <div class="row">
      <input type="text" id="cmdInput" placeholder="e.g. help" maxlength="150" style="flex:1; min-width:180px" onkeydown="if(event.key==='Enter')runConsole()">
      <label class="muted">Auto-stop</label>
      <select id="conDur">
        <option value="5">5 s</option>
        <option value="10">10 s</option>
        <option value="15" selected>15 s</option>
        <option value="20">20 s</option>
        <option value="30">30 s</option>
      </select>
      <button onclick="runConsole()">Run</button>
    </div>
    <div class="grid" style="margin-top:8px">
      <button class="small" onclick="runConsole('help')">help</button>
      <button class="small" onclick="runConsole('settings')">settings</button>
      <button class="small" onclick="runConsole('list -a')">list -a</button>
      <button class="small" onclick="runConsole('list -s')">list -s</button>
      <button class="small" onclick="runConsole('info')">info</button>
      <button class="small" onclick="runConsole('protocolinfo')">protocolinfo</button>
      <button class="small danger" onclick="runConsole('stopscan')">stopscan</button>
    </div>
    <pre id="consoleOut">Ready. Output of the last command appears here (and on USB serial).</pre>
    <div class="muted" style="margin-top:6px">Commands that start a scan or attack are auto-stopped after the selected duration so the AP comes back. Non-radio commands run immediately.</div>
  </div>
</section>

<!-- ======================= SYSTEM ======================= -->
<section class="tab" id="tab-system">
  <div class="panel">
    <h2>Device Status</h2>
    <table>
      <tbody>
        <tr><td>Firmware</td><td id="sysVersion">-</td></tr>
        <tr><td>Board</td><td id="sysBoard">-</td></tr>
        <tr><td>Hardware</td><td id="sysHw">-</td></tr>
        <tr><td>Chip / Flash</td><td id="sysChip">-</td></tr>
        <tr><td>Radio state</td><td id="sysRadio">-</td></tr>
        <tr><td>Scan channel</td><td id="sysChannel">-</td></tr>
        <tr><td>Free heap</td><td id="sysHeap">-</td></tr>
        <tr><td>CPU / Loop</td><td id="sysCpu">-</td></tr>
        <tr><td>Uptime</td><td id="sysUptime">-</td></tr>
        <tr><td>AP</td><td id="sysAp">-</td></tr>
        <tr><td>AP clients</td><td id="sysClients">-</td></tr>
      </tbody>
    </table>
  </div>

  <div class="panel">
    <h2>Settings <button class="small" onclick="loadSettings()" style="float:right">Reload</button></h2>
    <div id="settingsBox" class="muted">Open this tab to load settings.</div>
    <div class="muted" style="margin-top:6px">Boolean settings can be toggled here. Some settings only take effect after a reboot.</div>
  </div>

  <div class="panel">
    <h2>Maintenance</h2>
    <div class="grid">
      <button class="danger" onclick="rebootDevice()">Reboot ESP32</button>
      <button onclick="clearList('ap')">Clear APs</button>
      <button onclick="clearList('sta')">Clear stations</button>
      <button onclick="clearList('ssid')">Clear SSIDs</button>
      <button onclick="clearList('ble')">Clear BLE</button>
      <button onclick="clearList('probes')">Clear probes</button>
    </div>
  </div>
</section>

<div id="toast" class="toast"></div>
<script>
const $ = id => document.getElementById(id);
const esc = s => String(s == null ? '' : s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

let state = { status:null, aps:[], stations:[], ssids:[], bles:[], probes:[], quick:{status:'idle',networks:[]}, apTotal:0, staTotal:0, ssidTotal:0, bleTotal:0, probeTotal:0 };
let radioBusy = false;
let pollTimer = null;
let lastRadioKind = 0;
let toastTimer = null;
let currentTab = 'wifi';

function toast(msg) {
  const t = $('toast');
  t.textContent = msg;
  t.classList.add('show');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => t.classList.remove('show'), 2600);
}
function fmtKb(b) { return (b / 1024).toFixed(1) + ' KB'; }
function fmtUptime(s) {
  s = Math.floor(s || 0);
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60;
  return (h ? h + 'h ' : '') + m + 'm ' + sec + 's';
}
function secs(id) { return parseInt($(id).value, 10) || 10; }

async function jget(path) {
  const r = await fetch(path, {cache:'no-store'});
  const text = await r.text();
  let data = {};
  try { data = JSON.parse(text); } catch (e) { data = {raw:text}; }
  if (!r.ok) {
    const err = new Error(data.error || ('HTTP ' + r.status));
    err.data = data;
    throw err;
  }
  return data;
}

async function pollStatus() {
  clearTimeout(pollTimer);
  if (radioBusy) { pollTimer = setTimeout(pollStatus, 1000); return; }
  try {
    const s = await jget('/api/status');
    state.status = s;
    $('connBanner').classList.add('hidden');
    renderStatus(s);
    handleRadioState(s);
    pollTimer = setTimeout(pollStatus, 1500);
  } catch (e) {
    $('connBanner').classList.remove('hidden');
    pollTimer = setTimeout(pollStatus, 1500);
  }
}

function handleRadioState(s) {
  if (s.radio_kind && s.radio_kind !== 0) {
    lastRadioKind = s.radio_kind;
    showRadioBanner(s.radio_kind, s.radio_label, s.elapsed_ms, s.duration_ms);
  } else {
    if (lastRadioKind !== 0) { lastRadioKind = 0; refreshLists(); }
    hideRadioBanner();
  }
}

function showRadioBanner(kind, label, elapsed, dur) {
  $('radioBanner').classList.remove('hidden');
  $('radioLabel').textContent = label || 'Radio active';
  $('radioHint').textContent = (kind === 1)
    ? 'Single radio: the WebUI AP is offline while this runs. The page reconnects automatically when it finishes.'
    : 'Bluetooth is using the shared radio. The WebUI AP stays online.';
  updateRadioBanner(elapsed || 0, dur || 0);
}
function updateRadioBanner(elapsed, dur) {
  if (dur > 0) {
    const pct = Math.max(0, Math.min(100, Math.round(elapsed / dur * 100)));
    $('radioBar').style.width = pct + '%';
    $('radioTime').textContent = Math.max(0, Math.ceil((dur - elapsed) / 1000)) + ' s left';
  } else {
    $('radioBar').style.width = '0%';
    $('radioTime').textContent = '';
  }
}
function hideRadioBanner() {
  $('radioBanner').classList.add('hidden');
  $('radioBar').style.width = '0%';
}

let radioGen = 0;
function waitForRadio(kind, label, durMs) {
  lastRadioKind = kind;
  if (kind !== 1) { showRadioBanner(kind, label, 0, durMs); return; }
  radioBusy = true;
  const myGen = ++radioGen;
  const start = Date.now();
  let checking = false;
  showRadioBanner(1, label, 0, durMs);
  const cancel = (msg) => {
    if (myGen !== radioGen) return;
    radioGen++;
    radioBusy = false;
    lastRadioKind = 0;
    hideRadioBanner();
    toast(msg);
    refreshLists();
    pollStatus();
  };
  const tick = () => {
    if (myGen !== radioGen) return;
    const elapsed = Date.now() - start;
    if (elapsed < durMs) {
      updateRadioBanner(elapsed, durMs);
      if (elapsed > 900 && !checking) {
        checking = true;
        fetch('/api/status', {cache:'no-store'})
          .then(r => r.ok ? r.json() : null)
          .then(s => { if (s && s.radio_kind === 0) cancel('Radio operation did not start'); })
          .catch(() => {})
          .finally(() => { checking = false; });
      }
      setTimeout(tick, 250);
    } else {
      updateRadioBanner(durMs, durMs);
      $('radioLabel').textContent = 'Restoring Wi-Fi AP...';
      setTimeout(tryReconnect, 1200);
    }
  };
  tick();
}

async function tryReconnect() {
  try {
    const s = await jget('/api/status');
    if (s.radio_kind !== 0) {
      showRadioBanner(1, s.radio_label, s.elapsed_ms, s.duration_ms);
      setTimeout(tryReconnect, 800);
      return;
    }
    radioBusy = false;
    lastRadioKind = 0;
    radioGen++;
    hideRadioBanner();
    $('connBanner').classList.add('hidden');
    state.status = s;
    renderStatus(s);
    refreshLists();
    pollStatus();
    toast('AP restored');
  } catch (e) {
    setTimeout(tryReconnect, 1000);
  }
}

async function refreshLists() {
  if (radioBusy) return;
  try {
    const res = await Promise.all([
      jget('/api/aps'), jget('/api/stations'), jget('/api/ssids'),
      jget('/api/ble'), jget('/api/probes'), jget('/api/wifi/quick')
    ]);
    state.aps = res[0].access_points || [];
    state.apTotal = res[0].count || 0;
    state.stations = res[1].stations || [];
    state.staTotal = res[1].count || 0;
    state.ssids = res[2].ssids || [];
    state.ssidTotal = res[2].count || 0;
    state.bles = res[3].devices || [];
    state.bleTotal = res[3].count || 0;
    state.probes = res[4].probes || [];
    state.probeTotal = res[4].count || 0;
    state.quick = res[5] || {status:'idle', networks:[]};
    renderAll();
  } catch (e) { /* connection problems are shown by pollStatus */ }
}

function renderStatus(s) {
  $('pillAp').textContent = 'AP ' + s.ap_ssid + ' · ' + s.ap_ip;
  $('pillHeap').textContent = 'Heap ' + fmtKb(s.free_heap) + ' / ' + fmtKb(s.total_heap);
  $('pillUp').textContent = 'Up ' + fmtUptime(s.uptime_s);
  $('pillSel').textContent = 'Targets: ' + s.sel_aps + ' AP / ' + s.sel_sta + ' STA';
  $('atkSelLabel').textContent = s.sel_aps + ' AP / ' + s.sel_sta + ' STA';
  $('wifiChanLabel').textContent = 'Channel: ' + s.channel;
  $('sysVersion').textContent = s.version || '-';
  $('sysBoard').textContent = s.board || '-';
  $('sysHw').textContent = s.hardware || '-';
  $('sysChip').textContent = (s.chip || '-') + ' / ' + (s.flash_mb || '-') + ' MB';
  $('sysRadio').textContent = s.scanning ? ('Active (mode ' + s.mode + ')') : 'Idle';
  $('sysChannel').textContent = s.channel;
  $('sysHeap').textContent = fmtKb(s.free_heap) + ' / ' + fmtKb(s.total_heap);
  $('sysCpu').textContent = s.cpu_mhz + ' MHz / ' + s.loop_hz + ' Hz loop';
  $('sysUptime').textContent = fmtUptime(s.uptime_s);
  $('sysAp').textContent = s.ap_ssid + ' @ ' + s.ap_ip;
  $('sysClients').textContent = s.ap_clients;
  $('apCount').textContent = '(' + s.ap_count + ')';
  $('staCount').textContent = '(' + s.sta_count + ')';
  $('ssidCount').textContent = '(' + s.ssid_count + ')';
  $('bleCount').textContent = '(' + s.ble_count + ')';
  $('probeCount').textContent = '(' + s.probe_count + ')';
  if (document.activeElement !== $('chanInput')) $('chanInput').value = s.channel;
}

function renderAll() {
  renderQuick();
  renderAps();
  renderStations();
  renderProbes();
  renderSsids();
  renderBles();
  if (state.status) renderStatus(state.status);
}

function renderQuick() {
  const q = state.quick || {status:'idle', networks:[]};
  $('quickStatus').textContent = q.status === 'scanning' ? 'scanning...' : (q.status === 'done' ? (q.networks.length + ' networks') : q.status);
  const tb = document.querySelector('#quickTable tbody');
  tb.innerHTML = '';
  const nets = q.networks || [];
  nets.forEach(n => {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + esc(n.ssid || '(hidden)') + '</td><td>' + esc(n.bssid) + '</td>' +
      '<td class="num">' + n.rssi + '</td><td class="num">' + n.channel + '</td>' +
      '<td>' + esc(String(n.enc || '').replace(/[\[\]]/g,'')) + '</td>' +
      '<td><button class="small danger" onclick="deauthBssid(\'' + esc(n.bssid) + '\')">Deauth</button></td>';
    tb.appendChild(tr);
  });
  if (!nets.length) tb.innerHTML = '<tr><td colspan="6" class="muted">No networks yet. Press Start.</td></tr>';
}

function renderAps() {
  const tb = document.querySelector('#apTable tbody');
  tb.innerHTML = '';
  state.aps.forEach(a => {
    const tr = document.createElement('tr');
    let flags = '';
    if (a.wps) flags += '<span class="badge wps">WPS</span>';
    if (a.hs) flags += '<span class="badge hs">HS</span>';
    if (a.sta) flags += '<span class="badge">' + a.sta + ' STA</span>';
    tr.innerHTML = '<td>' + a.i + '</td>' +
      '<td><input type="checkbox" ' + (a.sel ? 'checked' : '') + ' onchange="toggleAp(' + a.i + ')"></td>' +
      '<td>' + esc(a.ssid || '(hidden)') + '</td><td>' + esc(a.bssid) + '</td>' +
      '<td class="num">' + a.rssi + '</td><td class="num">' + a.ch + '</td>' +
      '<td>' + esc(String(a.sec || '').replace(/[\[\]]/g,'')) + '</td>' +
      '<td class="num">' + a.pkts + '</td><td>' + (flags || '<span class="muted">-</span>') + '</td>' +
      '<td><button class="small danger" onclick="deauthBssid(\'' + esc(a.bssid) + '\')">Deauth</button></td>';
    tb.appendChild(tr);
  });
  if (!state.aps.length) tb.innerHTML = '<tr><td colspan="10" class="muted">No APs. Run a Marauder scan.</td></tr>';
  else if (state.apTotal > state.aps.length) tb.insertAdjacentHTML('beforeend', '<tr><td colspan="10" class="muted">Showing first ' + state.aps.length + ' of ' + state.apTotal + '</td></tr>');
}

function renderStations() {
  const tb = document.querySelector('#staTable tbody');
  tb.innerHTML = '';
  state.stations.forEach(s => {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + s.i + '</td>' +
      '<td><input type="checkbox" ' + (s.sel ? 'checked' : '') + ' onchange="toggleSta(' + s.i + ')"></td>' +
      '<td>' + esc(s.mac) + '</td><td class="num">' + s.ap + '</td>' +
      '<td class="num">' + s.pkts + '</td><td class="num">' + s.seen + 's</td>';
    tb.appendChild(tr);
  });
  if (!state.stations.length) tb.innerHTML = '<tr><td colspan="6" class="muted">No stations. Run an AP + Station scan.</td></tr>';
  else if (state.staTotal > state.stations.length) tb.insertAdjacentHTML('beforeend', '<tr><td colspan="6" class="muted">Showing first ' + state.stations.length + ' of ' + state.staTotal + '</td></tr>');
}

function renderProbes() {
  const tb = document.querySelector('#probeTable tbody');
  tb.innerHTML = '';
  state.probes.forEach(p => {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + p.i + '</td><td>' + esc(p.ssid || '(hidden)') + '</td><td class="num">' + p.req + '</td>';
    tb.appendChild(tr);
  });
  if (!state.probes.length) tb.innerHTML = '<tr><td colspan="3" class="muted">No probe requests captured.</td></tr>';
}

function renderSsids() {
  const tb = document.querySelector('#ssidTable tbody');
  tb.innerHTML = '';
  state.ssids.forEach(s => {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + s.i + '</td><td>' + esc(s.ssid) + '</td><td class="num">' + s.ch + '</td>' +
      '<td><button class="small danger" onclick="removeSsid(' + s.i + ')">Remove</button></td>';
    tb.appendChild(tr);
  });
  if (!state.ssids.length) tb.innerHTML = '<tr><td colspan="4" class="muted">SSID list is empty.</td></tr>';
}

function renderBles() {
  const tb = document.querySelector('#bleTable tbody');
  tb.innerHTML = '';
  state.bles.forEach(b => {
    const tr = document.createElement('tr');
    tr.innerHTML = '<td>' + b.i + '</td><td>' + esc(b.name || '(unnamed)') + '</td><td>' + esc(b.mac) + '</td>' +
      '<td class="num">' + b.rssi + '</td><td>' + esc(b.type || '-') + '</td><td class="num">' + b.seen + 's</td>';
    tb.appendChild(tr);
  });
  if (!state.bles.length) tb.innerHTML = '<tr><td colspan="6" class="muted">No BLE devices yet.</td></tr>';
}

async function toggleAp(i) {
  try { await jget('/api/select?type=ap&indices=' + i); setTimeout(refreshLists, 300); } catch (e) { toast(e.message); }
}
async function toggleSta(i) {
  try { await jget('/api/select?type=sta&indices=' + i); setTimeout(refreshLists, 300); } catch (e) { toast(e.message); }
}
async function selectAllAps(sel) {
  const list = state.aps.filter(a => sel ? !a.sel : a.sel).map(a => a.i);
  if (!list.length) return;
  try { await jget('/api/select?type=ap&indices=' + list.join(',')); setTimeout(refreshLists, 300); } catch (e) { toast(e.message); }
}
async function selectAllStations(sel) {
  const list = state.stations.filter(s => sel ? !s.sel : s.sel).map(s => s.i);
  if (!list.length) return;
  try { await jget('/api/select?type=sta&indices=' + list.join(',')); setTimeout(refreshLists, 300); } catch (e) { toast(e.message); }
}

async function startPreset(preset, extra) {
  if (radioBusy) return;
  const isBt = preset.indexOf('bt_') === 0;
  const isAtk = !isBt && (preset.indexOf('deauth') === 0 || preset.indexOf('beacon') === 0 ||
    preset.indexOf('probe_spam') === 0 || preset.indexOf('badmsg') === 0 || preset.indexOf('sleep') === 0 ||
    preset.indexOf('sae_attack') === 0 || preset.indexOf('csa_attack') === 0 || preset.indexOf('quiet_attack') === 0);
  const dur = secs(isBt ? 'btDur' : (isAtk ? 'atkDur' : 'wifiDur')) * 1000;
  let url = '/api/action?preset=' + encodeURIComponent(preset) + '&dur=' + dur;
  if (extra && extra.bssid) url += '&bssid=' + encodeURIComponent(extra.bssid);
  try {
    const d = await jget(url);
    if (d.kind === 1) waitForRadio(1, d.label, d.dur_ms);
    else if (d.kind === 2) waitForRadio(2, d.label, d.dur_ms);
    toast('Started: ' + d.label);
  } catch (e) {
    toast((e.data && e.data.error) || e.message);
  }
}
function deauthBssid(bssid) { startPreset('deauth_bssid', {bssid:bssid}); }
function deauthManual() {
  const b = $('manualBssid').value.trim();
  if (!/^([0-9A-Fa-f]{2}:){5}[0-9A-Fa-f]{2}$/.test(b)) { toast('Enter a valid BSSID (AA:BB:CC:DD:EE:FF)'); return; }
  deauthBssid(b);
}
async function stopRadio() {
  try {
    await jget('/api/radio/stop');
    radioGen++;
    toast('Stop requested');
    if (lastRadioKind === 1) { radioBusy = true; setTimeout(tryReconnect, 1500); }
  } catch (e) { toast((e.data && e.data.error) || e.message); }
}

async function quickStart() {
  try { await jget('/api/wifi/quick/start'); $('quickStatus').textContent = 'scanning...'; setTimeout(refreshLists, 500); }
  catch (e) { toast((e.data && e.data.error) || e.message); }
}
async function quickStop() {
  try { await jget('/api/wifi/quick/stop'); setTimeout(refreshLists, 300); }
  catch (e) { toast(e.message); }
}

async function setChannel() {
  const ch = parseInt($('chanInput').value, 10);
  if (!(ch >= 1 && ch <= 14)) { toast('Channel must be 1-14'); return; }
  try { await jget('/api/channel?ch=' + ch); toast('Scan channel set to ' + ch); }
  catch (e) { toast(e.message); }
}

async function addSsid() {
  const name = $('ssidName').value.trim();
  if (!name) return;
  try { await jget('/api/ssid/add?name=' + encodeURIComponent(name)); $('ssidName').value = ''; toast('SSID added'); setTimeout(refreshLists, 300); }
  catch (e) { toast(e.message); }
}
async function genSsids() {
  const n = Math.max(1, Math.min(50, parseInt($('ssidGenCount').value, 10) || 10));
  try { await jget('/api/ssid/gen?n=' + n); toast('Generating ' + n + ' SSIDs'); setTimeout(refreshLists, 500); }
  catch (e) { toast(e.message); }
}
async function removeSsid(i) {
  try { await jget('/api/ssid/remove?index=' + i); setTimeout(refreshLists, 300); }
  catch (e) { toast(e.message); }
}
async function clearList(what) {
  try { await jget('/api/clear?what=' + what); toast('Cleared'); setTimeout(refreshLists, 400); }
  catch (e) { toast(e.message); }
}

async function runConsole(cmdOverride) {
  const cmd = (typeof cmdOverride === 'string' ? cmdOverride : $('cmdInput').value).trim();
  if (!cmd) return;
  if (typeof cmdOverride !== 'string') $('cmdInput').value = '';
  const dur = secs('conDur') * 1000;
  $('consoleOut').textContent = '> ' + cmd + '\n(running...)';
  try {
    const d = await jget('/api/console/run?cmd=' + encodeURIComponent(cmd) + '&dur=' + dur);
    if (!d.ok) { $('consoleOut').textContent = '> ' + cmd + '\n' + (d.error || 'failed'); return; }
    $('consoleOut').textContent = '> ' + cmd + '\n' + (d.output || '(no output)');
    if (d.kind === 1) waitForRadio(1, d.label || cmd, d.dur_ms);
    else if (d.kind === 2) waitForRadio(2, d.label || cmd, d.dur_ms);
  } catch (e) {
    $('consoleOut').textContent = '> ' + cmd + '\n' + ((e.data && e.data.error) || e.message);
  }
}

async function loadSettings() {
  $('settingsBox').innerHTML = '<span class="muted">Loading...</span>';
  try {
    const d = await jget('/api/console/run?cmd=' + encodeURIComponent('settings') + '&dur=0');
    parseSettings(d.output || '');
  } catch (e) {
    $('settingsBox').innerHTML = '<span class="muted">Failed to load settings: ' + esc((e.data && e.data.error) || e.message) + '</span>';
  }
}
function parseSettings(text) {
  const re = /Name: ([^\n]+)\nType: ([^\n]+)\nValue: ([^\n]*)/g;
  let m; const rows = [];
  while ((m = re.exec(text)) !== null) rows.push({name:m[1].trim(), type:m[2].trim(), value:m[3].trim()});
  if (!rows.length) { $('settingsBox').innerHTML = '<pre style="white-space:pre-wrap;margin:0">' + esc(text || '(no output)') + '</pre>'; return; }
  let html = '<div class="table-wrap"><table><thead><tr><th>Setting</th><th>Type</th><th>Value</th><th></th></tr></thead><tbody>';
  rows.forEach(r => {
    let act = '';
    if (r.type === 'bool') {
      const on = (r.value === 'true' || r.value === '1');
      act = '<button class="small ' + (on ? 'danger' : '') + '" onclick="setSetting(\'' + esc(r.name) + '\',' + (on ? 0 : 1) + ')">' + (on ? 'Disable' : 'Enable') + '</button>';
    }
    html += '<tr><td>' + esc(r.name) + '</td><td>' + esc(r.type) + '</td><td>' + esc(r.value) + '</td><td>' + act + '</td></tr>';
  });
  html += '</tbody></table></div>';
  $('settingsBox').innerHTML = html;
}
async function setSetting(name, enable) {
  try {
    await jget('/api/settings/set?name=' + encodeURIComponent(name) + '&enable=' + (enable ? 1 : 0));
    toast('Setting updated');
    setTimeout(loadSettings, 500);
    setTimeout(refreshLists, 500);
  } catch (e) { toast(e.message); }
}

async function rebootDevice() {
  if (!confirm('Reboot the ESP32-C3?')) return;
  try { await fetch('/api/reboot', {cache:'no-store'}); } catch (e) {}
  radioGen++;
  radioBusy = true;
  hideRadioBanner();
  $('connBanner').classList.remove('hidden');
  setTimeout(() => { radioBusy = false; tryReconnect(); }, 4000);
}

document.querySelectorAll('nav.tabs button').forEach(b => b.addEventListener('click', () => {
  document.querySelectorAll('nav.tabs button').forEach(x => x.classList.remove('active'));
  b.classList.add('active');
  document.querySelectorAll('.tab').forEach(t => t.classList.remove('active'));
  $('tab-' + b.dataset.tab).classList.add('active');
  currentTab = b.dataset.tab;
  if (currentTab === 'system') loadSettings();
  refreshLists();
}));

pollStatus();
refreshLists();
setInterval(() => { if (!radioBusy && !document.hidden) refreshLists(); }, 3000);
</script>
</body>
</html>
)=====";

#endif
