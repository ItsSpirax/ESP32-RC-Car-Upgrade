// Remote control only: no sensors, no line following, no over-the-air update.
// The page shows why the ESP32 last reset, which is how the brownouts were found.
//
//   GET /         control page
//   GET /c        v=<CMD bits, 0 releases>, optional s=<session>&n=<sequence>
//   GET /status   JSON
//
// On-board LED: blinking = no Wi-Fi, solid = connected.

#include <Arduino.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "rc_override.h"
#include "wifi_basic_page.h"
#include "wifi_secrets.h"

constexpr char HOSTNAME[] = "rccar";
constexpr uint8_t PIN_LED = 2;
constexpr uint32_t LED_BLINK_MS = 150;

WebServer server(80);
uint8_t currentCommand = 0;
OverrideStats lastSecond = {};

const char *resetReasonName() {
  switch (esp_reset_reason()) {
    case ESP_RST_POWERON: return "POWER ON";
    case ESP_RST_EXT: return "RESET PIN";
    case ESP_RST_SW: return "SOFTWARE";
    case ESP_RST_PANIC: return "CRASH";
    case ESP_RST_INT_WDT:
    case ESP_RST_TASK_WDT:
    case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    default: return "OTHER";
  }
}

void handleCommand() {
  if (!server.hasArg("v")) {
    server.send(400, "text/plain", "missing v");
    return;
  }
  long value = server.arg("v").toInt();
  if (value < 0 || value > 15) {
    server.send(400, "text/plain", "v must be 0..15");
    return;
  }

  // Requests can arrive late or out of order. Dropping the old ones means a
  // delayed "go" cannot restart the car after a "stop".
  if (server.hasArg("s") && server.hasArg("n")) {
    static uint32_t lastSession = 0, lastSeq = 0;
    uint32_t session = strtoul(server.arg("s").c_str(), nullptr, 10);
    uint32_t seq = strtoul(server.arg("n").c_str(), nullptr, 10);
    if (session == lastSession && seq <= lastSeq) {
      server.send(200, "text/plain", "stale");
      return;
    }
    lastSession = session;
    lastSeq = seq;
  }

  currentCommand = (uint8_t)value;
  overrideSetCommand(currentCommand);
  server.send(200, "text/plain", "ok");
}

void handleStatus() {
  char json[280];
  snprintf(json, sizeof(json),
           "{\"command\":%u,\"framesDriven\":%lu,\"framesWrong\":%lu,"
           "\"lastSent\":\"%06lX\",\"lastRead\":\"%06lX\","
           "\"rssi\":%d,\"reset\":\"%s\",\"resetCode\":%d,\"uptime\":%lu}",
           currentCommand, (unsigned long)lastSecond.framesDriven,
           (unsigned long)lastSecond.framesWrong, (unsigned long)lastSecond.lastSent,
           (unsigned long)lastSecond.lastRead, (int)WiFi.RSSI(), resetReasonName(),
           (int)esp_reset_reason(), (unsigned long)(millis() / 1000));
  server.send(200, "application/json", json);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  overrideBegin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);  // modem sleep adds up to 100 ms of lag per request
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("Joining %s  LAST_RESET %s\n", WIFI_SSID, resetReasonName());

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/c", handleCommand);
  server.on("/status", handleStatus);
  server.begin();
}

void loop() {
  static uint32_t lastStatusMs = 0;
  static bool wasConnected = false;

  bool connected = WiFi.status() == WL_CONNECTED;
  digitalWrite(PIN_LED, connected ? HIGH : (millis() / LED_BLINK_MS) % 2);
  if (connected && !wasConnected) {
    MDNS.end();
    MDNS.begin(HOSTNAME);
    Serial.printf("WIFI_READY http://%s/  or  http://%s.local/\n",
                  WiFi.localIP().toString().c_str(), HOSTNAME);
  }
  wasConnected = connected;

  server.handleClient();

  if (!overrideIsActive()) currentCommand = 0;

  if (millis() - lastStatusMs >= 1000) {
    lastStatusMs = millis();
    lastSecond = overrideTakeStats();
    Serial.printf("cmd=%u driven=%lu wrong=%lu sent=%06lX read=%06lX wifi=%d\n", currentCommand,
                  (unsigned long)lastSecond.framesDriven, (unsigned long)lastSecond.framesWrong,
                  (unsigned long)lastSecond.lastSent, (unsigned long)lastSecond.lastRead,
                  connected);
  }
}
