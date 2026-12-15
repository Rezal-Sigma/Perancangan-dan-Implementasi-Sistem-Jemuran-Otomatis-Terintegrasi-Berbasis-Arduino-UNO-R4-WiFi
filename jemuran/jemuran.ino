#include <WiFiS3.h>
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "Arduino_LED_Matrix.h"
#include <math.h>

// ================= PENGATURAN WIFI (WAJIB 2.4 GHz) =================
char ssid[] = "NAMA_WIFI_KAMU";
char pass[] = "PASSWORD_WIFI_KAMU";

// ================= PENGATURAN PIN & PARAMETER =================
const int pinHujan = 7;   // Digital Out (0 = Hujan, 1 = Kering)
const int pinServo = 6;   // PWM Servo (0 = Buka/Keluar, 90 = Tutup/Masuk)
const int pinMQ135 = A0;  // Analog Out MQ-135 (0 - 1023)

const int batasUdaraJelek = 500; // >= 500 -> servo menutup
const int batasUdaraAman  = 450; // < 450  -> kembali membuka (histeresis)
const float R0_CLEAN_AIR  = 1.62; // Konstanta kalibrasi udara bersih MQ-135

Servo s1;
LiquidCrystal_I2C lcd(0x27, 16, 2); // Ubah ke 0x3F jika layar LCD kosong
ArduinoLEDMatrix matrix;
WiFiServer server(80);

// Ikon LED Matrix 12x8 bawaan UNO R4 WiFi
const uint32_t ikonCerah[] = { 0x0602040F, 0x05FA5FA0, 0xF0204060 };
const uint32_t ikonTutup[] = { 0x0F03FC7F, 0xE7FE0002, 0x48490000 };

// Variabel status & perhitungan real-time
int rawHujan = 1;
bool hujan = false;
int nilaiMQ = 0;
float teganganMQ = 0.0;
float nilaiPPM = 0.0;
int persenPolusi = 0;
bool udaraJelek = false;
bool statusMasuk = false;
String modeKontrol = "AUTO";
String barisLCD1 = "";
String barisLCD2 = "";
unsigned long lastSensorMs = 0;

