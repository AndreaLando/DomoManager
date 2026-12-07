#ifndef DMHOTSTANDBY_HPP
#define DMHOTSTANDBY_HPP
#pragma once

/* ============================================================================
   DOMOMANAGER - HOT STANDBY MANAGER
   ============================================================================
   Failover attivo/passivo multipiattaforma basato su:

       DMPlatform::RS485::Node

   Il manager non dipende direttamente da ArduinoRS485, HardwareSerial,
   Arduino Opta o ESP32. Il trasporto fisico è responsabilità esclusiva di
   DMPlatformRS485.hpp.

   Protocollo:
       0x01 HEARTBEAT
       0x02 STATE_SYNC
       0x03 PROCESS_DATA
       0x04 TIMESTAMP_SYNC

   L'heartbeat contiene un byte di ruolo:
       bit 0 = nodo master
       bit 1 = nodo configurato come master preferito
   ============================================================================ */

#include <Arduino.h>
#include <cstring>
#include <stdint.h>

#include "DMPlatformRS485.hpp"
#include "DMRtc.hpp"

#define LOG_LEVEL LogLevel::INFO
#include "DMLogger.hpp"

class DMHotStandbyManager
{
public:
    using RoleCallback = void (*)();
    using PeerCallback = void (*)();
    using StateSyncCallback =
        void (*)(const uint8_t* data, uint8_t length);
    using ProcessDataCallback =
        void (*)(const uint8_t* data, uint8_t length);
    using TimestampCallback =
        void (*)(uint32_t epoch);

    static constexpr uint8_t PACKET_HEARTBEAT = 0x01;
    static constexpr uint8_t PACKET_STATE_SYNC = 0x02;
    static constexpr uint8_t PACKET_PROCESS_DATA = 0x03;
    static constexpr uint8_t PACKET_TIMESTAMP_SYNC = 0x04;

    static constexpr uint8_t MAX_STATE_DATA_SIZE = 32;
    static constexpr uint8_t MAX_PROCESS_DATA_SIZE = 32;

    explicit DMHotStandbyManager(
        bool startAsMaster,
        DMRtc* rtc)
        : node(startAsMaster),
          rtc(rtc),
          isMaster(startAsMaster),
          preferredMaster(startAsMaster)
    {
    }

    DMHotStandbyManager(
        const DMHotStandbyManager&) = delete;

    DMHotStandbyManager& operator=(
        const DMHotStandbyManager&) = delete;

    bool begin(
        unsigned long baud = 9600)
    {
        if (instance && instance != this)
        {
            LOG_EF(
                "HotStandby",
                "Esiste gia un'istanza attiva"
            );
            return false;
        }

        instance = this;

        node.onPacket(onPacketStatic);
        node.onTimeout(onTimeoutStatic);
        node.onError(onErrorStatic);

        if (!node.begin(baud))
        {
            LOG_EF(
                "HotStandby",
                "Inizializzazione RS485 fallita"
            );
            instance = nullptr;
            return false;
        }

        const unsigned long now = millis();

        lastHeartbeat = now;
        lastPeerHeartbeat = now;
        lastStateSync = now;
        lastProcessDataSync = now;
        lastTimestampSync = now;

        peerAlive = false;
        peerMaster = false;
        peerPreferredMaster = false;
        initialized = true;

        LOG_IF(
            "HotStandby",
            "Manager avviato: master=%d preferred=%d",
            isMaster,
            preferredMaster
        );

        return true;
    }

    void poll()
    {
        if (!initialized)
            return;

        node.poll();

        const unsigned long now = millis();

        handlePeerStatus(now);
        handleFailover(now);
        handleFailback(now);
        handleHeartbeat(now);
        handleStateSync(now);
        handleProcessData(now);
        handleTimestampSync(now);
    }

    void onBecomeMaster(RoleCallback callback)
    {
        cbBecomeMaster = callback;
    }

    void onBecomeSlave(RoleCallback callback)
    {
        cbBecomeSlave = callback;
    }

    void onPeerAlive(PeerCallback callback)
    {
        cbPeerAlive = callback;
    }

    void onPeerLost(PeerCallback callback)
    {
        cbPeerLost = callback;
    }

    void onStateSync(StateSyncCallback callback)
    {
        cbStateSync = callback;
    }

    void onProcessData(ProcessDataCallback callback)
    {
        cbProcessData = callback;
    }

    void onTimestampSync(TimestampCallback callback)
    {
        cbTimestampSync = callback;
    }

