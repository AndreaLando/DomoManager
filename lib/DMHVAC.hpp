
#ifndef DMHVAC_H
#define DMHVAC_H

#pragma once

/* ============================================================================
   SVILUPPATORE
   ============================================================================

   Nome:            Andrea Lando
   Contatto:        mail@domo-manager.it
  
   Versione modulo: 1.0.0
   Ultima modifica: 2026‑03‑24
   Note:
                    • Nessuna

   ============================================================================ */
   
#include <Arduino.h>
#include <vector>

#include "DMEquipment.hpp"

// ============================================================================
//   HEAT PUMP CONTROLLER (motore HVAC puro)
// ============================================================================

class HeatPumpController {
public:
    enum class Mode { OFF, MANUAL, HEATING, COOLING, AUTO, DEFROST };
    enum class FanSpeed {
        LOW_SPEED,
        MEDIUM_SPEED,
        HIGH_SPEED
    };

    struct HVACTime {
        uint8_t dayOfWeek;
        uint8_t hour;
        uint8_t minute;
    };

    enum class HydraulicTarget {
        SPACE_HEATING,
        DHW
    };

    struct Config {
        float hysteresis = 0.5f;
        float fanHysteresis = 0.3f;

        float diffLow = 0.5f;
        float diffMed = 1.5f;

        float defrostThreshold = 3.0f;
        unsigned long defrostDurationMs = 300000;

        unsigned long maxOnTimeMs = 7200000;
        unsigned long minSwitchDelayMs = 120000;
        unsigned long minOffTimeMs = 180000;

        float minOutdoorTemp = -7.0f;
        float maxOutdoorTemp = 45.0f;

        unsigned long windowOpenTimeoutMs = 15000;

        unsigned long postCirculationMs = 60000;
        unsigned long minCirculationCycleMs = 5000;
    };

    // -------------------------
    //   ZONE HVAC
    // -------------------------
    class ZoneHVAC {
    public:
        ZoneHVAC(String name, float setpoint, int fanCoilId, const Config& cfg)
            : name(name),
              temperature(20.0f),
              setpoint(setpoint),
              fanCoilNumber(fanCoilId),
              heatRequest(false),
              coolRequest(false),
              previousFanCoilState(false),
              cfg(cfg) {}

        void updateTemperature(float t) {
            temperature = t;
            updateRequests();
        }

        void setSetpoint(float sp) {
            setpoint = sp;
            updateRequests();
        }

        void updateHumidity(float h)
        {
            humidity = h;
        }

        float getHumidity() const
        {
            return humidity;
        }

        bool needsHeating() const { return heatRequest; }
        bool needsCooling() const { return coolRequest; }

        int   getFanCoilNumber() const { return fanCoilNumber; }
        float getTemperature()   const { return temperature; }
        float getSetpoint()      const { return setpoint; }
        const String& getName() const { return name; }

        bool previousFanCoilState = false;

    private:
        void updateRequests() {
            heatRequest  = (temperature < setpoint - cfg.hysteresis);
            coolRequest  = (temperature > setpoint + cfg.hysteresis);
        }

        String name;
        float  temperature;
        float humidity = 0.0f;
        float  setpoint;
        int    fanCoilNumber;

        bool heatRequest;
        bool coolRequest;

        const Config& cfg;
    };

public:
    HeatPumpController(Mode mode, float setpoint, const Config& cfg);
    ~HeatPumpController();
    HeatPumpController(const HeatPumpController&) = delete;
    HeatPumpController& operator=(const HeatPumpController&) = delete;
    void reconfigure(Mode mode, float setpoint, const Config& cfg);
    void clearZones();

    void setMode(Mode m);
    void setSetpoint(float sp);

    void updateIndoorTemperature(float t);
    void updateOutdoorTemperature(float t);

    ZoneHVAC* createZone(const String& name, float setpoint, int fanCoilId);
    void updateZone(const String& name, float temperature);
    void setWindowOpen(bool state, uint32_t now);

    void setCompressorCallback(std::function<void(bool)> cb) { compressorCallback = cb; }
    void setFanCoilCallback(std::function<void(String,int,bool)> cb) { fanCoilCallback = cb; }
    void setCirculationPumpCallback(std::function<void(bool)> cb) { circulationCallback = cb; }