// ================= ANTARMUKA WEB SCADA / IIoT =================
const char INDEX_HTML[] = R"=====(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>IIoT Smart Clothesline Telemetry</title>
<style>
  :root{
    --bg:#090d16;--panel:#111827;--panel2:#0d1320;--border:#1f2937;
    --text:#f3f4f6;--muted:#9ca3af;--accent:#38bdf8;--warn:#f59e0b;
    --danger:#ef4444;--ok:#10b981;
  }
  *{box-sizing:border-box;margin:0;padding:0}
  body{
    background:var(--bg);color:var(--text);
    font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif;
    padding:16px;max-width:980px;margin:0 auto;line-height:1.4;
  }
  .mono{font-family:ui-monospace,SFMono-Regular,Menlo,Consolas,monospace}
  .topbar{
    display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;
    gap:12px;padding:14px 18px;background:var(--panel);border:1px solid var(--border);
    border-radius:12px;margin-bottom:14px;
  }
  .sys-tag{font-size:11px;color:var(--accent);letter-spacing:1.2px;font-weight:700}
  .sys-title{font-size:18px;font-weight:700;letter-spacing:.2px;margin-top:2px}
  .telemetry-pills{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
  .t-pill{
    background:var(--panel2);border:1px solid var(--border);padding:6px 10px;
    border-radius:8px;font-size:11px;color:var(--muted);display:flex;align-items:center;gap:6px;
  }
  .dot{width:8px;height:8px;border-radius:50%;background:var(--ok);box-shadow:0 0 8px var(--ok)}
  .dot.err{background:var(--danger);box-shadow:0 0 8px var(--danger)}
  .grid{display:grid;grid-template-columns:1.15fr .85fr;gap:14px}
  @media(max-width:740px){.grid{grid-template-columns:1fr}}
  .card{
    background:var(--panel);border:1px solid var(--border);border-radius:12px;
    padding:16px;margin-bottom:14px;
  }
  .card-hdr{
    display:flex;justify-content:space-between;align-items:center;
    margin-bottom:12px;padding-bottom:8px;border-bottom:1px solid var(--border);
  }
  .card-title{font-size:11px;text-transform:uppercase;letter-spacing:1.1px;color:var(--muted);font-weight:700}
  .pin-tag{font-size:11px;color:var(--accent);background:#0c2438;padding:2px 8px;border-radius:4px}
  .twin-wrap{
    display:grid;grid-template-columns:160px 1fr;gap:16px;align-items:center;
    background:var(--panel2);border:1px solid var(--border);border-radius:10px;padding:12px;
  }
  @media(max-width:460px){.twin-wrap{grid-template-columns:1fr;text-align:center}}
  .state-big{font-size:23px;font-weight:800;letter-spacing:.5px}
  .c-open{color:var(--accent)}
  .c-close{color:var(--warn)}
  .state-sub{font-size:13px;color:var(--muted);margin-top:4px}
  .rule-box{
    margin-top:8px;font-size:11px;color:#cbd5e1;background:#162033;
    padding:5px 8px;border-radius:6px;border-left:3px solid var(--accent);
  }
  .btn-group{display:grid;grid-template-columns:repeat(3,1fr);gap:8px;margin-top:12px}
  button{
    background:var(--panel2);color:var(--muted);border:1px solid var(--border);
    padding:11px 8px;border-radius:8px;font-size:11px;font-weight:700;letter-spacing:.5px;
    cursor:pointer;transition:.15s;
  }
  button:hover{border-color:#374151;color:var(--text)}
  button.active{background:#0284c7;color:#fff;border-color:#38bdf8}
  button.active.warn-btn{background:#d97706;border-color:#fbbf24}
  .calc-grid{
    display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:10px;
  }
  @media(max-width:480px){.calc-grid{grid-template-columns:repeat(2,1fr)}}
  .calc-box{
    background:var(--panel2);border:1px solid var(--border);border-radius:8px;padding:8px 10px;
  }
  .calc-lbl{font-size:10px;color:var(--muted);text-transform:uppercase}
  .calc-num{font-size:15px;font-weight:700;color:var(--text);margin-top:2px;font-variant-numeric:tabular-nums}
  .metric-val{font-size:28px;font-weight:800;margin:2px 0;font-variant-numeric:tabular-nums}
  .metric-unit{font-size:12px;color:var(--muted);font-weight:500}
  .badge{display:inline-block;padding:3px 8px;border-radius:5px;font-size:11px;font-weight:700}
  .b-ok{background:#064e3b;color:#34d399}
  .b-rain{background:#1e3a8a;color:#60a5fa}
  .b-warn{background:#78350f;color:#fbbf24}
  .b-crit{background:#7f1d1d;color:#fca5a5}
  .chart-box{
    background:var(--panel2);border:1px solid var(--border);border-radius:8px;
    padding:8px;margin-top:10px;
  }
  .chart-legend{display:flex;justify-content:space-between;font-size:10px;color:var(--muted);margin-bottom:4px}
  .lcd-bezel{background:#0b131e;border:1px solid #334155;border-radius:10px;padding:10px}
  .lcd-screen{
    background:#134e2a;border:2px solid #062814;border-radius:6px;padding:10px 12px;
    color:#bef264;font-size:15px;font-weight:700;letter-spacing:1.8px;line-height:1.5;
    box-shadow:inset 0 2px 10px rgba(0,0,0,.6);
  }
  .log-box{
    background:var(--panel2);border:1px solid var(--border);border-radius:8px;
    padding:10px;height:158px;overflow-y:auto;font-size:11px;color:#cbd5e1;
  }
  .log-item{padding:4px 0;border-bottom:1px dashed #1f2937}
  .log-item:last-child{border-bottom:none}
  .log-time{color:var(--accent);margin-right:6px}
</style>
</head>
<body>

  <div class="topbar">
    <div>
      <div class="sys-tag mono">LIVE EDGE TELEMETRY // ARDUINO UNO R4 WIFI</div>
      <div class="sys-title">Smart Clothesline Control Console</div>
    </div>
    <div class="telemetry-pills mono">
      <div class="t-pill"><span id="dot" class="dot"></span><span id="connTxt">STREAMING</span></div>
      <div class="t-pill">UPTIME <span id="upTxt" style="color:#f3f4f6">00:00:00</span></div>
      <div class="t-pill">RATE <span id="rttTxt" style="color:#f3f4f6">-- ms</span></div>
    </div>
  </div>

  <div class="grid">
    <!-- KOLOM KIRI: AKTUATOR & REAL-TIME COMPUTATION MQ-135 -->
    <div>
      <div class="card">
        <div class="card-hdr">
          <span class="card-title">Actuator Digital Twin</span>
          <span class="pin-tag mono">PWM D6 &bull; <span id="angBadge">0&deg;</span></span>
        </div>
        <div class="twin-wrap">
          <svg viewBox="0 0 160 110" width="160" height="110" style="margin:0 auto;display:block">
            <rect x="18" y="20" width="6" height="78" rx="2" fill="#334155"/>
            <line x1="24" y1="78" x2="144" y2="78" stroke="#475569" stroke-width="3" stroke-dasharray="4 3"/>
            <path d="M55 78 L50 96 L72 96 L67 78 Z" fill="#38bdf8" opacity="0.75"/>
            <path d="M88 78 L83 96 L105 96 L100 78 Z" fill="#818cf8" opacity="0.75"/>
            <path d="M120 78 L115 96 L137 96 L132 78 Z" fill="#34d399" opacity="0.75"/>
            <rect x="10" y="14" width="22" height="16" rx="3" fill="#0284c7"/>
            <circle cx="21" cy="22" r="4" fill="#e0f2fe"/>
            <g id="canopyGroup" style="transform-origin:21px 22px;transition:transform .4s cubic-bezier(.22,1,.36,1)">
              <rect x="21" y="18" width="124" height="7" rx="3" fill="#f59e0b"/>
              <line x1="21" y1="22" x2="80" y2="22" stroke="#fef3c7" stroke-width="2"/>
            </g>
          </svg>
          <div>
            <div id="sState" class="state-big c-open">DEPLOYED (0&deg;)</div>
            <div id="sReason" class="state-sub">Menghubungkan ke sensor...</div>
            <div id="sRule" class="rule-box mono">LOGIC: AUTO CLOSED-LOOP</div>
          </div>
        </div>
        <div class="btn-group">
          <button id="bAUTO" class="active" onclick="setMode('AUTO')">AUTO (SENSOR)</button>
          <button id="bOPEN" onclick="setMode('OPEN')">FORCE OPEN (0&deg;)</button>
          <button id="bCLOSE" onclick="setMode('CLOSE')">FORCE CLOSE (90&deg;)</button>
        </div>
      </div>

      <div class="card" style="margin-bottom:0">
        <div class="card-hdr">
          <span class="card-title">MQ-135 Real-Time Computation</span>
          <span class="pin-tag mono">ADC A0 &bull; LIMIT 500</span>
        </div>
        <div style="display:flex;justify-content:space-between;align-items:baseline">
          <div class="metric-val mono"><span id="mqVal">0</span> <span class="metric-unit">/ 1023 ADC</span></div>
          <span id="mqBadge" class="badge b-ok">NOMINAL</span>
        </div>

        <!-- 4 Kotak Perhitungan Live Real-Time -->
        <div class="calc-grid mono">
          <div class="calc-box">
            <div class="calc-lbl">Voltage (Vout)</div>
            <div class="calc-num" id="vOut">0.00 V</div>
          </div>
          <div class="calc-box">
            <div class="calc-lbl">Est. Gas (PPM)</div>
            <div class="calc-num" id="ppmVal">0.0 ppm</div>
          </div>
          <div class="calc-box">
            <div class="calc-lbl">Pollution Index</div>
            <div class="calc-num" id="pctVal">0%</div>
          </div>
          <div class="calc-box">
            <div class="calc-lbl">Delta (&Delta;/s)</div>
            <div class="calc-num" id="deltaVal">0.0</div>
          </div>
        </div>

        <div class="chart-box">
          <div class="chart-legend mono">
            <span>LIVE STREAM (20S WINDOW)</span>
            <span style="color:#f59e0b">--- LIMIT: 500 (HYST: 450)</span>
          </div>
          <svg id="mqChart" viewBox="0 0 360 95" width="100%" height="95" preserveAspectRatio="none">
            <line x1="0" y1="48.5" x2="360" y2="48.5" stroke="#f59e0b" stroke-width="1" stroke-dasharray="4 4"/>
            <line x1="0" y1="53.2" x2="360" y2="53.2" stroke="#475569" stroke-width="1" stroke-dasharray="2 3"/>
            <polyline id="mqLine" fill="none" stroke="#38bdf8" stroke-width="2.2" points="0,90 360,90"/>
          </svg>
        </div>
      </div>
    </div>

    <!-- KOLOM KANAN: SENSOR HUJAN, LCD MIRROR & EVENT LOG -->
    <div>
      <div class="card">
        <div class="card-hdr">
          <span class="card-title">Precipitation Sensor</span>
          <span class="pin-tag mono">DIGITAL D7</span>
        </div>
        <div style="display:flex;justify-content:space-between;align-items:center">
          <div>
            <div id="rainVal" class="metric-val">DRY / CLEAR</div>
            <div class="metric-unit mono">RAW PIN STATE: <span id="rainRaw">HIGH (1)</span></div>
          </div>
          <span id="rainBadge" class="badge b-ok">NO RAIN</span>
        </div>
      </div>

      <div class="card">
        <div class="card-hdr">
          <span class="card-title">I2C LCD 16&times;2 Hardware Mirror</span>
          <span class="pin-tag mono">ADDR 0x27</span>
        </div>
        <div class="lcd-bezel">
          <div class="lcd-screen mono">
            <div id="lcd1">H:TDK MQ:0</div>
            <div id="lcd2">KELUAR: AMAN</div>
          </div>
        </div>
      </div>

      <div class="card" style="margin-bottom:0">
        <div class="card-hdr">
          <span class="card-title">System Event Audit Log</span>
          <span class="pin-tag mono" id="logCount">0 EVENTS</span>
        </div>
        <div id="logBox" class="log-box mono"></div>
      </div>
    </div>
  </div>

<script>
const historyMQ = Array(50).fill(0);
let lastStateKey = '';
let eventCounter = 0;
let prevMQ = null;
let prevTime = null;

function fmtUptime(sec){
  const h = String(Math.floor(sec/3600)).padStart(2,'0');
  const m = String(Math.floor((sec%3600)/60)).padStart(2,'0');
  const s = String(sec%60).padStart(2,'0');
  return `${h}:${m}:${s}`;
}

function addLog(msg){
  const box = document.getElementById('logBox');
  const now = new Date().toTimeString().split(' ')[0];
  const div = document.createElement('div');
  div.className = 'log-item';
  div.innerHTML = `<span class="log-time">[${now}]</span>${msg}`;
  box.prepend(div);
  eventCounter++;
  document.getElementById('logCount').textContent = eventCounter + ' EVENTS';
  if(box.children.length > 25) box.removeChild(box.lastChild);
}

function drawChart(){
  const pts = historyMQ.map((v, i) => {
    const x = (i / (historyMQ.length - 1)) * 360;
    const y = 92 - (Math.min(1023, Math.max(0, v)) / 1023) * 86;
    return `${x.toFixed(1)},${y.toFixed(1)}`;
  }).join(' ');
  const line = document.getElementById('mqLine');
  line.setAttribute('points', pts);
  const latest = historyMQ[historyMQ.length - 1];
  line.setAttribute('stroke', latest >= 500 ? '#ef4444' : (latest >= 400 ? '#f59e0b' : '#38bdf8'));
}

function setMode(m){
  fetch('/cmd?mode=' + m).then(() => pull(true));
}

function pull(once = false){
  const t0 = performance.now();
  fetch('/data').then(r => r.json()).then(d => {
    const now = performance.now();
    const rtt = Math.round(now - t0);
    document.getElementById('dot').className = 'dot';
    document.getElementById('connTxt').textContent = 'LIVE 400ms';
    document.getElementById('rttTxt').textContent = rtt + ' ms';
    document.getElementById('upTxt').textContent = fmtUptime(d.up || 0);

    const closed = d.servo === 90;
    const sState = document.getElementById('sState');
    sState.textContent = closed ? 'RETRACTED (90\u00B0)' : 'DEPLOYED (0\u00B0)';
    sState.className = 'state-big ' + (closed ? 'c-close' : 'c-open');
    document.getElementById('angBadge').innerHTML = d.servo + '&deg;';
    document.getElementById('sReason').textContent = d.reason;
    document.getElementById('sRule').textContent = 'MODE: ' + d.mode + ' | HYST: 450-500 ADC';

    document.getElementById('canopyGroup').style.transform = closed ? 'rotate(0deg)' : 'rotate(-68deg)';

    ['AUTO','OPEN','CLOSE'].forEach(k => {
      const btn = document.getElementById('b' + k);
      btn.className = (d.mode === k) ? (k === 'CLOSE' ? 'active warn-btn' : 'active') : '';
    });

    // Rain sensor
    document.getElementById('rainVal').textContent = d.rain ? 'PRECIPITATION' : 'DRY / CLEAR';
    document.getElementById('rainRaw').textContent = d.rain ? 'LOW (0)' : 'HIGH (1)';
    const rBadge = document.getElementById('rainBadge');
    rBadge.textContent = d.rain ? 'RAIN DETECTED' : 'NO RAIN';
    rBadge.className = 'badge ' + (d.rain ? 'b-rain' : 'b-ok');

    // MQ-135 & Real-time Engineering Calculations
    document.getElementById('mqVal').textContent = d.mq;
    document.getElementById('vOut').textContent = d.volt.toFixed(2) + ' V';
    document.getElementById('ppmVal').textContent = d.ppm.toFixed(1) + ' ppm';
    document.getElementById('pctVal').textContent = d.pct + '%';

    if(prevMQ !== null && prevTime !== null){
      const dt = (now - prevTime) / 1000;
      const rate = dt > 0 ? ((d.mq - prevMQ) / dt) : 0;
      const sign = rate > 0 ? '+' : '';
      document.getElementById('deltaVal').textContent = sign + rate.toFixed(1) + '/s';
    }
    prevMQ = d.mq;
    prevTime = now;

    const mBadge = document.getElementById('mqBadge');
    if(d.airBad){
      mBadge.textContent = 'HAZARD (>=500)';
      mBadge.className = 'badge b-crit';
    } else if(d.mq >= 400){
      mBadge.textContent = 'ELEVATED';
      mBadge.className = 'badge b-warn';
    } else {
      mBadge.textContent = 'NOMINAL';
      mBadge.className = 'badge b-ok';
    }

    historyMQ.push(d.mq);
    historyMQ.shift();
    drawChart();

    document.getElementById('lcd1').textContent = d.lcd1;
    document.getElementById('lcd2').textContent = d.lcd2;

    const stateKey = `${d.mode}|${d.servo}|${d.rain}|${d.airBad}`;
    if(stateKey !== lastStateKey){
      lastStateKey = stateKey;
      addLog(`${d.mode} -> Servo ${d.servo}&deg; (${d.reason})`);
    }
  }).catch(() => {
    document.getElementById('dot').className = 'dot err';
    document.getElementById('connTxt').textContent = 'RECONNECTING';
  }).finally(() => {
    if(!once) setTimeout(() => pull(false), 400);
  });
}

pull(false);
</script>
</body>
</html>)=====";

// ================= KONEKSI WIFI STABIL (ANTI 0.0.0.0) =================
void wifi_connect() {
  if (WiFi.status() == WL_NO_MODULE) {
    Serial.println("Modul WiFi tidak terdeteksi!");
    while (true);
  }

  lcd.setCursor(0, 0);
  lcd.print("Menyambung WiFi ");
  Serial.print("Menghubungkan ke WiFi");
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    Serial.print(".");
    delay(1000);
  }

  Serial.println("\nWiFi Tersambung!");
  Serial.print("Dashboard URL: http://");
  Serial.println(WiFi.localIP());

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("IP Web Server:");
  lcd.setCursor(0, 1);
  lcd.print(WiFi.localIP());
  delay(2500);
  lcd.clear();
}

void sendChunked(WiFiClient &client, const char* data) {
  size_t len = strlen(data);
  const size_t chunk = 512;
  for (size_t i = 0; i < len; i += chunk) {
    size_t n = (i + chunk < len) ? chunk : (len - i);
    client.write((const uint8_t*)(data + i), n);
    delay(1);
  }
}

void updateHardware() {
  rawHujan = digitalRead(pinHujan);
  hujan = (rawHujan == LOW);
  nilaiMQ = analogRead(pinMQ135);

  // Perhitungan matematis real-time dari pembacaan ADC
  teganganMQ = (nilaiMQ / 1023.0) * 5.0;
  persenPolusi = constrain(map(nilaiMQ, 0, 1023, 0, 100), 0, 100);
  if (nilaiMQ > 5) {
    float rs = (1023.0 - nilaiMQ) / (float)nilaiMQ;
    float ratio = rs / R0_CLEAN_AIR;
    nilaiPPM = 116.6020682 * pow(ratio, -2.769034857);
  } else {
    nilaiPPM = 0.0;
  }

  if (!udaraJelek && nilaiMQ >= batasUdaraJelek) {
    udaraJelek = true;
  } else if (udaraJelek && nilaiMQ < batasUdaraAman) {
    udaraJelek = false;
  }

  bool harusMasuk = false;
  if (modeKontrol == "OPEN") {
    harusMasuk = false;
  } else if (modeKontrol == "CLOSE") {
    harusMasuk = true;
  } else {
    harusMasuk = (hujan || udaraJelek);
  }

  if (harusMasuk != statusMasuk) {
    statusMasuk = harusMasuk;
    if (statusMasuk) {
      s1.write(90);
      matrix.loadFrame(ikonTutup);
    } else {
      s1.write(0);
      matrix.loadFrame(ikonCerah);
    }
  }

  barisLCD1 = "H:" + String(hujan ? "YA " : "TDK") + " MQ:" + String(nilaiMQ);
  if (modeKontrol == "OPEN") {
    barisLCD2 = "MANUAL: BUKA    ";
  } else if (modeKontrol == "CLOSE") {
    barisLCD2 = "MANUAL: TUTUP   ";
  } else if (hujan && udaraJelek) {
    barisLCD2 = "MASUK: HJN+UDR  ";
  } else if (hujan) {
    barisLCD2 = "MASUK: HUJAN    ";
  } else if (udaraJelek) {
    barisLCD2 = "MASUK: UDR JELEK";
  } else {
    barisLCD2 = "KELUAR: AMAN    ";
  }

  lcd.setCursor(0, 0);
  lcd.print(barisLCD1 + "    ");
  lcd.setCursor(0, 1);
  lcd.print(barisLCD2);
}

void setup() {
  Serial.begin(115200);
  pinMode(pinHujan, INPUT);
  pinMode(pinMQ135, INPUT);

  s1.attach(pinServo);
  s1.write(0);

  matrix.begin();
  matrix.loadFrame(ikonCerah);

  lcd.init();
  lcd.backlight();

  wifi_connect();
  server.begin();
}

void loop() {
  if (millis() - lastSensorMs >= 250) {
    lastSensorMs = millis();
    updateHardware();
  }

  WiFiClient client = server.available();
  if (client) {
    String req = client.readStringUntil('\r');
    while (client.available()) {
      client.read();
    }

    if (req.indexOf("GET /data") >= 0) {
      String alasan = "Cuaca cerah & kualitas udara nominal";
      if (modeKontrol == "OPEN") alasan = "Manual Override: Dipaksa Terbuka";
      else if (modeKontrol == "CLOSE") alasan = "Manual Override: Dipaksa Tertutup";
      else if (hujan && udaraJelek) alasan = "Auto Trigger: Hujan & Polusi Udara";
      else if (hujan) alasan = "Auto Trigger: Sensor Hujan Aktif";
      else if (udaraJelek) alasan = "Auto Trigger: MQ-135 Melewati Batas";

      String json = "{";
      json += "\"rain\":" + String(hujan ? 1 : 0) + ",";
      json += "\"mq\":" + String(nilaiMQ) + ",";
      json += "\"volt\":" + String(teganganMQ, 2) + ",";
      json += "\"ppm\":" + String(nilaiPPM, 1) + ",";
      json += "\"pct\":" + String(persenPolusi) + ",";
      json += "\"airBad\":" + String(udaraJelek ? 1 : 0) + ",";
      json += "\"servo\":" + String(statusMasuk ? 90 : 0) + ",";
      json += "\"mode\":\"" + modeKontrol + "\",";
      json += "\"reason\":\"" + alasan + "\",";
      json += "\"lcd1\":\"" + barisLCD1 + "\",";
      json += "\"lcd2\":\"" + barisLCD2 + "\",";
      json += "\"up\":" + String(millis() / 1000);
      json += "}";

      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: application/json");
      client.println("Connection: close");
      client.println();
      client.print(json);
    } else if (req.indexOf("GET /cmd?mode=AUTO") >= 0) {
      modeKontrol = "AUTO";
      updateHardware();
      client.println("HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nOK");
    } else if (req.indexOf("GET /cmd?mode=OPEN") >= 0) {
      modeKontrol = "OPEN";
      updateHardware();
      client.println("HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nOK");
    } else if (req.indexOf("GET /cmd?mode=CLOSE") >= 0) {
      modeKontrol = "CLOSE";
      updateHardware();
      client.println("HTTP/1.1 200 OK\r\nConnection: close\r\n\r\nOK");
    } else {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/html; charset=utf-8");
      client.println("Connection: close");
      client.println();
      sendChunked(client, INDEX_HTML);
    }

    delay(5);
    client.stop();
  }
}