    bool updateStateData(
        const uint8_t* data,
        uint8_t length)
    {
        return copyData(
            stateData,
            MAX_STATE_DATA_SIZE,
            stateDataLen,
            data,
            length
        );
    }

    bool updateProcessData(
        const uint8_t* data,
        uint8_t length)
    {
        return copyData(
            processData,
            MAX_PROCESS_DATA_SIZE,
            processDataLen,
            data,
            length
        );
    }

    bool getIsMaster() const
    {
        return isMaster;
    }

    bool isPreferredMaster() const
    {
        return preferredMaster;
    }

    bool isPeerAlive() const
    {
        return peerAlive;
    }

    bool isPeerMaster() const
    {
        return peerMaster;
    }

    bool isPeerPreferredMaster() const
    {
        return peerPreferredMaster;
    }

    unsigned long getLastHeartbeat() const
    {
        return millis() - lastHeartbeat;
    }

    unsigned long getLastPeerHeartbeat() const
    {
        return millis() - lastPeerHeartbeat;
    }

    unsigned long getHeartbeatTimeout() const
    {
        return heartbeatTimeout;
    }

    unsigned long getLastStateSync() const
    {
        return millis() - lastStateSync;
    }

    unsigned long getStateSyncInterval() const
    {
        return stateSyncInterval;
    }

    uint8_t getStateDataLen() const
    {
        return stateDataLen;
    }

    unsigned long getLastProcessDataSync() const
    {
        return millis() - lastProcessDataSync;
    }

    unsigned long getProcessDataInterval() const
    {
        return processDataInterval;
    }

    uint8_t getProcessDataLen() const
    {
        return processDataLen;
    }

    unsigned long getLastTimestampSync() const
    {
        return millis() - lastTimestampSync;
    }

    unsigned long getTimestampSyncInterval() const
    {
        return timestampInterval;
    }

    DMPlatform::RS485::Node& getNode()
    {
        return node;
    }

    const DMPlatform::RS485::Node& getNode() const
    {
        return node;
    }

    static void ReportStatus()
    {
        if (!instance)
            return;

        const DMHotStandbyManager& manager =
            *instance;

        Serial.println("\n===== HOT-STANDBY STATUS =====");
        Serial.print("Role: ");
        Serial.println(
            manager.isMaster ? "MASTER" : "SLAVE"
        );
        Serial.print("Preferred master: ");
        Serial.println(
            manager.preferredMaster ? "YES" : "NO"
        );
        Serial.print("Peer alive: ");
        Serial.println(
            manager.peerAlive ? "YES" : "NO"
        );
        Serial.print("Peer role: ");
        Serial.println(
            manager.peerMaster ? "MASTER" : "SLAVE"
        );
        Serial.print("Last heartbeat sent: ");
        Serial.print(manager.getLastHeartbeat());
        Serial.println(" ms ago");
        Serial.print("Last peer heartbeat: ");
        Serial.print(manager.getLastPeerHeartbeat());
        Serial.println(" ms ago");
    }

    static void ReportStateSync()
    {
        if (!instance)
            return;

        Serial.println("\n===== HOT-STANDBY STATE SYNC =====");
        Serial.print("Last StateSync sent: ");
        Serial.print(instance->getLastStateSync());
        Serial.println(" ms ago");
        Serial.print("StateSync size: ");
        Serial.print(instance->stateDataLen);
        Serial.println(" bytes");
    }

    static void ReportProcessData()
    {
        if (!instance)
            return;

        Serial.println("\n===== HOT-STANDBY PROCESS DATA =====");
        Serial.print("Last ProcessData sent: ");
        Serial.print(instance->getLastProcessDataSync());
        Serial.println(" ms ago");
        Serial.print("ProcessData size: ");
        Serial.print(instance->processDataLen);
        Serial.println(" bytes");
    }

    static void ReportTimestampSync()
    {
        if (!instance)
            return;

        Serial.println("\n===== HOT-STANDBY TIMESTAMP SYNC =====");
        Serial.print("Last TimestampSync: ");
        Serial.print(instance->getLastTimestampSync());
        Serial.println(" ms ago");
        Serial.print("DMRtc configured: ");
        Serial.println(
            instance->rtc ? "YES" : "NO"
        );
    }