    void setThreeWayValveCallback(std::function<void(HydraulicTarget)> cb) {
        threeWayValveCallback = cb;
    }

    void selectHydraulicTarget(HydraulicTarget t) {
        if (hydraulicTarget != t) {
            hydraulicTarget = t;
            if (threeWayValveCallback) threeWayValveCallback(t);
        }
    }

    HydraulicTarget getHydraulicTarget() const { return hydraulicTarget; }

    // -------------------------
    //   ACS CONFIG
    // -------------------------
    void enableACS(bool en) { acsEnabled = en; }
    void setACSPriority(bool en) { acsPriority = en; }
    void setDhwSetpoint(float sp) { dhwSetpoint = sp; }

    void setDhwTempReader(std::function<float()> fn) { readDhwTemp = fn; }

    void enableAntiLegionella(bool en) { antiLegionellaEnabled = en; }
    void setAntiLegionellaSchedule(uint8_t day, uint8_t hour) {
        antiLegionellaDay = day;
        antiLegionellaHour = hour;
    }
    void setAntiLegionellaParams(float sp, unsigned long maxMs) {
        antiLegionellaSetpoint = sp;
        antiLegionellaMaxDurationMs = maxMs;
    }

    // -------------------------
    //   GETTERS
    // -------------------------
    bool      isCompressorActive() const;
    FanSpeed  getFanSpeed()        const;
    Mode      getMode()            const;
    float     getSetpoint()        const;
    float     getIndoorTemperature()  const;
    float     getOutdoorTemperature() const;
    const std::vector<ZoneHVAC*>& getZoneList() const { return zones; }

    // -------------------------
    //   PUBLIC HVAC INTERNALS
    // -------------------------
    void controlLoop(uint32_t now);
    void handleACS(uint32_t now, const HVACTime& t);

    class Diagnostic {
    public:
        static void Report(const HeatPumpController& hp);
    };

private:
    void heatingControl(uint32_t now);
    void coolingControl(uint32_t now);

    void evaluateZoneRequests(bool& heatReq, bool& coolReq);
    void updateFanCoils(Mode effectiveMode);

    void updateFanSpeed(Mode effectiveMode);
    void setFanSpeed(FanSpeed v);

    bool minimumDelayElapsed(uint32_t now) const;
    bool canTurnOn(uint32_t now) const;

    void activateCompressor(uint32_t now);
    void deactivateCompressor(uint32_t now);
    void forceCompressorOff();

    void startDefrost(uint32_t now);
    void handleDefrost(uint32_t now);

    void handleCirculationPump(uint32_t now);
    void activateCirculationPump(uint32_t now);
    void deactivateCirculationPump(uint32_t now);

    void handleNormalDhw(uint32_t now, float dhwTemp);
    void handleAntiLegionella(uint32_t now, const HVACTime& t, float dhwTemp);

private:
    Mode  mode;
    float setpoint;

    float indoorTemperature;
    float outdoorTemperature;

    bool     compressorActive;
    FanSpeed fanSpeed;

    bool safetyActive;

    unsigned long lastStateChangeTime;
    unsigned long compressorOnTime;

    unsigned long defrostStartTime;

    bool          windowOpen = false;
    unsigned long windowOpenStartTime = 0;

    bool          circulationActive = false;
    unsigned long lastCirculationChangeTime = 0;

    std::vector<ZoneHVAC*> zones;

    std::function<void(bool)>               compressorCallback;
    std::function<void(String,int,bool)>    fanCoilCallback;
    std::function<void(bool)>               circulationCallback;
    std::function<void(HydraulicTarget)>    threeWayValveCallback;

    HydraulicTarget hydraulicTarget = HydraulicTarget::SPACE_HEATING;

    bool acsEnabled = false;
    bool acsPriority = true;

    float dhwSetpoint = 50.0f;

    bool antiLegionellaEnabled = false;
    uint8_t antiLegionellaDay = 0;
    uint8_t antiLegionellaHour = 3;
    float antiLegionellaSetpoint = 60.0f;
    unsigned long antiLegionellaMaxDurationMs = 90UL * 60UL * 1000UL;

