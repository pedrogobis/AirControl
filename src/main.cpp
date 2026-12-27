#include <Arduino.h>
#include "config.h"

#ifdef IR_SNIFFER_MODE
// ============================================================================
// MODO SNIFFER IR (ambiente PlatformIO: ir_sniffer)
// Use este modo apenas se conectar um receptor IR (VS1838B/TSOP1838) no GPIO5
// para descobrir o protocolo exato do controle remoto original.
// ============================================================================
#include <IRremoteESP8266.h>
#include <IRrecv.h>
#include <IRac.h>
#include <IRutils.h>

constexpr uint16_t kCaptureBufferSize = 1024;
constexpr uint8_t  kSnifferTimeoutMs = 50;

IRrecv irrecv(PIN_IR_RX, kCaptureBufferSize, kSnifferTimeoutMs, true);
decode_results results;

void setup() {
    Serial.begin(115200);
    delay(1500);
    irrecv.enableIRIn();
    Serial.println("\r\n========================================");
    Serial.println("AirControl - Modo IR Sniffer (Receptor)");
    Serial.printf("Receptor IR conectado no GPIO %u\r\n", PIN_IR_RX);
    Serial.println("Aponte o controle do Vix AS-09UW2RLDDK00 e aperte um botao...");
    Serial.println("========================================\r\n");
}

void loop() {
    if (irrecv.decode(&results)) {
        Serial.println("----------------------------------------");
        Serial.print(resultToHumanReadableBasic(&results));
        String description = IRAcUtils::resultAcToString(&results);
        if (description.length()) {
            Serial.println("Detalhes AC: " + description);
        }
        Serial.println(resultToSourceCode(&results));
        Serial.println("----------------------------------------\r\n");
        irrecv.resume();
    }
    delay(20);
}

#else
// ============================================================================
// FIRMWARE PRINCIPAL: SinricPro (Alexa + App) + Painel Web Local + IR
// ============================================================================
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>
#include <SinricPro.h>
#include <SinricProWindowAC.h>

#include "ac_controller.h"
#include "web_ui.h"

#if __has_include("secrets.h")
  #include "secrets.h"
  #define HAS_REAL_SECRETS_FILE 1
#else
  #include "secrets.example.h"
  #define HAS_REAL_SECRETS_FILE 0
#endif

AcController acController(PIN_IR_TX);
WebServer webServer(WEB_SERVER_PORT);

bool sinricConfigured = false;
bool sinricConnected = false;
unsigned long lastWifiRetryMs = 0;

bool isPlaceholder(const char* val) {
    if (!val || val[0] == '\0') return true;
    String s(val);
    return s.startsWith("SEU_") || s.startsWith("NOME_");
}

// Converte rangeValue do SinricPro (aceita 0..3 ou 0..100%) para 0..3
uint8_t mapSinricFanToLevel(int rangeValue) {
    if (rangeValue <= 0) return 0;      // Auto
    if (rangeValue <= 3) return static_cast<uint8_t>(rangeValue);  // 1=Baixa, 2=Media, 3=Alta
    if (rangeValue <= 33) return 1;
    if (rangeValue <= 66) return 2;
    return 3;
}

void syncStateToSinric() {
    if (!sinricConfigured || !sinricConnected) return;

    SinricProWindowAC& myAc = SinricPro[SINRIC_AC_ID];
    const AcState& s = acController.state();
    myAc.sendPowerStateEvent(s.power);
    myAc.sendTargetTemperatureEvent(static_cast<float>(s.temperature));
    myAc.sendThermostatModeEvent(acController.toSinricMode());
    myAc.sendRangeValueEvent(static_cast<int>(s.fan));
}

// ============================================================================
// Callbacks do SinricPro (Alexa e App SinricPro -> ESP32)
// ============================================================================
bool onPowerState(const String& deviceId, bool& state) {
    Serial.printf("[SinricPro] Power -> %s\r\n", state ? "ON" : "OFF");
    acController.setPower(state, true);
    return true;
}

bool onTargetTemperature(const String& deviceId, float& temperature) {
    Serial.printf("[SinricPro] TargetTemp -> %.1f C\r\n", temperature);
    acController.setPower(true, false);
    acController.setTemperature(temperature, true);
    temperature = static_cast<float>(acController.state().temperature);
    return true;
}

