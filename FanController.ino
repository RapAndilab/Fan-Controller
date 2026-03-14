#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

// --- Hotspot Credentials ---
const char* ssid     = "ESP32-Fan-Control";
const char* password = "12345678";

// --- Motor Pin ---
#define MOTOR_PIN   3
#define PWM_CHANNEL 0
#define PWM_FREQ    1000
#define PWM_RES     8

// --- DNS Server for Captive Portal ---
DNSServer dnsServer;
const byte DNS_PORT = 53;

WebServer server(80);

int motorSpeed = 0;
bool motorOn   = false;

// --- HTML UI ---
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0">
  <title>Fan Control</title>
  <style>
    * { box-sizing: border-box; margin: 0; padding: 0; }
    body {
      font-family: 'Segoe UI', sans-serif;
      background: #0f172a;
      color: #e2e8f0;
      display: flex;
      justify-content: center;
      align-items: center;
      min-height: 100vh;
    }
    .card {
      background: #1e293b;
      border-radius: 20px;
      padding: 40px 30px;
      width: 320px;
      text-align: center;
      box-shadow: 0 8px 32px rgba(0,0,0,0.4);
    }
    h1 { font-size: 1.5rem; margin-bottom: 6px; color: #38bdf8; }
    p.sub { font-size: 0.85rem; color: #94a3b8; margin-bottom: 30px; }

    .fan-icon {
      font-size: 5rem;
      display: block;
      margin: 0 auto 20px;
    }
    .fan-icon.spinning { animation: spin 0.8s linear infinite; }
    @keyframes spin { from { transform: rotate(0deg); } to { transform: rotate(360deg); } }

    .toggle-btn {
      width: 100%;
      padding: 14px;
      border: none;
      border-radius: 12px;
      font-size: 1rem;
      font-weight: bold;
      cursor: pointer;
      margin-bottom: 24px;
      transition: background 0.3s;
    }
    .btn-on  { background: #22c55e; color: #fff; }
    .btn-off { background: #ef4444; color: #fff; }

    label { display: block; text-align: left; font-size: 0.85rem; color: #94a3b8; margin-bottom: 8px; }
    input[type=range] {
      width: 100%;
      accent-color: #38bdf8;
      height: 6px;
      margin-bottom: 6px;
    }
    .speed-value { font-size: 1.2rem; font-weight: bold; color: #38bdf8; }

    .status {
      margin-top: 20px;
      padding: 10px;
      border-radius: 8px;
      font-size: 0.85rem;
      background: #0f172a;
    }
    .status.on  { color: #22c55e; }
    .status.off { color: #ef4444; }
  </style>
</head>
<body>
<div class="card">
  <h1>🌬️ Fan Control</h1>
  <p class="sub">ESP32-C3 Super Mini</p>

  <span class="fan-icon" id="fanIcon">🌀</span>

  <button class="toggle-btn btn-on" id="toggleBtn" onclick="toggleFan()">Turn ON</button>

  <label for="speedSlider">Fan Speed: <span class="speed-value" id="speedVal">0%</span></label>
  <input type="range" id="speedSlider" min="0" max="100" value="0" oninput="updateSpeed(this.value)">

  <div class="status off" id="statusMsg">● Fan is OFF</div>
</div>

<script>
  let fanOn = false;

  function toggleFan() {
    fanOn = !fanOn;
    const btn    = document.getElementById('toggleBtn');
    const icon   = document.getElementById('fanIcon');
    const status = document.getElementById('statusMsg');

    btn.textContent    = fanOn ? 'Turn OFF' : 'Turn ON';
    btn.className      = 'toggle-btn ' + (fanOn ? 'btn-off' : 'btn-on');
    icon.className     = 'fan-icon' + (fanOn ? ' spinning' : '');
    status.textContent = fanOn ? '● Fan is ON' : '● Fan is OFF';
    status.className   = 'status ' + (fanOn ? 'on' : 'off');

    fetch('/fan?state=' + (fanOn ? '1' : '0'));
  }

  function updateSpeed(val) {
    document.getElementById('speedVal').textContent = val + '%';
    fetch('/speed?value=' + val);
  }
</script>
</body>
</html>
)rawliteral";

// --- Captive Portal: redirect all requests to root ---
void handleCaptivePortal() {
  server.sendHeader("Location", "http://192.168.4.1", true);
  server.send(302, "text/plain", "");
}

// --- Route Handlers ---
void handleRoot() {
  server.send(200, "text/html", index_html);
}

void handleFan() {
  if (server.hasArg("state")) {
    motorOn = server.arg("state").toInt();
    if (!motorOn) {
      ledcWrite(MOTOR_PIN, 0);
      Serial.println("Fan is OFF");
    } else {
      int duty = map(motorSpeed, 0, 100, 0, 255);
      ledcWrite(MOTOR_PIN, duty);
      Serial.println("Fan is ON");
    }
  }
  server.send(200, "text/plain", "OK");
}

void handleSpeed() {
  if (server.hasArg("value")) {
    motorSpeed = server.arg("value").toInt();
    if (motorOn) {
      int duty = map(motorSpeed, 0, 100, 0, 255);
      ledcWrite(MOTOR_PIN, duty);
      Serial.print("Fan Speed: ");
      Serial.print(motorSpeed);
      Serial.println("%");
    }
  }
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  // PWM Setup (ESP32 core v3.x)
  ledcAttachChannel(MOTOR_PIN, PWM_FREQ, PWM_RES, PWM_CHANNEL);
  ledcWrite(MOTOR_PIN, 0);

  // Start Access Point
  WiFi.softAP(ssid, password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("Hotspot IP: ");
  Serial.println(IP);
  Serial.print("Hotspot SSID: ");
  Serial.println(ssid);
  Serial.println("Web server started! Connect to hotspot — page will open automatically.");

  // Start DNS Server (redirects all domains to ESP32)
  dnsServer.start(DNS_PORT, "*", IP);

  // Register Routes
  server.on("/",                    handleRoot);
  server.on("/fan",                 handleFan);
  server.on("/speed",               handleSpeed);

  // Captive portal catch-all routes (used by phones to detect portal)
  server.on("/generate_204",        handleCaptivePortal);  // Android
  server.on("/fwlink",              handleCaptivePortal);  // Windows
  server.on("/hotspot-detect.html", handleCaptivePortal);  // iOS/macOS
  server.on("/connecttest.txt",     handleCaptivePortal);  // Windows 10
  server.onNotFound(handleCaptivePortal);                  // everything else

  server.begin();
}

void loop() {
  dnsServer.processNextRequest();  // Handle DNS redirects
  server.handleClient();
}