    unsigned long antiLegionellaStart = 0;
    bool antiLegionellaActive = false;

    std::function<float()> readDhwTemp;

    Config cfg;
};

// ============================================================================
//   DMHVAC WRAPPER (alto livello) — usato da DomoManager e Task_HVAC
// ============================================================================

class DMHVAC {
public:

    // ----------------------------------------------------
    //   CONFIGURAZIONE HVAC (PUBLIC)
    // ----------------------------------------------------
    struct HVACConfig {
        bool enabled = false;
        uint32_t intervalMs = 10000;

        struct Zone {
            const char* name;

            int setpointArea;

            int temperatureArea;

            int humidityArea;

            int fanCoilId;
        };


        Zone* zones = nullptr;
        size_t zoneCount = 0;

        std::function<float()> readIndoorTemp;
        std::function<float()> readOutdoorTemp;
        std::function<bool()>  readWindowOpen;

        HeatPumpController::Mode initialMode = HeatPumpController::Mode::OFF;
        float initialSetpoint = 20.0f;
        HeatPumpController::Config hpConfig;

        struct ACSConfig {
            bool enabled = false;

            Valve* threeWayValve = nullptr;

            bool dhwPriority = true;
            float dhwSetpoint = 50.0f;

            bool antiLegionellaEnabled = false;
            uint8_t antiLegionellaDay = 0;
            uint8_t antiLegionellaHour = 3;
            float antiLegionellaSetpoint = 60.0f;
            uint32_t antiLegionellaMaxDurationMs = 90UL * 60UL * 1000UL;

            std::function<float()> readDhwTemp;
        } acs;
    };

    // ----------------------------------------------------
    //   COSTRUTTORE
    // ----------------------------------------------------
    DMHVAC() : hp(HeatPumpController::Mode::OFF, 20.0f, defaultCfg) {}

    // ----------------------------------------------------
    //   SETUP DA FRONTEND
    // ----------------------------------------------------
    void setup(const HVACConfig& cfg) {

        config = cfg;
        hp.reconfigure(cfg.initialMode, cfg.initialSetpoint, cfg.hpConfig);
        if (cfg.zones) {
            for (size_t i = 0; i < cfg.zoneCount; i++)
                hp.createZone(cfg.zones[i].name, cfg.zones[i].setpointArea, cfg.zones[i].fanCoilId);
        }

        hp.enableACS(cfg.acs.enabled);
        hp.setACSPriority(cfg.acs.dhwPriority);
        hp.setDhwSetpoint(cfg.acs.dhwSetpoint);
        hp.setDhwTempReader(cfg.acs.readDhwTemp);

        hp.enableAntiLegionella(cfg.acs.antiLegionellaEnabled);
        hp.setAntiLegionellaSchedule(cfg.acs.antiLegionellaDay, cfg.acs.antiLegionellaHour);
        hp.setAntiLegionellaParams(cfg.acs.antiLegionellaSetpoint,
                                   cfg.acs.antiLegionellaMaxDurationMs);

        if (cfg.acs.threeWayValve) {
            Valve* valve = cfg.acs.threeWayValve;

            hp.setThreeWayValveCallback([valve](HeatPumpController::HydraulicTarget t){
                unsigned long now = millis();
                if (t == HeatPumpController::HydraulicTarget::DHW)
                    valve->commandOpen(now);
                else
                    valve->commandClose(now);
            });
        }
    }

    // ----------------------------------------------------
    //   LOOP PRINCIPALE
    // ----------------------------------------------------
    void loop(
        uint32_t now,
        const HeatPumpController::HVACTime& t,
        float* zoneTemps,
        float indoor,
        float outdoor,
        bool windowOpen
    ) {
        const auto& zones = hp.getZoneList();
        if (zoneTemps) {
            for (size_t i = 0; i < zones.size(); i++)
                zones[i]->updateTemperature(zoneTemps[i]);
        }

        hp.updateIndoorTemperature(indoor);
        hp.updateOutdoorTemperature(outdoor);
        hp.setWindowOpen(windowOpen, now);

        hp.handleACS(now, t);
        hp.controlLoop(now);
    }

