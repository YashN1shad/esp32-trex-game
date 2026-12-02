#include <WiFi.h>
#include <WebServer.h>

// WiFi details
const char* ssid = "ESP32_IOT";
const char* password = "12345678";

// Sensor pins
#define TRIG_PIN 5
#define ECHO_PIN 18

// Buzzer pin
#define BUZZER_PIN 19

// Alert distance
#define ALERT_DISTANCE 10.0

WebServer server(80);

float distance = -1;
bool buzzerState = false;
unsigned long lastSerialPrint = 0;

// Website
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<title>ESP32 Smart Distance Alert</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body {
  background: #101827;
  color: white;
  font-family: Arial, sans-serif;
  text-align: center;
  padding: 20px;
}
.container {
  max-width: 400px;
  margin: 50px auto;
  background: #1e293b;
  padding: 30px 15px;
  border-radius: 20px;
}
h1 { color: #38bdf8; }
.value {
  font-size: 65px;
  font-weight: bold;
  margin: 25px 0;
  color: #22c55e;
}
.status {
  font-size: 20px;
  padding: 15px;
  border-radius: 10px;
  background: #166534;
}
.alert {
  background: #991b1b;
  color: white;
  animation: blink 0.5s infinite alternate;
}
@keyframes blink {
  from { opacity: 1; }
  to { opacity: 0.5; }
}
.unit { font-size: 20px; }
</style>
</head>
<body>
<div class="container">
  <h1>ESP32 IoT Dashboard</h1>
  <h3>Smart Distance Monitoring</h3>
  <div class="value" id="distance">-- <span class="unit">cm</span></div>
  <div class="status" id="status">Connecting...</div>
  <p>Alert Threshold: 10 cm</p>
</div>
<script>
function updateDistance() {
  fetch('/distance')
  .then(response => response.json())
  .then(data => {
    const distanceElement = document.getElementById("distance");
    const statusElement = document.getElementById("status");
    if (data.distance < 0) {
      distanceElement.innerHTML = "-- <span class='unit'>cm</span>";
      statusElement.innerText = "No echo received";
      statusElement.className = "status";
    } else {
      distanceElement.innerHTML = data.distance.toFixed(1) + " <span class='unit'>cm</span>";
      if (data.distance < 10) {
        statusElement.innerText = "⚠ OBJECT TOO CLOSE! BUZZER ON";
        statusElement.className = "status alert";
      } else {
        statusElement.innerText = "SAFE DISTANCE";
        statusElement.className = "status";
      }
    }
  })
  .catch(() => {
    document.getElementById("status").innerText = "Connection Lost";
  });
}
setInterval(updateDistance, 100);
updateDistance();
</script>
</body>
</html>
)rawliteral";

// Read ultrasonic sensor (15ms timeout ~250cm max range to reduce lag)
float getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 15000);
  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

void updateBuzzer(float dist) {
  if (dist >= 0 && dist < ALERT_DISTANCE) {
    digitalWrite(BUZZER_PIN, HIGH);
    buzzerState = true;
  } else {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerState = false;
  }
}

// Homepage
void handleRoot() {
  server.send_P(200, "text/html", webpage);
}

// Distance API (with CORS enabled for local HTML T-Rex game)
void handleDistance() {
  distance = getDistance();
  updateBuzzer(distance);

  String json = "{\"distance\":";
  json += String(distance, 1);
  json += ",\"buzzer\":";
  json += buzzerState ? "true" : "false";
  json += "}";

  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // Start ESP32 WiFi SoftAP
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("ESP32 Started!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Web server routes
  server.on("/", handleRoot);
  server.on("/distance", handleDistance);
  server.begin();

  Serial.println("Web Server Started!");
}

void loop() {
  server.handleClient();

  // Stream clean distance values over USB Serial every 50ms for Python controller
  if (millis() - lastSerialPrint >= 50) {
    lastSerialPrint = millis();
    float d = getDistance();
    updateBuzzer(d);
    Serial.println(d, 1);
  }
}