    static void ReportRS485()
    {
        if (!instance)
            return;

        Serial.println("\n===== HOT-STANDBY RS485 =====");
        Serial.print("Available: ");
        Serial.println(
            DMPlatform::RS485::IsAvailable()
                ? "YES"
                : "NO"
        );
        Serial.print("Awaiting ACK: ");
        Serial.println(
            instance->node.isAwaitingAck()
                ? "YES"
                : "NO"
        );
        Serial.print("Retry count: ");
        Serial.println(instance->node.getRetryCount());
        Serial.print("Last send time: ");
        Serial.print(instance->node.getLastSendTime());
        Serial.println(" ms ago");
    }

    static void FullReport()
    {
        ReportStatus();
        ReportStateSync();
        ReportProcessData();
        ReportTimestampSync();
        ReportRS485();
    }

private:
    static constexpr uint16_t heartbeatInterval = 500;
    static constexpr uint16_t heartbeatTimeout = 1500;
    static constexpr uint16_t stateSyncInterval = 300;
    static constexpr uint16_t processDataInterval = 200;
    static constexpr uint16_t timestampInterval = 1000;

    static constexpr uint8_t HEARTBEAT_MASTER = 0x01;
    static constexpr uint8_t HEARTBEAT_PREFERRED_MASTER = 0x02;

    DMPlatform::RS485::Node node;
    DMRtc* rtc = nullptr;

    bool isMaster = false;
    bool preferredMaster = false;
    bool initialized = false;

    bool peerAlive = false;
    bool peerMaster = false;
    bool peerPreferredMaster = false;

    unsigned long lastHeartbeat = 0;
    unsigned long lastPeerHeartbeat = 0;
    unsigned long lastStateSync = 0;
    unsigned long lastProcessDataSync = 0;
    unsigned long lastTimestampSync = 0;

    uint8_t stateData[MAX_STATE_DATA_SIZE] = {};
    uint8_t stateDataLen = 0;

    uint8_t processData[MAX_PROCESS_DATA_SIZE] = {};
    uint8_t processDataLen = 0;

    RoleCallback cbBecomeMaster = nullptr;
    RoleCallback cbBecomeSlave = nullptr;
    PeerCallback cbPeerAlive = nullptr;
    PeerCallback cbPeerLost = nullptr;
    StateSyncCallback cbStateSync = nullptr;
    ProcessDataCallback cbProcessData = nullptr;
    TimestampCallback cbTimestampSync = nullptr;

    inline static DMHotStandbyManager* instance = nullptr;

    static void onPacketStatic(
        uint8_t type,
        uint8_t* payload,
        uint8_t length)
    {
        if (instance)
            instance->onPacket(type, payload, length);
    }

    static void onTimeoutStatic()
    {
        if (instance)
            instance->onTimeout();
    }

    static void onErrorStatic(
        uint8_t code)
    {
        if (instance)
            instance->onError(code);
    }

    static bool copyData(
        uint8_t* destination,
        uint8_t capacity,
        uint8_t& destinationLength,
        const uint8_t* source,
        uint8_t sourceLength)
    {
        if (!destination ||
            sourceLength > capacity ||
            (!source && sourceLength > 0))
        {
            return false;
        }

        if (sourceLength > 0)
        {
            std::memcpy(
                destination,
                source,
                sourceLength
            );
        }

        destinationLength = sourceLength;
        return true;
    }

    void onPacket(
        uint8_t type,
        uint8_t* payload,
        uint8_t length)
    {
        switch (type)
        {
            case PACKET_HEARTBEAT:
                handleHeartbeatPacket(payload, length);
                break;

            case PACKET_STATE_SYNC:
                if (cbStateSync)
                    cbStateSync(payload, length);
                break;

            case PACKET_PROCESS_DATA:
                if (cbProcessData)
                    cbProcessData(payload, length);
                break;

            case PACKET_TIMESTAMP_SYNC:
                handleTimestampPacket(payload, length);
                break;

            default:
                LOG_WF(
                    "HotStandby",
                    "Tipo pacchetto sconosciuto: 0x%02X",
                    type
                );
                break;
        }
    }

    void onTimeout()
    {
        LOG_WF(
            "HotStandby",
            "Timeout RS485"
        );
    }

    void onError(
        uint8_t code)
    {
        LOG_WF(
            "HotStandby",
            "Errore RS485: code=%u",
            static_cast<unsigned>(code)
        );
    }