    HVACConfig& getConfig() { return config; }
    const HVACConfig& getConfig() const { return config; }

private:
    HVACConfig config;
    HeatPumpController hp;
    HeatPumpController::Config defaultCfg;
public:
    HeatPumpController& getHP() { return hp; }
    const HeatPumpController& getHP() const { return hp; }
};

// ============================================================================
// INLINE IMPLEMENTATION
// ============================================================================
// =====================================================
//               STRING HELPERS
// =====================================================
inline const char* modeToString(HeatPumpController::Mode m) {
    switch (m) {
        case HeatPumpController::Mode::OFF:     return "OFF";
        case HeatPumpController::Mode::MANUAL:  return "MANUAL";
        case HeatPumpController::Mode::HEATING: return "HEATING";
        case HeatPumpController::Mode::COOLING: return "COOLING";
        case HeatPumpController::Mode::AUTO:    return "AUTO";
        case HeatPumpController::Mode::DEFROST: return "DEFROST";
    }
    return "UNKNOWN";
}

inline const char* fanSpeedToString(HeatPumpController::FanSpeed v) {
    switch (v) {
        case HeatPumpController::FanSpeed::LOW_SPEED:    return "LOW";
        case HeatPumpController::FanSpeed::MEDIUM_SPEED: return "MEDIUM";
        case HeatPumpController::FanSpeed::HIGH_SPEED:   return "HIGH";
    }
    return "UNKNOWN";
}

// =====================================================
//               CONSTRUCTOR
// =====================================================
inline HeatPumpController::HeatPumpController(Mode m, float sp, const Config& c)
    : mode(m),
      setpoint(sp),
      indoorTemperature(20.0f),
      outdoorTemperature(10.0f),
      compressorActive(false),
      fanSpeed(FanSpeed::LOW_SPEED),
      safetyActive(false),
      lastStateChangeTime(0),
      compressorOnTime(0),
      defrostStartTime(0),
      cfg(c)
{}

inline HeatPumpController::~HeatPumpController() {
    clearZones();
}

inline void HeatPumpController::clearZones() {
    for (ZoneHVAC* zone : zones)
        delete zone;
    zones.clear();
}

inline void HeatPumpController::reconfigure(Mode newMode, float newSetpoint, const Config& newCfg) {
    clearZones();
    mode = newMode;
    setpoint = newSetpoint;
    indoorTemperature = 20.0f;
    outdoorTemperature = 10.0f;
    compressorActive = false;
    fanSpeed = FanSpeed::LOW_SPEED;
    safetyActive = false;
    lastStateChangeTime = 0;
    compressorOnTime = 0;
    defrostStartTime = 0;
    windowOpen = false;
    windowOpenStartTime = 0;
    circulationActive = false;
    lastCirculationChangeTime = 0;
    hydraulicTarget = HydraulicTarget::SPACE_HEATING;
    antiLegionellaStart = 0;
    antiLegionellaActive = false;
    cfg = newCfg;
}

// =====================================================
//               BASIC SETTERS
// =====================================================
inline void HeatPumpController::setMode(Mode m) {
    mode = m;
}

inline void HeatPumpController::setSetpoint(float sp) {
    setpoint = sp;
}

inline void HeatPumpController::updateIndoorTemperature(float t) {
    indoorTemperature = t;
    controlLoop(millis());
}

inline void HeatPumpController::updateOutdoorTemperature(float t) {
    outdoorTemperature = t;
    controlLoop(millis());
}

inline void HeatPumpController::setWindowOpen(bool state, uint32_t now) {
    if (state && !windowOpen)
        windowOpenStartTime = now;
    windowOpen = state;
}

// =====================================================
//               ZONE MANAGEMENT
// =====================================================
inline HeatPumpController::ZoneHVAC* HeatPumpController::createZone(
    const String& name, float sp, int fanCoilId)
{
    zones.emplace_back(new ZoneHVAC(name, sp, fanCoilId, cfg));
    return zones.back();
}

inline void HeatPumpController::updateZone(const String& name, float temperature) {
    for (auto* z : zones) {
        if (z->getName() == name) {
            z->updateTemperature(temperature);
            return;
        }
    }
}

