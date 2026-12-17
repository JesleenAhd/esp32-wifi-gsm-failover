// Lab example for ESP32 + SIM800 on a carrier with 2G data coverage.
// Probes use metered data. Configure a TCP service that you operate.
#define TINY_GSM_MODEM_SIM800
#include <WiFi.h>
#include <TinyGsmClient.h>
#include <LinkHandoff.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
constexpr char SSID[] = "", WIFI_PASSWORD[] = "", APN[] = "", PROBE_HOST[] = "";
constexpr uint16_t PROBE_PORT = 443;
#endif

TinyGsm modem(Serial2);
TinyGsmClient cell(modem);
WiFiClient wifi;
handoff::Selector routes({2, 2, 60000, 120000});
bool configured = false;

void setup() {
  Serial.begin(115200);
  configured = SSID[0] && APN[0] && PROBE_HOST[0];
  if (!configured) {
    Serial.println("Copy secrets.example.h to secrets.h and configure the lab.");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(SSID, WIFI_PASSWORD);
  Serial2.begin(9600, SERIAL_8N1, 16, 17);
  if (!modem.init()) Serial.println("Check modem power, baud rate and SIM");
}

void loop() {
  if (!configured) { delay(1000); return; }
  static bool first = true;
  static uint32_t last = 0;
  if (!first && millis() - last < 15000) { delay(20); return; }
  first = false;
  bool cellOk = false;
  if (modem.isNetworkConnected() &&
      (modem.isGprsConnected() || modem.gprsConnect(APN))) {
    cellOk = cell.connect(PROBE_HOST, PROBE_PORT, 5);
    cell.stop();
  }
  bool wifiOk = WiFi.status() == WL_CONNECTED &&
                wifi.connect(PROBE_HOST, PROBE_PORT, 3000);
  wifi.stop();
  last = millis();
  const auto before = routes.current();
  const auto after = routes.sample(last, wifiOk, cellOk);
  // Use this transport for the next NEW application connection. The probes
  // above use separate sockets in time, never an active application socket.
  Client* selected = nullptr;
  if (after == handoff::Link::Wifi) selected = &wifi;
  if (after == handoff::Link::Cellular) selected = &cell;
  Serial.printf("Wi-Fi=%d GSM=%d route=%s%s\n", wifiOk, cellOk,
                !selected ? "offline" : selected == &wifi ? "wifi" : "gsm",
                before == after ? "" : " (changed)");
}