bool onAdjustTargetTemperature(const String& deviceId, float& temperatureDelta) {
    float nextTemp = static_cast<float>(acController.state().temperature) + temperatureDelta;
    Serial.printf("[SinricPro] AdjustTemp (%+.1f) -> %.1f C\r\n", temperatureDelta, nextTemp);
    acController.setPower(true, false);
    acController.setTemperature(nextTemp, true);
    temperatureDelta = static_cast<float>(acController.state().temperature);
    return true;
}

bool onThermostatMode(const String& deviceId, String& mode) {
    Serial.printf("[SinricPro] Mode -> %s\r\n", mode.c_str());
    acController.setMode(mode, true);
    mode = acController.toSinricMode();
    return true;
}

bool onRangeValue(const String& deviceId, int& rangeValue) {
    uint8_t fanLevel = mapSinricFanToLevel(rangeValue);
    Serial.printf("[SinricPro] Fan RangeValue %d -> Nivel %u\r\n", rangeValue, fanLevel);
    acController.setFan(fanLevel, true);
    rangeValue = static_cast<int>(fanLevel);
    return true;
}

bool onAdjustRangeValue(const String& deviceId, int& rangeDelta) {
    int nextFan = static_cast<int>(acController.state().fan) + rangeDelta;
    if (nextFan < 0) nextFan = 0;
    if (nextFan > 3) nextFan = 3;
    Serial.printf("[SinricPro] AdjustFan (%+d) -> Nivel %d\r\n", rangeDelta, nextFan);
    acController.setFan(static_cast<uint8_t>(nextFan), true);
    rangeDelta = nextFan;
    return true;
}

// ============================================================================
// API HTTP e Painel Web Local
// ============================================================================
String buildStatusJson() {
    JsonDocument doc;
    const AcState& s = acController.state();
    doc["power"] = s.power;
    doc["temperature"] = s.temperature;
    doc["mode"] = s.mode;
    doc["fan"] = s.fan;
    doc["swingV"] = s.swingV;
    doc["eco"] = s.eco;
    doc["displayLight"] = s.displayLight;
    doc["protocol"] = s.protocol;
    doc["ip"] = WiFi.localIP().toString();
    doc["rssi"] = WiFi.RSSI();
    doc["sinricConfigured"] = sinricConfigured;
    doc["sinricConnected"] = sinricConnected;

    String out;
    serializeJson(doc, out);
    return out;
}

void setupWebServer() {
    webServer.on("/", HTTP_GET, []() {
        webServer.send_P(200, "text/html; charset=utf-8", WEB_UI_HTML);
    });

    webServer.on("/api/status", HTTP_GET, []() {
        webServer.send(200, "application/json", buildStatusJson());
    });

    webServer.on("/api/control", HTTP_POST, []() {
        if (!webServer.hasArg("plain")) {
            webServer.send(400, "application/json", "{\"error\":\"Body vazio\"}");
            return;
        }

        JsonDocument doc;
        DeserializationError err = deserializeJson(doc, webServer.arg("plain"));
        if (err) {
            webServer.send(400, "application/json", "{\"error\":\"JSON invalido\"}");
            return;
        }

        if (!doc["mode"].isNull()) {
            acController.setMode(doc["mode"].as<String>(), false);
        }
        if (!doc["power"].isNull()) {
            acController.setPower(doc["power"].as<bool>(), false);
        }
        if (!doc["temperature"].isNull()) {
            acController.setTemperature(doc["temperature"].as<float>(), false);
        }
        if (!doc["fan"].isNull()) {
            acController.setFan(doc["fan"].as<uint8_t>(), false);
        }
        if (!doc["swingV"].isNull()) {
            acController.setSwingV(doc["swingV"].as<bool>(), false);
        }
        if (!doc["eco"].isNull()) {
            acController.setEco(doc["eco"].as<bool>(), false);
        }
        if (!doc["displayLight"].isNull()) {
            acController.setDisplayLight(doc["displayLight"].as<bool>(), false);
        }

        acController.applyAndSend();
        syncStateToSinric();
        webServer.send(200, "application/json", buildStatusJson());
    });

    webServer.on("/api/protocol", HTTP_POST, []() {
        if (!webServer.hasArg("plain")) {
            webServer.send(400, "application/json", "{\"error\":\"Body vazio\"}");
            return;
        }

        JsonDocument doc;
        if (deserializeJson(doc, webServer.arg("plain")) || doc["protocol"].isNull()) {
            webServer.send(400, "application/json", "{\"error\":\"Protocolo ausente\"}");
            return;
        }

        String proto = doc["protocol"].as<String>();
        bool testSend = doc["test"] | false;
        if (!acController.setProtocol(proto, testSend)) {
            webServer.send(400, "application/json", "{\"error\":\"Protocolo invalido\"}");
            return;
        }

        webServer.send(200, "application/json", buildStatusJson());
    });

    webServer.begin();
    Serial.printf("[Web] Painel disponivel em http://%s/ e http://%s.local/\r\n",
                  WiFi.localIP().toString().c_str(),
                  MDNS_HOSTNAME);
}

void setupWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    if (ESP32C3_SUPERMINI_LOW_TX_POWER) {
        WiFi.setTxPower(WIFI_POWER_8_5dBm);
    }

    Serial.printf("[WiFi] Conectando em '%s'", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    unsigned long startMs = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startMs < 20000) {
        delay(400);
        Serial.print(".");
    }
    Serial.println();

    if (WiFi.status() == WL_CONNECTED) {
        Serial.printf("[WiFi] Conectado! IP: %s | RSSI: %d dBm\r\n",
                      WiFi.localIP().toString().c_str(),
                      WiFi.RSSI());
        if (MDNS.begin(MDNS_HOSTNAME)) {
            MDNS.addService("http", "tcp", WEB_SERVER_PORT);
        }
    } else {
        Serial.println("[WiFi] Ainda sem conexao. Verifique SSID/senha (apenas 2.4 GHz) em include/secrets.h.");
    }
}

void setupSinricPro() {
    sinricConfigured = !isPlaceholder(SINRIC_APP_KEY) &&
                       !isPlaceholder(SINRIC_APP_SECRET) &&
                       !isPlaceholder(SINRIC_AC_ID);

    if (!sinricConfigured) {
        Serial.println("[SinricPro] Credenciais nao configuradas ainda. Rodando apenas no Painel Web Local.");
        return;
    }

    SinricProWindowAC& myAc = SinricPro[SINRIC_AC_ID];
    myAc.onPowerState(onPowerState);
    myAc.onTargetTemperature(onTargetTemperature);
    myAc.onAdjustTargetTemperature(onAdjustTargetTemperature);
    myAc.onThermostatMode(onThermostatMode);
    myAc.onRangeValue(onRangeValue);
    myAc.onAdjustRangeValue(onAdjustRangeValue);

    SinricPro.onConnected([]() {
        sinricConnected = true;
        Serial.println("[SinricPro] Conectado a nuvem (Alexa pronta)!");
        syncStateToSinric();
    });

    SinricPro.onDisconnected([]() {
        sinricConnected = false;
        Serial.println("[SinricPro] Desconectado da nuvem.");
    });

    SinricPro.begin(SINRIC_APP_KEY, SINRIC_APP_SECRET);
}

void setup() {
    Serial.begin(115200);
    delay(1500);
    Serial.println("\r\n========================================");
    Serial.println("AirControl - ESP32-C3 SuperMini (Vix AS-09UW2RLDDK00)");
    Serial.println("========================================");

#if !HAS_REAL_SECRETS_FILE
    Serial.println("[AVISO] Copie include/secrets.example.h para include/secrets.h com seu Wi-Fi e SinricPro!");
#endif

    acController.begin();
    setupWiFi();
    setupWebServer();
    setupSinricPro();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED && millis() - lastWifiRetryMs > 15000) {
        lastWifiRetryMs = millis();
        Serial.println("[WiFi] Tentando reconectar...");
        WiFi.reconnect();
    }

    webServer.handleClient();

    if (sinricConfigured) {
        SinricPro.handle();
    }
}
#endif
