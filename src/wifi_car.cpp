// Main firmware: joins the Wi-Fi network in include/wifi_secrets.h and serves a
// control page with manual driving, speed control and line following.
//
//   GET /         control page
//   GET /c        v=<CMD bits, 0 releases>, optional s=<session>&n=<sequence>
//   GET /set      auto=0|1, on=<frames>&period=<frames>, high=0|1, stop=0..3, lost=<ms>
//   GET /status   JSON
//
// On-board LED: blinking = no Wi-Fi, solid = connected.

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include "driver/pulse_cnt.h"
#include "soc/rtc_cntl_reg.h"
#include "rc_override.h"
#include "wifi_car_page.h"
#include "wifi_secrets.h"

constexpr char HOSTNAME[] = "rccar";
constexpr uint8_t PIN_LED = 2;
constexpr uint32_t LED_BLINK_MS = 150;

constexpr uint8_t PIN_IR_LEFT = 25;
constexpr uint8_t PIN_IR_CENTRE = 26;
constexpr uint8_t PIN_IR_RIGHT = 27;

constexpr uint8_t PIN_TCS_S0 = 18;
constexpr uint8_t PIN_TCS_S1 = 19;
constexpr uint8_t PIN_TCS_S2 = 21;
constexpr uint8_t PIN_TCS_S3 = 22;
constexpr uint8_t PIN_TCS_OUT = 23;

constexpr uint32_t COLOUR_WINDOW_MS = 20;        // counting time per filter
constexpr uint32_t COLOUR_MIN_COUNTS = 60;       // red+green+blue below this is too dark to judge
constexpr uint32_t COLOUR_SHARE_PERCENT = 42;    // share of red+green+blue a colour needs to win
constexpr uint32_t AUTO_LINK_TIMEOUT_MS = 1500;  // line following stops if the page goes quiet

enum { COLOUR_NONE, COLOUR_RED, COLOUR_GREEN, COLOUR_BLUE };

// Filter numbers are the S2,S3 pin levels: 00, 01, 10, 11.
enum { FILTER_RED, FILTER_BLUE, FILTER_CLEAR, FILTER_GREEN, FILTER_COUNT };

WebServer server(80);
uint8_t currentCommand = 0;
OverrideStats lastSecond = {};
uint32_t lastRequestMs = 0;

bool autoOn = false;
const char *autoReason = "";
bool lineIsHigh = true;  // the IR boards output HIGH over black tape (nothing reflects)
uint32_t lineLostMs = 600;
uint8_t stopColour = COLOUR_NONE;
uint8_t pulseOn = 1;
uint8_t pulsePeriod = 0;

pcnt_unit_handle_t colourCounter = nullptr;
uint16_t colourRaw[FILTER_COUNT] = {};
uint8_t colourFilter = 0;
uint32_t colourWindowStartMs = 0;
uint8_t colourNow = COLOUR_NONE;
uint8_t colourStreak = 0;

// ---- line sensors ----

// Bit 2 = left, bit 1 = centre, bit 0 = right. A set bit means that sensor is on the line.
uint8_t readLine() {
  uint8_t bits = (digitalRead(PIN_IR_LEFT) << 2) | (digitalRead(PIN_IR_CENTRE) << 1) |
                 digitalRead(PIN_IR_RIGHT);
  return lineIsHigh ? bits : (~bits & 7);
}

// ---- colour sensor ----
// The TCS3200 outputs a square wave whose frequency follows the light coming
// through the selected filter.

void selectFilter(uint8_t filter) {
  digitalWrite(PIN_TCS_S2, filter >> 1);
  digitalWrite(PIN_TCS_S3, filter & 1);
}

void colourBegin() {
  pinMode(PIN_TCS_S0, OUTPUT);
  pinMode(PIN_TCS_S1, OUTPUT);
  pinMode(PIN_TCS_S2, OUTPUT);
  pinMode(PIN_TCS_S3, OUTPUT);
  digitalWrite(PIN_TCS_S0, HIGH);  // S0 high, S1 low: 20 % frequency scaling
  digitalWrite(PIN_TCS_S1, LOW);

  // The hardware counter keeps counting while the override interrupt holds the CPU.
  pcnt_unit_config_t unitConfig = {};
  unitConfig.high_limit = 32767;
  unitConfig.low_limit = -1;
  pcnt_new_unit(&unitConfig, &colourCounter);

  pcnt_chan_config_t channelConfig = {};
  channelConfig.edge_gpio_num = PIN_TCS_OUT;
  channelConfig.level_gpio_num = -1;
  pcnt_channel_handle_t channel = nullptr;
  pcnt_new_channel(colourCounter, &channelConfig, &channel);
  pcnt_channel_set_edge_action(channel, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                               PCNT_CHANNEL_EDGE_ACTION_HOLD);

  pcnt_unit_enable(colourCounter);
  pcnt_unit_clear_count(colourCounter);
  pcnt_unit_start(colourCounter);
  selectFilter(0);
  colourWindowStartMs = millis();
}