// =====================================================
//               MAIN CONTROL LOOP
// =====================================================
inline void HeatPumpController::controlLoop(uint32_t now) {

    // ---------------------------
    // Outdoor temperature safety
    // ---------------------------
    if (outdoorTemperature < cfg.minOutdoorTemp ||
        outdoorTemperature > cfg.maxOutdoorTemp)
    {
        safetyActive = true;
        forceCompressorOff();
        activateCirculationPump(now);
        return;
    }

    if (safetyActive &&
        outdoorTemperature > cfg.minOutdoorTemp + 1 &&
        outdoorTemperature < cfg.maxOutdoorTemp - 1)
    {
        safetyActive = false;
    }

    // ---------------------------
    // Window open logic
    // ---------------------------
    if (windowOpen) {
        if (now - windowOpenStartTime > cfg.windowOpenTimeoutMs) {
            forceCompressorOff();
            setFanSpeed(FanSpeed::LOW_SPEED);
            activateCirculationPump(now);
            return;
        }
    }

    // ---------------------------
    // OFF mode
    // ---------------------------
    if (mode == Mode::OFF) {
        forceCompressorOff();
        setFanSpeed(FanSpeed::LOW_SPEED);
        deactivateCirculationPump(now);
        return;
    }

    // ---------------------------
    // MANUAL mode
    // ---------------------------
    if (mode == Mode::MANUAL) {
        activateCompressor(now);
        setFanSpeed(FanSpeed::HIGH_SPEED);
        activateCirculationPump(now);
        return;
    }

    // ---------------------------
    // DEFROST
    // ---------------------------
    if (mode != Mode::DEFROST && outdoorTemperature < cfg.defrostThreshold) {
        startDefrost(now);
    }

    if (mode == Mode::DEFROST) {
        handleDefrost(now);
        handleCirculationPump(now);
        return;
    }

    // ---------------------------
    // AUTO mode → evaluate zones
    // ---------------------------
    Mode effectiveMode = mode;

    bool heatReq = false;
    bool coolReq = false;
    evaluateZoneRequests(heatReq, coolReq);

    if (mode == Mode::AUTO) {
        if (heatReq)  effectiveMode = Mode::HEATING;
        if (coolReq)  effectiveMode = Mode::COOLING;
    }

    // ---------------------------
    // Max ON time protection
    // ---------------------------
    if (compressorActive &&
        (now - compressorOnTime > cfg.maxOnTimeMs))
    {
        deactivateCompressor(now);
    }

    // ---------------------------
    // Heating / Cooling logic
    // ---------------------------
    if (effectiveMode == Mode::HEATING)
        heatingControl(now);
    else if (effectiveMode == Mode::COOLING)
        coolingControl(now);

    // ---------------------------
    // Fan speed
    // ---------------------------
    updateFanSpeed(effectiveMode);

    // ---------------------------
    // Fan coils
    // ---------------------------
    updateFanCoils(effectiveMode);

    // ---------------------------
    // Circulation pump
    // ---------------------------
    handleCirculationPump(now);
}

// =====================================================
//               HEATING / COOLING
// =====================================================
inline void HeatPumpController::heatingControl(uint32_t now) {
    if (indoorTemperature < setpoint - cfg.hysteresis)
        activateCompressor(now);
    else if (indoorTemperature > setpoint + cfg.hysteresis)
        deactivateCompressor(now);
}

inline void HeatPumpController::coolingControl(uint32_t now) {
    if (indoorTemperature > setpoint + cfg.hysteresis)
        activateCompressor(now);
    else if (indoorTemperature < setpoint - cfg.hysteresis)
        deactivateCompressor(now);
}

// =====================================================
//               ZONE REQUESTS
// =====================================================
inline void HeatPumpController::evaluateZoneRequests(bool &heatReq, bool &coolReq) {
    heatReq = false;
    coolReq = false;

    for (ZoneHVAC* z : zones) {
        if (z->needsHeating())  heatReq = true;
        if (z->needsCooling())  coolReq = true;
        if (heatReq && coolReq) break;
    }
}

inline void HeatPumpController::updateFanCoils(Mode effectiveMode) {
    for (ZoneHVAC* z : zones) {
        bool state = false;

        if (effectiveMode == Mode::HEATING && z->needsHeating())
            state = true;
        else if (effectiveMode == Mode::COOLING && z->needsCooling())
            state = true;

        if (fanCoilCallback && state != z->previousFanCoilState)
            fanCoilCallback(z->getName(), z->getFanCoilNumber(), state);

        z->previousFanCoilState = state;
    }
}

