// On Air sign controller.
//
// Switches the sign's light from three places:
//   - POST /on and POST /off, called by the Discord bot. Both need the shared
//     token in the X-On-Air-Token header.
//   - GET /status, which returns {"on":true|false}.
//   - The push button on the sign, which toggles the light on each press.
//
// Wi-Fi credentials and the token are read from /secrets.txt on LittleFS at
// boot (see data/secrets.example.txt).

#include <Arduino.h>
#include <LittleFS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <jled.h>

// --- Pins ---------------------------------------------------------------

const int LIGHT_PIN = 26;       // relay / transistor driving the sign
const int BUTTON_PIN = 21;      // push button on the sign
const int STATUS_LED_PIN = 25;  // blinks while Wi-Fi is not connected

const unsigned long BUTTON_DEBOUNCE_MS = 30;

// --- Config (loaded from /secrets.txt) ----------------------------------

static char wifiSsid[64] = "";
static char wifiPassword[64] = "";
static char apiToken[65] = "";

// --- State --------------------------------------------------------------

WebServer server(80);
auto statusLed = JLed(STATUS_LED_PIN).Blink(500, 500).Forever();

bool lightOn = false;

// The button is read in loop(). Its resting level is learned at boot, so it
// works whether the board's resistor pulls the pin up or down.
int buttonIdleLevel = LOW;
int buttonStableLevel = LOW;
int buttonLastReading = LOW;
unsigned long buttonLastChange = 0;

// --- Light ---------------------------------------------------------------

void setLight(bool on) {
  lightOn = on;
  digitalWrite(LIGHT_PIN, on ? HIGH : LOW);
  Serial.printf("Light %s\n", on ? "on" : "off");
}

// Toggles the light once per press: when the pin has settled away from its
// resting level for BUTTON_DEBOUNCE_MS. Releasing the button does nothing.
void checkButton() {
  int reading = digitalRead(BUTTON_PIN);
  unsigned long now = millis();

  if (reading != buttonLastReading) {
    buttonLastReading = reading;
    buttonLastChange = now;
    return;
  }

  if (now - buttonLastChange < BUTTON_DEBOUNCE_MS || reading == buttonStableLevel) return;

  buttonStableLevel = reading;
  if (reading != buttonIdleLevel) {
    setLight(!lightOn);
  }
}

// --- Secrets -------------------------------------------------------------

// Reads /secrets.txt: one key=value pair per line, # for comments.
// Recognised keys: ssid, password, token.
void loadSecrets() {
  if (!LittleFS.begin(true)) {
    Serial.println("LittleFS mount failed");
    return;
  }

  File file = LittleFS.open("/secrets.txt", "r");
  if (!file) {
    Serial.println("/secrets.txt not found");
    LittleFS.end();
    return;
  }

  while (file.available()) {
    String line = file.readStringUntil('\n');
    line.trim();
    if (line.length() == 0 || line.startsWith("#")) continue;

    int separator = line.indexOf('=');
    if (separator < 0) continue;

    String key = line.substring(0, separator);
    String value = line.substring(separator + 1);
    key.trim();
    value.trim();

    if (key == "ssid") value.toCharArray(wifiSsid, sizeof(wifiSsid));
    else if (key == "password") value.toCharArray(wifiPassword, sizeof(wifiPassword));
    else if (key == "token") value.toCharArray(apiToken, sizeof(apiToken));
  }

  file.close();
  LittleFS.end();
  Serial.println("Secrets loaded");
}

// --- HTTP ------------------------------------------------------------------

const char* TOKEN_HEADER = "X-On-Air-Token";

// Rejects the request unless it carries the right token. Without a token in
// /secrets.txt every switch request is rejected, so a missing config can't
// leave the endpoints open.
bool isAuthorized() {
  if (apiToken[0] == '\0') {
    server.send(503, "text/plain", "No token configured\n");
    return false;
  }
  if (server.header(TOKEN_HEADER) != apiToken) {
    server.send(401, "text/plain", "Invalid token\n");
    return false;
  }
  return true;
}

void sendStatus() {
  server.send(200, "application/json", lightOn ? "{\"on\":true}\n" : "{\"on\":false}\n");
}

void handleOn() {
  if (!isAuthorized()) return;
  setLight(true);
  sendStatus();
}

void handleOff() {
  if (!isAuthorized()) return;
  setLight(false);
  sendStatus();
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found\n");
}

// --- Setup / loop ---------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  setLight(false);

  loadSecrets();
  if (apiToken[0] == '\0') {
    Serial.println("Warning: no token in /secrets.txt, /on and /off will be rejected");
  }

  Serial.print("MAC address: ");
  Serial.println(WiFi.macAddress());
  Serial.print("Connecting to ");
  Serial.println(wifiSsid);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiSsid, wifiPassword);

  pinMode(BUTTON_PIN, INPUT);
  buttonIdleLevel = buttonStableLevel = buttonLastReading = digitalRead(BUTTON_PIN);

  const char* collectedHeaders[] = {TOKEN_HEADER};
  server.collectHeaders(collectedHeaders, 1);
  server.on("/on", HTTP_POST, handleOn);
  server.on("/off", HTTP_POST, handleOff);
  server.on("/status", HTTP_GET, sendStatus);
  server.onNotFound(handleNotFound);
  server.begin();
}

void loop() {
  static bool wasConnected = false;
  bool connected = WiFi.status() == WL_CONNECTED;

  if (connected != wasConnected) {
    wasConnected = connected;
    if (connected) {
      Serial.print("Wi-Fi connected, IP address: ");
      Serial.println(WiFi.localIP());
      statusLed.Stop();
      digitalWrite(STATUS_LED_PIN, LOW);
    } else {
      Serial.println("Wi-Fi disconnected, reconnecting...");
      statusLed.Reset();
    }
  }
  if (!connected) statusLed.Update();

  checkButton();

  server.handleClient();
}
