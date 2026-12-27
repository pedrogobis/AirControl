#pragma once

#include <Arduino.h>

// ============================================================================
// Pinagem do ESP32-C3 SuperMini
// Evitamos GPIO2, GPIO8 e GPIO9 (pinos de strapping/boot) para o emissor IR.
// ============================================================================
constexpr uint16_t PIN_IR_TX = 4;    // Base do transistor NPN (via resistor 1kΩ) -> LED IR 940nm
constexpr uint16_t PIN_IR_RX = 5;    // (Opcional) Pino OUT do receptor IR VS1838B/TSOP1838
constexpr uint8_t  PIN_STATUS_LED = 8; // LED azul embutido na ESP32-C3 SuperMini (ativo em LOW)
constexpr bool     STATUS_LED_ACTIVE_LOW = true;

// ============================================================================
// Rede local e mDNS (acessível em http://aircontrol.local)
// ============================================================================
constexpr const char* MDNS_HOSTNAME = "aircontrol";
constexpr uint16_t    WEB_SERVER_PORT = 80;

// Algumas placas ESP32-C3 SuperMini têm antena cerâmica sensível à potência máxima.
// Se o Wi-Fi demorar a conectar ou cair, troque para true (reduz TX para 8.5 dBm).
constexpr bool ESP32C3_SUPERMINI_LOW_TX_POWER = true;

// ============================================================================
// Limites do ar-condicionado Vix AS-09UW2RLDDK00 (9.000 BTUs Quente/Frio)
// ============================================================================
constexpr uint8_t AC_TEMP_MIN = 16;
constexpr uint8_t AC_TEMP_MAX = 30;
constexpr uint8_t AC_TEMP_DEFAULT = 23;
