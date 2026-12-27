#pragma once

// ============================================================================
// Copie este arquivo para "include/secrets.h" e preencha suas credenciais.
// O arquivo "include/secrets.h" está no .gitignore para não vazar senhas.
// ============================================================================

// Wi-Fi 2.4 GHz (ESP32-C3 não suporta redes 5 GHz)
#define WIFI_SSID          "NOME_DA_SUA_REDE_2G"
#define WIFI_PASS          "SENHA_DO_SEU_WIFI"

// SinricPro (https://portal.sinric.pro)
// Deixe como está se quiser testar primeiro apenas o Painel Web local.
#define SINRIC_APP_KEY     "SEU_APP_KEY_AQUI"
#define SINRIC_APP_SECRET  "SEU_APP_SECRET_AQUI"
#define SINRIC_AC_ID       "SEU_DEVICE_ID_AQUI"