uint8_t classifyColour() {
  uint32_t r = colourRaw[FILTER_RED];
  uint32_t g = colourRaw[FILTER_GREEN];
  uint32_t b = colourRaw[FILTER_BLUE];
  uint32_t sum = r + g + b;
  if (sum < COLOUR_MIN_COUNTS) return COLOUR_NONE;
  if (r * 100 > sum * COLOUR_SHARE_PERCENT && r > g && r > b) return COLOUR_RED;
  if (g * 100 > sum * COLOUR_SHARE_PERCENT && g > r && g > b) return COLOUR_GREEN;
  if (b * 100 > sum * COLOUR_SHARE_PERCENT && b > r && b > g) return COLOUR_BLUE;
  return COLOUR_NONE;
}

// Counts one filter per window, so a full reading takes four windows.
void colourUpdate() {
  if (millis() - colourWindowStartMs < COLOUR_WINDOW_MS) return;

  int count = 0;
  pcnt_unit_get_count(colourCounter, &count);
  colourRaw[colourFilter] = (uint16_t)count;
  colourFilter = (colourFilter + 1) % FILTER_COUNT;
  selectFilter(colourFilter);
  pcnt_unit_clear_count(colourCounter);
  colourWindowStartMs = millis();

  if (colourFilter == 0) {
    uint8_t seen = classifyColour();
    colourStreak = (seen == colourNow) ? min<uint8_t>(colourStreak + 1, 100) : 0;
    colourNow = seen;
  }
}

// ---- line following ----

void autoStop(const char *reason) {
  if (autoOn) Serial.printf("AUTO_STOP %s\n", reason);
  autoOn = false;
  autoReason = reason;
  overrideSetCommand(0);
}

void autoUpdate() {
  static uint32_t lastStepMs = 0, lastOnLineMs = 0;
  static uint8_t lastSteer = 0;

  if (!autoOn) return;
  if (millis() - lastStepMs < 10) return;
  lastStepMs = millis();

  if (millis() - lastRequestMs > AUTO_LINK_TIMEOUT_MS) return autoStop("link lost");
  if (stopColour != COLOUR_NONE && colourNow == stopColour && colourStreak >= 1) {
    return autoStop("colour");
  }

  uint8_t line = readLine();
  bool left = line & 4, right = line & 1;
  uint8_t steer = lastSteer;  // with no sensor on the line, keep turning the way it went
  if (line != 0) {
    lastOnLineMs = millis();
    if (left && !right) steer = CMD_LEFT;
    else if (right && !left) steer = CMD_RIGHT;
    else steer = 0;
    lastSteer = steer;
  } else if (millis() - lastOnLineMs > lineLostMs) {
    return autoStop("line lost");
  }

  currentCommand = CMD_FORWARD | steer;
  overrideSetCommand(currentCommand);
}

// ---- web ----

