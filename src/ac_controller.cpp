#include "ac_controller.h"
#include "config.h"

namespace {

constexpr const char* NVS_NAMESPACE = "aircontrol";

const char* SUPPORTED_PROTOCOLS[] = {
    "KELON168",
    "KELON",
    "COOLIX",
    "MIDEA",
    "GREE",
    "TCL112AC"
};

String normalizeUpper(String s) {
    s.trim();
    s.toUpperCase();
    return s;
}

}  // namespace

AcController::AcController(uint16_t irTxPin) : ac_(irTxPin) {}

void AcController::begin() {
    pinMode(PIN_STATUS_LED, OUTPUT);
    digitalWrite(PIN_STATUS_LED, STATUS_LED_ACTIVE_LOW ? HIGH : LOW);

    loadFromNvs();

    Serial.printf("[AC] Inicializado | Protocolo=%s | Power=%s | Temp=%uC | Modo=%s | Fan=%u\r\n",
                  state_.protocol.c_str(),
                  state_.power ? "ON" : "OFF",
                  state_.temperature,
                  state_.mode.c_str(),
                  state_.fan);
}

void AcController::loadFromNvs() {
    if (!prefs_.begin(NVS_NAMESPACE, true)) {
        return;
    }

    state_.power = prefs_.getBool("power", false);
    state_.temperature = prefs_.getUChar("temp", AC_TEMP_DEFAULT);
    state_.mode = prefs_.getString("mode", "COOL");
    state_.fan = prefs_.getUChar("fan", 0);
    state_.swingV = prefs_.getBool("swingv", false);
    state_.eco = prefs_.getBool("eco", false);
    state_.displayLight = prefs_.getBool("light", true);
    state_.protocol = prefs_.getString("proto", "KELON168");
    prefs_.end();

    if (state_.temperature < AC_TEMP_MIN || state_.temperature > AC_TEMP_MAX) {
        state_.temperature = AC_TEMP_DEFAULT;
    }
    if (state_.fan > 3) {
        state_.fan = 0;
    }
    if (!isSupportedProtocolName(state_.protocol)) {
        state_.protocol = "KELON168";
    }
}

void AcController::saveToNvs() {
    if (!prefs_.begin(NVS_NAMESPACE, false)) {
        return;
    }
    prefs_.putBool("power", state_.power);
    prefs_.putUChar("temp", state_.temperature);
    prefs_.putString("mode", state_.mode);
    prefs_.putUChar("fan", state_.fan);
    prefs_.putBool("swingv", state_.swingV);
    prefs_.putBool("eco", state_.eco);
    prefs_.putBool("light", state_.displayLight);
    prefs_.putString("proto", state_.protocol);
    prefs_.end();
}

void AcController::blinkTxLed() {
    digitalWrite(PIN_STATUS_LED, STATUS_LED_ACTIVE_LOW ? LOW : HIGH);
    delay(45);
    digitalWrite(PIN_STATUS_LED, STATUS_LED_ACTIVE_LOW ? HIGH : LOW);
}

bool AcController::isSupportedProtocolName(const String& name) {
    String upper = normalizeUpper(name);
    for (const char* p : SUPPORTED_PROTOCOLS) {
        if (upper == p) {
            return true;
        }
    }
    return false;
}

decode_type_t AcController::parseProtocol(const String& name) {
    String upper = normalizeUpper(name);
    if (upper == "KELON168") return decode_type_t::KELON168;
    if (upper == "KELON")    return decode_type_t::KELON;
    if (upper == "COOLIX")   return decode_type_t::COOLIX;
    if (upper == "MIDEA")    return decode_type_t::MIDEA;
    if (upper == "GREE")     return decode_type_t::GREE;
    if (upper == "TCL112AC") return decode_type_t::TCL112AC;
    return decode_type_t::KELON168;
}

stdAc::opmode_t AcController::parseOpMode(const String& modeStr) {
    String upper = normalizeUpper(modeStr);
    if (upper == "HEAT") return stdAc::opmode_t::kHeat;
    if (upper == "AUTO") return stdAc::opmode_t::kAuto;
    if (upper == "DRY")  return stdAc::opmode_t::kDry;
    if (upper == "FAN")  return stdAc::opmode_t::kFan;
    return stdAc::opmode_t::kCool;
}

