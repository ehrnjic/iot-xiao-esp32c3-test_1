#include <WiFiManager.h>
#include <LittleFS.h>
#include <ESPAsyncWebServer.h>

const char* otaUser = "majstor-lale";
const char* otaPass = "tataratira";

AsyncWebServer server(80);

void initWebServer() {

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
      if (!LittleFS.exists("/index.html")) {
          request->send(404, "text/plain", "index.html not found");
          return;
      }
      request->send(LittleFS, "/index.html", "text/html");
  });

  server.on("/ota", HTTP_GET, [](AsyncWebServerRequest *request){
      if (!request->authenticate(otaUser, otaPass))
          return request->requestAuthentication();
      request->send(LittleFS, "/ota.html", "text/html");
  });

  server.on("/update", HTTP_POST,
    [](AsyncWebServerRequest *request) {
      if (!request->authenticate(otaUser, otaPass))
        return request->requestAuthentication();

      bool ok = !Update.hasError();
      request->send(200, "text/plain", ok ? "OK" : "FAIL");
      if (ok) {
        delay(500);
        ESP.restart();
      }
    },
    [](AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {

      if (!request->authenticate(otaUser, otaPass))
        return;

      if (index == 0) {
        Serial.println("OTA Update start");
        Update.begin();
      }

      Update.write(data, len);

      if (final) {
        Update.end(true);
        Serial.println("OTA Update finished");
      }
    }
  );

    server.begin();
    Serial.println("AsyncWebServer pokrenut.");
}

void setup() {
    Serial.begin(115200);
    delay(500);

    // --- LittleFS ---
    if (!LittleFS.begin()) {
        Serial.println("LittleFS NIJE inicijalizovan!");
    } else {
        Serial.println("LittleFS OK.");
    }

    WiFiManager wm;
    wm.setConfigPortalBlocking(true);
    wm.setConfigPortalTimeout(180);

    if (!wm.autoConnect("XIAO-Setup")) {
        Serial.println("WiFi konekcija nije uspjela → restart");
        ESP.restart();
    }

    Serial.println("WiFi OK");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());

    initWebServer();
}

void loop() {}