// v: bits 0..3 are CMD_*, bits 4..6 the three spare frame bits.
void handleCommand() {
  lastRequestMs = millis();
  if (!server.hasArg("v")) {
    server.send(400, "text/plain", "missing v");
    return;
  }
  long value = server.arg("v").toInt();
  if (value < 0 || value > 127) {
    server.send(400, "text/plain", "v must be 0..127");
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

  if (autoOn) {
    if (value == 0) {  // the page's idle repeats must not cancel line following
      server.send(200, "text/plain", "auto");
      return;
    }
    autoStop("manual");
  }

  currentCommand = (uint8_t)(value & 15);
  overrideSetCommand(currentCommand, (uint8_t)(value >> 4));
  server.send(200, "text/plain", "ok");
}

void handleSet() {
  lastRequestMs = millis();
  if (server.hasArg("on") || server.hasArg("period")) {
    if (server.hasArg("on")) pulseOn = constrain(server.arg("on").toInt(), 1, 50);
    if (server.hasArg("period")) pulsePeriod = constrain(server.arg("period").toInt(), 0, 50);
    overrideSetPulse(pulseOn, pulsePeriod);
  }
  if (server.hasArg("high")) lineIsHigh = server.arg("high").toInt() != 0;
  if (server.hasArg("stop")) stopColour = constrain(server.arg("stop").toInt(), 0, 3);
  if (server.hasArg("lost")) lineLostMs = constrain(server.arg("lost").toInt(), 0, 5000);
  if (server.hasArg("auto")) {
    if (server.arg("auto").toInt() != 0) {
      autoReason = "";
      autoOn = true;
    } else {
      autoStop("stopped");
    }
  }
  server.send(200, "text/plain", "ok");
}

void handleStatus() {
  static const char *const COLOUR_NAMES[] = {"NONE", "RED", "GREEN", "BLUE"};
  lastRequestMs = millis();

  char json[420];
  snprintf(json, sizeof(json),
           "{\"command\":%u,\"framesDriven\":%lu,\"framesWrong\":%lu,"
           "\"lastSent\":\"%06lX\",\"lastRead\":\"%06lX\","
           "\"rssi\":%d,\"line\":%u,\"lineHigh\":%d,\"auto\":%d,\"reason\":\"%s\","
           "\"on\":%u,\"period\":%u,\"colour\":\"%s\",\"stop\":%u,"
           "\"rgbc\":[%u,%u,%u,%u],\"reset\":%d,\"coasted\":%lu}",
           currentCommand, (unsigned long)lastSecond.framesDriven,
           (unsigned long)lastSecond.framesWrong, (unsigned long)lastSecond.lastSent,
           (unsigned long)lastSecond.lastRead, (int)WiFi.RSSI(), readLine(), lineIsHigh, autoOn,
           autoReason, pulseOn, pulsePeriod, COLOUR_NAMES[colourNow], stopColour,
           colourRaw[FILTER_RED], colourRaw[FILTER_GREEN], colourRaw[FILTER_BLUE],
           colourRaw[FILTER_CLEAR], (int)esp_reset_reason(),
           (unsigned long)lastSecond.framesCoasted);
  server.send(200, "application/json", json);
}

void setup() {
  // The ESP32 runs from the car's battery, which dips when the motor starts.
  // With the brownout detector off it rides through the dips instead of resetting.
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);

  Serial.begin(115200);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_IR_LEFT, INPUT);
  pinMode(PIN_IR_CENTRE, INPUT);
  pinMode(PIN_IR_RIGHT, INPUT);
  overrideBegin();
  colourBegin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  WiFi.setSleep(false);  // modem sleep adds up to 100 ms of lag per request
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setTxPower(WIFI_POWER_11dBm);  // smaller current bursts on the shared battery
  Serial.printf("Joining %s (reset reason %d)\n", WIFI_SSID, (int)esp_reset_reason());

  server.on("/", []() { server.send_P(200, "text/html", PAGE); });
  server.on("/c", handleCommand);
  server.on("/set", handleSet);
  server.on("/status", handleStatus);
  server.begin();

  ArduinoOTA.setHostname(HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  // Flash writes stall everything else, so let go of the car before they start.
  ArduinoOTA.onStart([]() {
    autoStop("update");
    overrideEnd();
  });
  ArduinoOTA.onError([](ota_error_t) { ESP.restart(); });
}

void loop() {
  static uint32_t lastStatusMs = 0;
  static bool wasConnected = false;

  bool connected = WiFi.status() == WL_CONNECTED;
  digitalWrite(PIN_LED, connected ? HIGH : (millis() / LED_BLINK_MS) % 2);
  if (connected && !wasConnected) {
    ArduinoOTA.begin();  // also starts mDNS
    Serial.printf("WIFI_READY http://%s/  or  http://%s.local/\n",
                  WiFi.localIP().toString().c_str(), HOSTNAME);
  }
  wasConnected = connected;

  ArduinoOTA.handle();
  server.handleClient();
  colourUpdate();
  autoUpdate();

  if (!overrideIsActive()) currentCommand = 0;

  if (millis() - lastStatusMs >= 1000) {
    lastStatusMs = millis();
    lastSecond = overrideTakeStats();
    Serial.printf("cmd=%u driven=%lu wrong=%lu line=%u rgbc=%u,%u,%u,%u auto=%d wifi=%d\n",
                  currentCommand, (unsigned long)lastSecond.framesDriven,
                  (unsigned long)lastSecond.framesWrong, readLine(), colourRaw[FILTER_RED],
                  colourRaw[FILTER_GREEN], colourRaw[FILTER_BLUE], colourRaw[FILTER_CLEAR], autoOn,
                  connected);
  }
}