    void handleHeartbeatPacket(
        const uint8_t* payload,
        uint8_t length)
    {
        if (!payload || length != 1)
            return;

        const bool wasAlive = peerAlive;

        const uint8_t flags = payload[0];

        peerMaster =
            (flags & HEARTBEAT_MASTER) != 0;

        peerPreferredMaster =
            (flags & HEARTBEAT_PREFERRED_MASTER) != 0;

        lastPeerHeartbeat = millis();
        peerAlive = true;

        if (!wasAlive && cbPeerAlive)
            cbPeerAlive();
    }

    void handlePeerStatus(
        unsigned long now)
    {
        if (!peerAlive)
            return;

        if (now - lastPeerHeartbeat <= heartbeatTimeout)
            return;

        peerAlive = false;
        peerMaster = false;
        peerPreferredMaster = false;

        if (cbPeerLost)
            cbPeerLost();
    }

    void handleHeartbeat(
        unsigned long now)
    {
        if (now - lastHeartbeat < heartbeatInterval)
            return;

        uint8_t flags = 0;

        if (isMaster)
            flags |= HEARTBEAT_MASTER;

        if (preferredMaster)
            flags |= HEARTBEAT_PREFERRED_MASTER;

        if (node.sendPacket(
                PACKET_HEARTBEAT,
                &flags,
                1,
                false))
        {
            lastHeartbeat = now;
        }
    }

    void handleFailover(
        unsigned long now)
    {
        if (isMaster)
            return;

        if (peerAlive &&
            now - lastPeerHeartbeat <= heartbeatTimeout)
        {
            return;
        }

        becomeMaster();
    }

    void handleFailback(
        unsigned long now)
    {
        if (!isMaster || preferredMaster)
            return;

        if (!peerAlive ||
            now - lastPeerHeartbeat > heartbeatTimeout)
        {
            return;
        }

        if (peerMaster && peerPreferredMaster)
            becomeSlave();
    }

    void handleStateSync(
        unsigned long now)
    {
        if (!isMaster ||
            now - lastStateSync < stateSyncInterval)
        {
            return;
        }

        if (node.sendPacket(
                PACKET_STATE_SYNC,
                stateData,
                stateDataLen,
                false))
        {
            lastStateSync = now;
        }
    }

    void handleProcessData(
        unsigned long now)
    {
        if (!isMaster ||
            now - lastProcessDataSync < processDataInterval)
        {
            return;
        }

        if (node.sendPacket(
                PACKET_PROCESS_DATA,
                processData,
                processDataLen,
                false))
        {
            lastProcessDataSync = now;
        }
    }

    void handleTimestampSync(
        unsigned long now)
    {
        if (!isMaster ||
            !rtc ||
            now - lastTimestampSync < timestampInterval)
        {
            return;
        }

        const uint32_t epoch =
            static_cast<uint32_t>(
                rtc->getEpoch()
            );

        const uint8_t buffer[4] =
        {
            static_cast<uint8_t>(epoch & 0xFFU),
            static_cast<uint8_t>((epoch >> 8) & 0xFFU),
            static_cast<uint8_t>((epoch >> 16) & 0xFFU),
            static_cast<uint8_t>((epoch >> 24) & 0xFFU)
        };

        if (node.sendPacket(
                PACKET_TIMESTAMP_SYNC,
                buffer,
                sizeof(buffer),
                false))
        {
            lastTimestampSync = now;
        }
    }

    void handleTimestampPacket(
        const uint8_t* payload,
        uint8_t length)
    {
        if (!rtc ||
            !payload ||
            length != 4)
        {
            return;
        }

        const uint32_t masterEpoch =
            static_cast<uint32_t>(payload[0]) |
            (static_cast<uint32_t>(payload[1]) << 8) |
            (static_cast<uint32_t>(payload[2]) << 16) |
            (static_cast<uint32_t>(payload[3]) << 24);

        rtc->applyEpoch(static_cast<time_t>(masterEpoch));

        if (cbTimestampSync)
            cbTimestampSync(masterEpoch);
    }

    void becomeMaster()
    {
        if (isMaster)
            return;

        isMaster = true;
        node.isMaster = true;

        LOG_WF(
            "HotStandby",
            "Cambio ruolo: MASTER"
        );

        if (cbBecomeMaster)
            cbBecomeMaster();
    }

    void becomeSlave()
    {
        if (!isMaster)
            return;

        isMaster = false;
        node.isMaster = false;

        LOG_IF(
            "HotStandby",
            "Cambio ruolo: SLAVE"
        );

        if (cbBecomeSlave)
            cbBecomeSlave();
    }
};

#endif // DMHOTSTANDBY_HPP