// =====================================================
//               FAN SPEED
// =====================================================
inline void HeatPumpController::updateFanSpeed(Mode effectiveMode) {
    float diff = 0.0f;

    if (effectiveMode == Mode::HEATING)
        diff = setpoint - indoorTemperature;
    else if (effectiveMode == Mode::COOLING)
        diff = indoorTemperature - setpoint;

    FanSpeed newSpeed = fanSpeed;

    if (diff < cfg.diffLow - cfg.fanHysteresis)
        newSpeed = FanSpeed::LOW_SPEED;
    else if (diff < cfg.diffMed - cfg.fanHysteresis)
        newSpeed = FanSpeed::MEDIUM_SPEED;
    else if (diff > cfg.diffMed + cfg.fanHysteresis)
        newSpeed = FanSpeed::HIGH_SPEED;

    setFanSpeed(newSpeed);
}

inline void HeatPumpController::setFanSpeed(FanSpeed v) {
    if (fanSpeed != v)
        fanSpeed = v;
}

// =====================================================
//               COMPRESSOR
// =====================================================
inline bool HeatPumpController::minimumDelayElapsed(uint32_t now) const {
    return (now - lastStateChangeTime) > cfg.minSwitchDelayMs;
}

inline bool HeatPumpController::canTurnOn(uint32_t now) const {
    return (now - lastStateChangeTime) > cfg.minOffTimeMs;
}

inline void HeatPumpController::activateCompressor(uint32_t now) {
    if (!compressorActive && minimumDelayElapsed(now) && canTurnOn(now)) {
        compressorActive = true;
        lastStateChangeTime = now;
        compressorOnTime = now;
        if (compressorCallback) compressorCallback(true);
    }
}

inline void HeatPumpController::deactivateCompressor(uint32_t now) {
    if (compressorActive && minimumDelayElapsed(now)) {
        compressorActive = false;
        lastStateChangeTime = now;
        if (compressorCallback) compressorCallback(false);
    }
}

inline void HeatPumpController::forceCompressorOff() {
    if (compressorActive) {
        compressorActive = false;
        if (compressorCallback) compressorCallback(false);
    }
}

// =====================================================
//               DEFROST
// =====================================================
inline void HeatPumpController::startDefrost(uint32_t now) {
    mode = Mode::DEFROST;
    defrostStartTime = now;
    forceCompressorOff();
    setFanSpeed(FanSpeed::MEDIUM_SPEED);
    activateCirculationPump(now);
}

inline void HeatPumpController::handleDefrost(uint32_t now) {
    if (now - defrostStartTime > cfg.defrostDurationMs) {
        mode = Mode::AUTO;
        return;
    }
    forceCompressorOff();
    setFanSpeed(FanSpeed::MEDIUM_SPEED);
    activateCirculationPump(now);
}

// =====================================================
//               CIRCULATION PUMP
// =====================================================
inline void HeatPumpController::handleCirculationPump(uint32_t now) {

    if (compressorActive) {
        activateCirculationPump(now);
        return;
    }

    if (!compressorActive &&
        now - lastStateChangeTime < cfg.postCirculationMs)
    {
        activateCirculationPump(now);
        return;
    }

    deactivateCirculationPump(now);
}

inline void HeatPumpController::activateCirculationPump(uint32_t now) {
    if (!circulationActive &&
        now - lastCirculationChangeTime > cfg.minCirculationCycleMs)
    {
        circulationActive = true;
        lastCirculationChangeTime = now;
        if (circulationCallback) circulationCallback(true);
    }
}

inline void HeatPumpController::deactivateCirculationPump(uint32_t now) {
    if (circulationActive &&
        now - lastCirculationChangeTime > cfg.minCirculationCycleMs)
    {
        circulationActive = false;
        lastCirculationChangeTime = now;
        if (circulationCallback) circulationCallback(false);
    }
}

