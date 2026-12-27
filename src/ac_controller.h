#pragma once

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRac.h>
#include <Preferences.h>

struct AcState {
    bool power = false;
    uint8_t temperature = 23;
    String mode = "COOL";   // COOL, HEAT, AUTO, DRY, FAN
    uint8_t fan = 0;        // 0=AUTO, 1=LOW, 2=MEDIUM, 3=HIGH
    bool swingV = false;
    bool eco = false;
    bool displayLight = true;
    String protocol = "KELON168";
};

class AcController {
public:
    explicit AcController(uint16_t irTxPin);

    void begin();
    bool applyAndSend();

    const AcState& state() const { return state_; }

    bool setPower(bool on, bool sendNow = true);
    bool setTemperature(float tempC, bool sendNow = true);
    bool setMode(const String& modeStr, bool sendNow = true);
    bool setFan(uint8_t fanLevel, bool sendNow = true);
    bool setSwingV(bool on, bool sendNow = true);
    bool setEco(bool on, bool sendNow = true);
    bool setDisplayLight(bool on, bool sendNow = true);
    bool setProtocol(const String& protocolName, bool sendTestCommand = false);

    // Converte o modo atual para o formato aceito pelo SinricPro ("COOL", "HEAT", "AUTO", "ECO", "OFF")
    String toSinricMode() const;

    static decode_type_t parseProtocol(const String& name);
    static bool isSupportedProtocolName(const String& name);

private:
    IRac ac_;
    Preferences prefs_;
    AcState state_;

    void loadFromNvs();
    void saveToNvs();
    void blinkTxLed();
    static stdAc::opmode_t parseOpMode(const String& modeStr);
    static stdAc::fanspeed_t parseFanSpeed(uint8_t fanLevel);
};
