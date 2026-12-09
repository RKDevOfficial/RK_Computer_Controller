#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <esp_system.h>
#include "dashboard.h"

WebServer server(80);
const char* ssid = "RK_PC_Control";
const char* wifiPassword = "ESP32Test123"; // Change for your own lab.
char pin[9];
const char* headers[] = {"X-RK-PIN"};
const char* allowed[] = {"volume_up", "volume_down", "mute", "play_pause", "next_track", "previous_track", "next_slide", "previous_slide"};
String pending, lastResult = "Ready", active;
uint32_t queuedAt = 0, activeAt = 0, lastPoll = 0, sequence = 0, activeId = 0;
bool agentSeen = false;

void json(int code, const String& body) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", body);
}
bool authorized() {
  if (server.header("X-RK-PIN") == pin) return true;
  json(401, "{\"error\":\"Incorrect pairing PIN\"}");
  return false;
}
bool online() { return agentSeen && millis() - lastPoll < 5000; }
void expireCommands() {
  if (pending.length() && millis() - queuedAt >= 5000) { pending = ""; lastResult = "Command expired"; }
  if (active.length() && millis() - activeAt >= 5000) { active = ""; lastResult = "No confirmation from PC"; }
}
void status() {
  if (!authorized()) return;
  expireCommands();
  String out = "{\"online\":";
  out += online() ? "true" : "false";
  out += ",\"busy\":";
  out += (pending.length() || active.length()) ? "true" : "false";
  out += ",\"devices\":" + String(WiFi.softAPgetStationNum());
  out += ",\"result\":\"" + lastResult + "\"}";
  json(200, out);
}
void submitCommand() {
  if (!authorized()) return;
  expireCommands();
  String action = server.arg("action");
  bool valid = false;
  for (const char* item : allowed) if (action == item) valid = true;
  if (!valid) { json(400, "{\"error\":\"Unsupported command\"}"); return; }
  if (!online()) { json(503, "{\"error\":\"PC controller is offline\"}"); return; }
  if (pending.length() || active.length()) { json(409, "{\"error\":\"Previous command still processing\"}"); return; }
  pending = action; queuedAt = millis(); lastResult = "Command queued";
  json(202, "{\"ok\":true}");
}
void poll() {
  if (!authorized()) return;
  expireCommands(); agentSeen = true; lastPoll = millis();
  if (!pending.length()) { json(200, "{\"action\":null}"); return; }
  active = pending; pending = ""; activeAt = millis(); activeId = ++sequence;
  lastResult = "Sent to PC";
  json(200, "{\"action\":\"" + active + "\",\"id\":" + String(activeId) + "}");
}
void acknowledge() {
  if (!authorized()) return;
  expireCommands();
  if (!active.length() || server.arg("id") != String(activeId)) { json(409, "{\"error\":\"Command expired or unknown\"}"); return; }
  lastResult = server.arg("ok") == "1" ? "Key sent to Windows" : "PC could not send key";
  Serial.println(active + ": " + lastResult);
  active = ""; json(200, "{\"ok\":true}");
}
void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(ssid, wifiPassword)) { Serial.println("Access point failed"); return; }
  snprintf(pin, sizeof(pin), "%08lX", (unsigned long)esp_random());
  server.collectHeaders(headers, 1);
  server.on("/", HTTP_GET, [](){ server.sendHeader("Cache-Control", "no-store"); server.send_P(200, "text/html; charset=utf-8", DASHBOARD); });
  server.on("/api/status", HTTP_GET, status);
  server.on("/api/command", HTTP_POST, submitCommand);
  server.on("/api/poll", HTTP_POST, [](){ poll(); });
  server.on("/api/ack", HTTP_POST, acknowledge);
  server.begin();
  Serial.println("RK Computer Controller");
  Serial.println(WiFi.softAPIP());
  Serial.print("Pairing PIN: "); Serial.println(pin);
}
void loop() { server.handleClient(); expireCommands(); delay(2); }