// =====================================================
//               ACS LOGIC
// =====================================================
inline void HeatPumpController::handleACS(uint32_t now, const HVACTime& t) {

    float dhwTemp = readDhwTemp ? readDhwTemp() : 0.0f;

    // Anti-legionella first
    if (antiLegionellaEnabled)
        handleAntiLegionella(now, t, dhwTemp);

    // Normal DHW
    if (!antiLegionellaActive)
        handleNormalDhw(now, dhwTemp);
}

inline void HeatPumpController::handleNormalDhw(uint32_t now, float dhwTemp) {

    bool needDhw = (dhwTemp < dhwSetpoint - 2.0f);

    if (needDhw) {
        selectHydraulicTarget(HydraulicTarget::DHW);
        setMode(Mode::HEATING);

        if (acsPriority) {
            // eventuale logica per bloccare zone
        }
    } else {
        selectHydraulicTarget(HydraulicTarget::SPACE_HEATING);
    }
}

inline void HeatPumpController::handleAntiLegionella(
    uint32_t now, const HVACTime& t, float dhwTemp)
{
    if (!antiLegionellaActive) {
        bool rightDay  = (t.dayOfWeek == antiLegionellaDay);
        bool rightHour = (t.hour == antiLegionellaHour);
        bool rightMin  = (t.minute == 0);

        if (rightDay && rightHour && rightMin) {
            antiLegionellaActive = true;
            antiLegionellaStart = now;
        }
    }

    if (antiLegionellaActive) {

        selectHydraulicTarget(HydraulicTarget::DHW);
        setMode(Mode::HEATING);

        if (dhwTemp >= antiLegionellaSetpoint ||
            (now - antiLegionellaStart) > antiLegionellaMaxDurationMs)
        {
            antiLegionellaActive = false;
            selectHydraulicTarget(HydraulicTarget::SPACE_HEATING);
        }
    }
}

// =====================================================
//               GETTERS
// =====================================================
inline bool HeatPumpController::isCompressorActive() const { return compressorActive; }
inline HeatPumpController::FanSpeed HeatPumpController::getFanSpeed() const { return fanSpeed; }
inline HeatPumpController::Mode HeatPumpController::getMode() const { return mode; }
inline float HeatPumpController::getSetpoint() const { return setpoint; }
inline float HeatPumpController::getIndoorTemperature() const { return indoorTemperature; }
inline float HeatPumpController::getOutdoorTemperature() const { return outdoorTemperature; }

// =====================================================
//               DIAGNOSTIC
// =====================================================
inline void HeatPumpController::Diagnostic::Report(const HeatPumpController& hp) {

    Serial.println("\n===== HVAC DIAGNOSTIC =====");

    Serial.print("Mode: ");
    Serial.println(modeToString(hp.getMode()));

    Serial.print("Indoor Temp: ");
    Serial.print(hp.getIndoorTemperature());
    Serial.println(" °C");

    Serial.print("Outdoor Temp: ");
    Serial.print(hp.getOutdoorTemperature());
    Serial.println(" °C");

    Serial.print("Setpoint: ");
    Serial.print(hp.getSetpoint());
    Serial.println(" °C");

    Serial.print("Compressor: ");
    Serial.println(hp.isCompressorActive() ? "ON" : "OFF");

    Serial.print("Fan: ");
    Serial.println(fanSpeedToString(hp.getFanSpeed()));

    Serial.print("Hydraulic Target: ");
    Serial.println(
        hp.getHydraulicTarget() == HeatPumpController::HydraulicTarget::DHW ?
        "DHW" : "SPACE_HEATING"
    );

    Serial.println("\nZones:");
    for (auto* z : hp.getZoneList()) {
        Serial.print(" - ");
        Serial.print(z->getName());
        Serial.print(" | T=");
        Serial.print(z->getTemperature());
        Serial.print("°C | H=");
        Serial.print(z->getHumidity());
        Serial.print("% | SP=");
        Serial.print(z->getSetpoint());
        Serial.print("°C | ");

        if (z->needsHeating())      Serial.print("HEAT");
        else if (z->needsCooling()) Serial.print("COOL");
        else                        Serial.print("NONE");

        Serial.print(" | FanCoil=");
        Serial.println(z->previousFanCoilState ? "ON" : "OFF");
    }

    Serial.println("===== END HVAC DIAGNOSTIC =====\n");
}

#endif
