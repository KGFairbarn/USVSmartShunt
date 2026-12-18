/*
 * =============================================================================
 *  SmartShunt Telemetry Bridge - Dual SmartShunt VE.Direct to Ethernet/UDP Bridge
 * =============================================================================
 *  Hardware : Waveshare ESP32-S3-ETH (ESP32-S3 + onboard W5500)
 *  Inputs   : Up to 2x Victron SmartShunt via VE.Direct (19200 8N1, 3.3V TTL),
 *             galvanically isolated with ADuM1201 magnetic isolators.
 *  Outputs  : JSON telemetry over Ethernet UDP (default port 5000, every 2 s),
 *             offline web dashboard over Ethernet and Wi-Fi AP.
 *  Core     : ESP32 Arduino Core 3.x (see platformio.ini)
 *
 *  See README.md for wiring, BOM and network documentation.
 * =============================================================================
 */

#include <Arduino.h>
#include <WiFi.h>
#include <ETH.h>
#include <WebServer.h>
#include <Preferences.h>
#include <WiFiUdp.h>
#include <DNSServer.h>

// --- Pin Definitions ---
// VE.Direct Hardware UART Pins (Isolated)
#define SHUNT_A_RX 17
#define SHUNT_A_TX 15
#define SHUNT_B_RX 16
#define SHUNT_B_TX 18

// Waveshare W5500 SPI Pins (Internal Use Only - Do Not Connect Externally)
#define W5500_MOSI 11
#define W5500_MISO 12
#define W5500_SCLK 13
#define W5500_CS   14
#define W5500_INT  10
#define W5500_RST  9

// --- Global Objects ---
HardwareSerial ShuntA(1);
HardwareSerial ShuntB(2);
WebServer server(80);
Preferences prefs;
WiFiUDP udp;
DNSServer dnsServer;

const byte DNS_PORT = 53;

// --- State Variables ---
struct ShuntData {
  String voltage = "0";
  String current = "0";
  String power = "0";
  String soc = "0";

  // Parsing states
  String label = "";
  String value = "";
  bool isLabel = true;
};

ShuntData dataA;
ShuntData dataB;

// IP Configuration
IPAddress localIP;
IPAddress gateway;
IPAddress subnet;
bool useStaticIP = true; // Always true to enforce static networking

// UDP Target Configuration
IPAddress udpTargetIP;
uint16_t udpTargetPort = 5000;