stdAc::fanspeed_t AcController::parseFanSpeed(uint8_t fanLevel) {
    switch (fanLevel) {
        case 1:  return stdAc::fanspeed_t::kLow;
        case 2:  return stdAc::fanspeed_t::kMedium;
        case 3:  return stdAc::fanspeed_t::kHigh;
        default: return stdAc::fanspeed_t::kAuto;
    }
}

bool AcController::applyAndSend() {
    decode_type_t proto = parseProtocol(state_.protocol);
    if (!IRac::isProtocolSupported(proto)) {
        Serial.printf("[AC] Erro: protocolo %s não suportado pelo IRac\r\n", state_.protocol.c_str());
        return false;
    }

    ac_.next.protocol = proto;
    ac_.next.model = -1;
    ac_.next.power = state_.power;
    ac_.next.mode = parseOpMode(state_.mode);
    ac_.next.celsius = true;
    ac_.next.degrees = state_.temperature;
    ac_.next.fanspeed = parseFanSpeed(state_.fan);
    ac_.next.swingv = state_.swingV ? stdAc::swingv_t::kAuto : stdAc::swingv_t::kOff;
    ac_.next.swingh = stdAc::swingh_t::kOff;
    ac_.next.econo = state_.eco;
    ac_.next.light = state_.displayLight;
    ac_.next.turbo = false;
    ac_.next.quiet = false;
    ac_.next.sleep = -1;

    bool ok = ac_.sendAc();
    blinkTxLed();
    saveToNvs();

    Serial.printf("[IR TX] %s | Proto=%s | Power=%s | Temp=%uC | Modo=%s | Fan=%u | Swing=%s | Eco=%s\r\n",
                  ok ? "OK" : "FALHA",
                  state_.protocol.c_str(),
                  state_.power ? "ON" : "OFF",
                  state_.temperature,
                  state_.mode.c_str(),
                  state_.fan,
                  state_.swingV ? "ON" : "OFF",
                  state_.eco ? "ON" : "OFF");
    return ok;
}

bool AcController::setPower(bool on, bool sendNow) {
    state_.power = on;
    return sendNow ? applyAndSend() : true;
}

bool AcController::setTemperature(float tempC, bool sendNow) {
    int rounded = static_cast<int>(roundf(tempC));
    if (rounded < AC_TEMP_MIN) rounded = AC_TEMP_MIN;
    if (rounded > AC_TEMP_MAX) rounded = AC_TEMP_MAX;
    state_.temperature = static_cast<uint8_t>(rounded);
    return sendNow ? applyAndSend() : true;
}

bool AcController::setMode(const String& modeStr, bool sendNow) {
    String upper = normalizeUpper(modeStr);
    if (upper == "OFF") {
        state_.power = false;
    } else if (upper == "ECO") {
        state_.power = true;
        state_.mode = "COOL";
        state_.eco = true;
    } else if (upper == "COOL" || upper == "HEAT" || upper == "AUTO" || upper == "DRY" || upper == "FAN") {
        state_.power = true;
        state_.mode = upper;
        if (upper != "COOL") {
            state_.eco = false;
        }
    } else {
        return false;
    }
    return sendNow ? applyAndSend() : true;
}

bool AcController::setFan(uint8_t fanLevel, bool sendNow) {
    if (fanLevel > 3) {
        fanLevel = 3;
    }
    state_.fan = fanLevel;
    return sendNow ? applyAndSend() : true;
}

bool AcController::setSwingV(bool on, bool sendNow) {
    state_.swingV = on;
    return sendNow ? applyAndSend() : true;
}

bool AcController::setEco(bool on, bool sendNow) {
    state_.eco = on;
    return sendNow ? applyAndSend() : true;
}

bool AcController::setDisplayLight(bool on, bool sendNow) {
    state_.displayLight = on;
    return sendNow ? applyAndSend() : true;
}

bool AcController::setProtocol(const String& protocolName, bool sendTestCommand) {
    String upper = normalizeUpper(protocolName);
    if (!isSupportedProtocolName(upper)) {
        return false;
    }
    state_.protocol = upper;
    saveToNvs();
    if (sendTestCommand) {
        return applyAndSend();
    }
    return true;
}

String AcController::toSinricMode() const {
    if (!state_.power) return "OFF";
    if (state_.eco && state_.mode == "COOL") return "ECO";
    if (state_.mode == "HEAT" || state_.mode == "AUTO" || state_.mode == "COOL") {
        return state_.mode;
    }
    // SinricPro WindowAC trabalha melhor com COOL/HEAT/AUTO/ECO/OFF
    return "COOL";
}