// --- HTML & JS for the Web GUI (100% Offline) ---
const char* HTML_PAGE = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <title>SmartShunt Telemetry Bridge</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <style>
    body { background-color: #121212; color: #e0e0e0; font-family: Arial, sans-serif; margin: 0; padding: 20px; }
    .container { max-width: 800px; margin: auto; }
    .card { background: #1e1e1e; padding: 20px; border-radius: 8px; margin-bottom: 20px; box-shadow: 0 4px 8px rgba(0,0,0,0.5); }
    h2 { border-bottom: 1px solid #333; padding-bottom: 10px; margin-top: 0; }
    .data-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 15px; margin-bottom: 15px; }
    .metric { background: #2c2c2c; padding: 15px; border-radius: 5px; text-align: center; }
    .metric span { display: block; font-size: 24px; font-weight: bold; color: #4db8ff; }
    input[type="text"] { width: 100%; padding: 8px; margin: 8px 0 15px 0; box-sizing: border-box; background: #333; color: #fff; border: 1px solid #555; }
    button { background: #007bff; color: white; padding: 10px 15px; border: none; border-radius: 4px; cursor: pointer; font-size: 16px; width: 100%; margin-bottom: 10px;}
    button:hover { background: #0056b3; }
    .btn-sync { background: #ff4757; }
    .btn-sync:hover { background: #ff6b81; }
    canvas { background: #2c2c2c; width: 100%; height: 250px; border-radius: 5px; margin-top: 15px; }
    .shunt-title { color: #aaa; font-size: 14px; margin-bottom: 5px; text-transform: uppercase; letter-spacing: 1px; }
    .terminal { width: 100%; height: 150px; background: #000; color: #0f0; font-family: monospace; border: none; padding: 10px; box-sizing: border-box; resize: vertical; border-radius: 5px; margin-top: 10px;}
    hr { border: 0; border-top: 1px solid #444; margin: 20px 0; }
    .section-title { color: #4db8ff; font-size: 16px; margin-bottom: 10px; text-transform: uppercase; letter-spacing: 1px;}
  </style>
</head>
<body>
  <div class="container">

    <div class="card">
      <h2>Live Telemetry: Shunt A</h2>
      <div class="data-grid">
        <div class="metric"><div class="shunt-title">Voltage</div><span id="voltsA">-- V</span></div>
        <div class="metric"><div class="shunt-title">Current</div><span id="ampsA">-- A</span></div>
        <div class="metric"><div class="shunt-title">Power</div><span id="wattsA">-- W</span></div>
        <div class="metric"><div class="shunt-title">SOC</div><span id="socA">-- %</span></div>
      </div>
      <button class="btn-sync" onclick="syncShunt('A')">Zero Shunt A (Set 100% Battery)</button>
    </div>

    <div class="card">
      <h2>Live Telemetry: Shunt B</h2>
      <div class="data-grid">
        <div class="metric"><div class="shunt-title">Voltage</div><span id="voltsB">-- V</span></div>
        <div class="metric"><div class="shunt-title">Current</div><span id="ampsB">-- A</span></div>
        <div class="metric"><div class="shunt-title">Power</div><span id="wattsB">-- W</span></div>
        <div class="metric"><div class="shunt-title">SOC</div><span id="socB">-- %</span></div>
      </div>
      <button class="btn-sync" onclick="syncShunt('B')">Zero Shunt B (Set 100% Battery)</button>
    </div>

    <div class="card">
      <h2>SOC History Plot</h2>
      <canvas id="socChart"></canvas>
    </div>

    <div class="card">
      <h2>Voltage History Plot</h2>
      <canvas id="voltChart"></canvas>
    </div>

    <div class="card">
      <h2>Raw JSON Telemetry Stream</h2>
      <textarea id="rawDataWindow" class="terminal" readonly></textarea>
    </div>

    <div class="card">
      <h2>Network & UDP Configuration</h2>
      <form action="/set_net" method="POST">
        <div class="section-title">ESP32 Ethernet Identity</div>
        <label>Static IP (Leave blank to restore default 172.30.0.65):</label>
        <input type="text" name="ip" placeholder="e.g., 172.30.0.100">
        <label>Gateway:</label>
        <input type="text" name="gw" placeholder="e.g., 172.30.0.1">
        <label>Subnet Mask:</label>
        <input type="text" name="sn" placeholder="e.g., 255.255.255.0">

        <hr>

        <div class="section-title">UDP Telemetry Target</div>
        <label>Target IP Address (Leave blank to broadcast to subnet):</label>
        <input type="text" name="u_ip" placeholder="e.g., 172.30.0.10">
        <label>Target Port (Leave blank to default to 5000):</label>
        <input type="text" name="u_pt" placeholder="e.g., 5000">

        <button type="submit">Save Settings & Reboot</button>
      </form>
    </div>
  </div>

  <script>
    let socHistoryA = [];
    let socHistoryB = [];
    let voltHistoryA = [];
    let voltHistoryB = [];
    const maxPoints = 50;

    function drawSocChart() {
      const canvas = document.getElementById('socChart');
      const ctx = canvas.getContext('2d');
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      if(socHistoryA.length === 0) return;
      const stepX = canvas.width / (maxPoints - 1);

      // Plot A (Blue)
      ctx.beginPath();
      ctx.strokeStyle = '#4db8ff';
      ctx.lineWidth = 2;
      for(let i = 0; i < socHistoryA.length; i++) {
        let x = i * stepX;
        let y = canvas.height - ((socHistoryA[i] / 100.0) * canvas.height);
        if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();

      // Plot B (Green)
      ctx.beginPath();
      ctx.strokeStyle = '#2ecc71';
      ctx.lineWidth = 2;
      for(let i = 0; i < socHistoryB.length; i++) {
        let x = i * stepX;
        let y = canvas.height - ((socHistoryB[i] / 100.0) * canvas.height);
        if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }

    function drawVoltChart() {
      const canvas = document.getElementById('voltChart');
      const ctx = canvas.getContext('2d');
      ctx.clearRect(0, 0, canvas.width, canvas.height);
      if(voltHistoryA.length === 0) return;
      const stepX = canvas.width / (maxPoints - 1);

      // Auto-scale logic for dynamic voltage ranges (12V, 24V, 48V compatible)
      let allVolts = voltHistoryA.concat(voltHistoryB);
      let minV = Math.min(...allVolts) - 0.2;
      let maxV = Math.max(...allVolts) + 0.2;
      if (maxV === minV) { minV -= 1; maxV += 1; } // Prevent divide-by-zero if voltage is flat
      let rangeV = maxV - minV;

      // Plot A (Blue)
      ctx.beginPath();
      ctx.strokeStyle = '#4db8ff';
      ctx.lineWidth = 2;
      for(let i = 0; i < voltHistoryA.length; i++) {
        let x = i * stepX;
        let y = canvas.height - (((voltHistoryA[i] - minV) / rangeV) * canvas.height);
        if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();

      // Plot B (Green)
      ctx.beginPath();
      ctx.strokeStyle = '#2ecc71';
      ctx.lineWidth = 2;
      for(let i = 0; i < voltHistoryB.length; i++) {
        let x = i * stepX;
        let y = canvas.height - (((voltHistoryB[i] - minV) / rangeV) * canvas.height);
        if(i === 0) ctx.moveTo(x, y); else ctx.lineTo(x, y);
      }
      ctx.stroke();
    }

    setInterval(function() {
      fetch('/data')
        .then(response => response.json())
        .then(data => {
          let vA = data.VA / 1000.0;
          let vB = data.VB / 1000.0;
          let socA = data.SOCA / 10.0;
          let socB = data.SOCB / 10.0;

          document.getElementById('voltsA').innerText = vA.toFixed(2) + ' V';
          document.getElementById('ampsA').innerText = (data.IA / 1000.0).toFixed(2) + ' A';
          document.getElementById('wattsA').innerText = data.PA + ' W';
          document.getElementById('socA').innerText = socA.toFixed(1) + ' %';

          document.getElementById('voltsB').innerText = vB.toFixed(2) + ' V';
          document.getElementById('ampsB').innerText = (data.IB / 1000.0).toFixed(2) + ' A';
          document.getElementById('wattsB').innerText = data.PB + ' W';
          document.getElementById('socB').innerText = socB.toFixed(1) + ' %';

          // Update SOC Arrays
          socHistoryA.push(socA);
          if(socHistoryA.length > maxPoints) socHistoryA.shift();
          socHistoryB.push(socB);
          if(socHistoryB.length > maxPoints) socHistoryB.shift();

          // Update Voltage Arrays
          voltHistoryA.push(vA);
          if(voltHistoryA.length > maxPoints) voltHistoryA.shift();
          voltHistoryB.push(vB);
          if(voltHistoryB.length > maxPoints) voltHistoryB.shift();

          drawSocChart();
          drawVoltChart();

          // Update Raw Terminal Window
          const rawWin = document.getElementById('rawDataWindow');
          let timeString = new Date().toLocaleTimeString();
          rawWin.value += "[" + timeString + "] > " + JSON.stringify(data) + "\n";
          rawWin.scrollTop = rawWin.scrollHeight; // Auto-scroll to bottom
        });
    }, 1000);

    function syncShunt(shuntId) {
      if(confirm("Force SmartShunt " + shuntId + " to 100% State of Charge?")) {
        fetch('/sync' + shuntId, { method: 'POST' });
      }
    }

    // Fix canvas rendering resolution
    const sCanvas = document.getElementById('socChart');
    sCanvas.width = sCanvas.clientWidth;
    sCanvas.height = sCanvas.clientHeight;

    const vCanvas = document.getElementById('voltChart');
    vCanvas.width = vCanvas.clientWidth;
    vCanvas.height = vCanvas.clientHeight;
  </script>
</body>
</html>
)rawliteral";

// --- Function Declarations ---
void parseVEDirect(ShuntData &shunt, char c);
void broadcastUDP();
void loadIPConfig();

void setup() {
  Serial.begin(115200);

  // 1. Initialize VE.Direct Serial Ports
  ShuntA.begin(19200, SERIAL_8N1, SHUNT_A_RX, SHUNT_A_TX);
  ShuntB.begin(19200, SERIAL_8N1, SHUNT_B_RX, SHUNT_B_TX);

  // 2. Start AP Mode & Captive Portal
  WiFi.mode(WIFI_AP_STA);
  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP("SmartShuntBridge");

  dnsServer.start(DNS_PORT, "*", apIP);

  Serial.println("AP Started: SmartShuntBridge (192.168.4.1) - Running Continuously");

  // 3. Initialize W5500 Ethernet
  // Manually hard-reset the W5500 PHY to ensure it is awake
  pinMode(W5500_RST, OUTPUT);
  digitalWrite(W5500_RST, LOW);
  delay(100);
  digitalWrite(W5500_RST, HIGH);
  delay(100);

  // Fetch saved IP and UDP settings or establish defaults
  loadIPConfig();

  // ESP32 Core 3.x ETH.begin syntax for W5500
  ETH.begin(ETH_PHY_W5500, 1, W5500_CS, W5500_INT, W5500_RST, SPI2_HOST, W5500_SCLK, W5500_MISO, W5500_MOSI);

  // MUST configure static IP AFTER ETH.begin() creates the interface
  if (useStaticIP) {
    ETH.config(localIP, gateway, subnet, IPAddress(8, 8, 8, 8));
  }

  // 4. Web Server Routes
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", HTML_PAGE);
  });

  server.on("/data", HTTP_GET, []() {
    String json = "{";
    json += "\"VA\":\"" + dataA.voltage + "\",\"IA\":\"" + dataA.current + "\",\"PA\":\"" + dataA.power + "\",\"SOCA\":\"" + dataA.soc + "\",";
    json += "\"VB\":\"" + dataB.voltage + "\",\"IB\":\"" + dataB.current + "\",\"PB\":\"" + dataB.power + "\",\"SOCB\":\"" + dataB.soc + "\"";
    json += "}";
    server.send(200, "application/json", json);
  });

  server.on("/set_net", HTTP_POST, []() {
    prefs.begin("network", false);

    // Save ESP32 IP Config
    if (server.hasArg("ip") && server.arg("ip") != "") {
      prefs.putString("ip", server.arg("ip"));
      prefs.putString("gw", server.arg("gw"));
      prefs.putString("sn", server.arg("sn"));
    } else {
      prefs.remove("ip");
      prefs.remove("gw");
      prefs.remove("sn");
    }

    // Save UDP Target IP
    if (server.hasArg("u_ip") && server.arg("u_ip") != "") {
      prefs.putString("u_ip", server.arg("u_ip"));
    } else {
      prefs.remove("u_ip");
    }

    // Save UDP Target Port
    if (server.hasArg("u_pt") && server.arg("u_pt") != "") {
      prefs.putString("u_pt", server.arg("u_pt"));
    } else {
      prefs.remove("u_pt");
    }

    prefs.end();
    server.send(200, "text/plain", "Network & UDP configuration saved. Rebooting...");
    delay(1000);
    ESP.restart();
  });

  server.on("/syncA", HTTP_POST, []() {
    ShuntA.print(":80449\n");
    server.send(200, "text/plain", "Sync A Command Sent");
  });

  server.on("/syncB", HTTP_POST, []() {
    ShuntB.print(":80449\n");
    server.send(200, "text/plain", "Sync B Command Sent");
  });

  // Handle Captive Portal redirects (Android/iOS login popups)
  server.onNotFound([]() {
    server.sendHeader("Location", String("http://192.168.4.1/"), true);
    server.send(302, "text/plain", "");
  });

  server.begin();
}

void loop() {
  // --- ETHERNET LINK DEBUGGER ---
  static bool linkWasUp = false;
  if (ETH.linkUp() && !linkWasUp) {
    delay(100); // Give the interface a moment to apply the static IP before reading
    Serial.print("ETH Link UP! Active IP Address: ");
    Serial.println(ETH.localIP());
    Serial.print("Broadcasting UDP to: ");
    Serial.print(udpTargetIP);
    Serial.print(" on Port: ");
    Serial.println(udpTargetPort);
    linkWasUp = true;
  } else if (!ETH.linkUp() && linkWasUp) {
    Serial.println("ETH Link DOWN");
    linkWasUp = false;
  }
  // ------------------------------

  server.handleClient();

  // Continuously process DNS requests to keep the Captive Portal alive
  dnsServer.processNextRequest();

  // Non-blocking VE.Direct Parser for Shunt A
  while (ShuntA.available()) {
    char c = ShuntA.read();
    Serial.print(c); // <--- RAW DEBUG OUTPUT TO SERIAL MONITOR
    parseVEDirect(dataA, c);
  }

  // Non-blocking VE.Direct Parser for Shunt B
  while (ShuntB.available()) {
    char c = ShuntB.read();
    Serial.print(c); // <--- RAW DEBUG OUTPUT TO SERIAL MONITOR
    parseVEDirect(dataB, c);
  }

  // Broadcast data over Ethernet UDP every 2 seconds
  static unsigned long lastUdpTx = 0;
  if (millis() - lastUdpTx > 2000 && ETH.linkUp()) {
    broadcastUDP();
    lastUdpTx = millis();
  }
}

// --- Helper Functions ---

void parseVEDirect(ShuntData &shunt, char c) {
  if (c == '\r') {
    if (shunt.label == "V") shunt.voltage = shunt.value;
    else if (shunt.label == "I") shunt.current = shunt.value;
    else if (shunt.label == "P") shunt.power = shunt.value;
    else if (shunt.label == "SOC") shunt.soc = shunt.value;

    shunt.label = "";
    shunt.value = "";
    shunt.isLabel = true;
  } else if (c == '\n') {
    // Ignore newline
  } else if (c == '\t') {
    shunt.isLabel = false; // Tab separates label from value
  } else {
    if (shunt.isLabel) shunt.label += c;
    else shunt.value += c;
  }
}

void broadcastUDP() {
  String json = "{";
  json += "\"VA\":\"" + dataA.voltage + "\",\"IA\":\"" + dataA.current + "\",\"SOCA\":\"" + dataA.soc + "\",";
  json += "\"VB\":\"" + dataB.voltage + "\",\"IB\":\"" + dataB.current + "\",\"SOCB\":\"" + dataB.soc + "\"";
  json += "}";

  udp.beginPacket(udpTargetIP, udpTargetPort);
  udp.print(json);
  udp.endPacket();
}

void loadIPConfig() {
  prefs.begin("network", true);
  String savedIP = prefs.getString("ip", "");
  String savedGW = prefs.getString("gw", "");
  String savedSN = prefs.getString("sn", "");
  String savedUdpIP = prefs.getString("u_ip", "");
  String savedUdpPort = prefs.getString("u_pt", "");
  prefs.end();

  // 1. Load ESP32 Networking
  if (savedIP.length() > 0) {
    localIP.fromString(savedIP);
    gateway.fromString(savedGW);
    subnet.fromString(savedSN);
  } else {
    // Hardcoded defaults when no preference is saved
    localIP.fromString("172.30.0.65");
    gateway.fromString("172.30.0.1");
    subnet.fromString("255.255.255.0");
  }

  useStaticIP = true;

  // 2. Load UDP Target IP
  if (savedUdpIP.length() > 0) {
    udpTargetIP.fromString(savedUdpIP);
  } else {
    // Default to the local subnet broadcast address (e.g. 172.30.0.255)
    udpTargetIP = ~subnet | localIP;
  }

  // 3. Load UDP Target Port
  if (savedUdpPort.length() > 0) {
    udpTargetPort = savedUdpPort.toInt();
  } else {
    udpTargetPort = 5000;
  }
}
