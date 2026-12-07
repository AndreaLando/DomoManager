#pragma once

// ============================================================================
// DOMOMANAGER - PLATFORM RS485 BACKEND AND NODE PROTOCOL
// ============================================================================
//
// Supported configurations:
//
//   Arduino Opta with RS485
//       Backend: ArduinoRS485
//       Physical pins and direction control managed by the board/library.
//
//   Waveshare ESP32-S3-POE-ETH-8DI-8RO
//       Backend: HardwareSerial UART1
//       TX: GPIO17
//       RX: GPIO18
//
//   Waveshare ESP32-S3-ETH
//       No onboard RS485 backend in the current DomoManager profile.
//
// The application protocol is platform-independent and exposed as:
//
//       DMPlatform::RS485::Node
//
// DMOPTARS485Node.hpp is obsolete and must be removed from the project.
// ============================================================================

#include <Arduino.h>
#include <cstring>

#include "DMPlatform.hpp"

#define LOG_LEVEL LogLevel::INFO
#include "DMLogger.hpp"

#if defined(ARDUINO_ARCH_MBED)
    #include <ArduinoRS485.h>
#elif defined(ARDUINO_ARCH_ESP32)
    #include <HardwareSerial.h>
#else
    #error "Unsupported DomoManager platform for RS485"
#endif

namespace DMPlatform
{
namespace RS485
{

// ============================================================================
// BOARD BACKEND
// ============================================================================

inline bool IsAvailable()
{
#if defined(ARDUINO_ARCH_MBED)
    // DomoManager assumes an Opta variant equipped with RS485.
    return true;
#elif defined(ARDUINO_ARCH_ESP32)
    return
        DM_BOARD ==
        DM_BOARD_ESP32_S3_POE_ETH_8DI_8RO;
#endif
}

#if defined(ARDUINO_ARCH_ESP32)

static constexpr int TX_PIN = 17;
static constexpr int RX_PIN = 18;

inline HardwareSerial& Port()
{
    static HardwareSerial port(1);
    return port;
}

#endif

inline bool Begin(
    unsigned long baud)
{
    if (!IsAvailable() || baud == 0)
        return false;

#if defined(ARDUINO_ARCH_MBED)
    ::RS485.begin(baud);
    return true;
#elif defined(ARDUINO_ARCH_ESP32)
    Port().begin(
        baud,
        SERIAL_8N1,
        RX_PIN,
        TX_PIN
    );
    return true;
#endif
}

inline int Available()
{
    if (!IsAvailable())
        return 0;

#if defined(ARDUINO_ARCH_MBED)
    return ::RS485.available();
#elif defined(ARDUINO_ARCH_ESP32)
    return Port().available();
#endif
}

inline int Read()
{
    if (!IsAvailable())
        return -1;

#if defined(ARDUINO_ARCH_MBED)
    return ::RS485.read();
#elif defined(ARDUINO_ARCH_ESP32)
    return Port().read();
#endif
}

inline void BeginTransmission()
{
#if defined(ARDUINO_ARCH_MBED)
    ::RS485.beginTransmission();
#endif
}

inline void EndTransmission()
{
#if defined(ARDUINO_ARCH_MBED)
    ::RS485.endTransmission();
#elif defined(ARDUINO_ARCH_ESP32)
    Port().flush();
#endif
}

inline size_t Write(
    uint8_t value)
{
    if (!IsAvailable())
        return 0;

#if defined(ARDUINO_ARCH_MBED)
    return ::RS485.write(value);
#elif defined(ARDUINO_ARCH_ESP32)
    return Port().write(value);
#endif
}

inline size_t Write(
    const uint8_t* data,
    size_t length)
{
    if (!IsAvailable() || (!data && length > 0))
        return 0;

#if defined(ARDUINO_ARCH_MBED)
    return ::RS485.write(data, length);
#elif defined(ARDUINO_ARCH_ESP32)
    return Port().write(data, length);
#endif
}

// ============================================================================
// PLATFORM-INDEPENDENT RS485 NODE PROTOCOL
// ============================================================================

class Node
{
public:
    using PacketCallback =
        void (*)(
            uint8_t type,
            uint8_t* payload,
            uint8_t length);

    using ErrorCallback =
        void (*)(uint8_t code);

    using TimeoutCallback =
        void (*)();

    enum ErrorCode : uint8_t
    {
        ERROR_CHECKSUM = 1,
        ERROR_INVALID_LENGTH = 2,
        ERROR_PAYLOAD_TOO_LARGE = 3,
        ERROR_NOT_AVAILABLE = 4,
        ERROR_WRITE_FAILED = 5
    };

    static constexpr uint8_t START_BYTE = 0x7E;
    static constexpr uint8_t ACK_TYPE = 0xFE;
    static constexpr uint8_t NACK_TYPE = 0xFF;
    static constexpr uint8_t MAX_PAYLOAD_SIZE = 64;

    explicit Node(
        bool master = false)
        : isMaster(master)
    {
    }

    bool begin(
        unsigned long baud = 9600)
    {
        resetReceiver();
        awaitingAck = false;
        retryCount = 0;

        if (!RS485::Begin(baud))
        {
            notifyError(ERROR_NOT_AVAILABLE);
            return false;
        }

        lastSendTime = millis();
        return true;
    }

    void onPacket(PacketCallback callback)
    {
        packetCallback = callback;
    }

    void onError(ErrorCallback callback)
    {
        errorCallback = callback;
    }

    void onTimeout(TimeoutCallback callback)
    {
        timeoutCallback = callback;
    }

    bool sendPacket(
        uint8_t packetType,
        const uint8_t* packetPayload,
        uint8_t payloadLength,
        bool requireAck = false)
    {
        if (payloadLength > MAX_PAYLOAD_SIZE)
        {
            notifyError(ERROR_PAYLOAD_TOO_LARGE);
            return false;
        }

        if (!packetPayload && payloadLength > 0)
        {
            notifyError(ERROR_INVALID_LENGTH);
            return false;
        }

        if (!transmitFrame(
                packetType,
                packetPayload,
                payloadLength))
        {
            return false;
        }

        if (requireAck)
        {
            awaitingAck = true;
            retryCount = 0;
            lastSendTime = millis();
            lastTypeSent = packetType;
            lastPayloadLen = payloadLength;

            if (payloadLength > 0)
            {
                std::memcpy(
                    lastPayload,
                    packetPayload,
                    payloadLength
                );
            }
        }

        return true;
    }

    void poll()
    {
        handleRxStateMachine();
        handleAckTimeout();
    }

    bool isMaster;

    bool isAwaitingAck() const
    {
        return awaitingAck;
    }

    uint8_t getRetryCount() const
    {
        return retryCount;
    }

    unsigned long getLastSendTime() const
    {
        return millis() - lastSendTime;
    }

private:
    enum class State : uint8_t
    {
        WAIT_START,
        WAIT_LEN,
        WAIT_TYPE,
        WAIT_PAYLOAD,
        WAIT_CHKSUM
    };

    State state =
        State::WAIT_START;

    uint8_t packetLen = 0;
    uint8_t type = 0;
    uint8_t payload[MAX_PAYLOAD_SIZE] = {};
    uint8_t index = 0;
    uint8_t checksum = 0;

    PacketCallback packetCallback = nullptr;
    ErrorCallback errorCallback = nullptr;
    TimeoutCallback timeoutCallback = nullptr;

    bool awaitingAck = false;
    uint8_t retryCount = 0;

    static constexpr uint8_t MAX_RETRIES = 3;
    static constexpr unsigned long ACK_TIMEOUT_MS = 300;

    unsigned long lastSendTime = 0;
    uint8_t lastTypeSent = 0;
    uint8_t lastPayload[MAX_PAYLOAD_SIZE] = {};
    uint8_t lastPayloadLen = 0;

    void notifyError(
        uint8_t code)
    {
        if (errorCallback)
            errorCallback(code);
    }

    void resetReceiver()
    {
        state = State::WAIT_START;
        packetLen = 0;
        type = 0;
        index = 0;
        checksum = 0;
    }

    bool transmitFrame(
        uint8_t packetType,
        const uint8_t* packetPayload,
        uint8_t payloadLength)
    {
        if (!RS485::IsAvailable())
        {
            notifyError(ERROR_NOT_AVAILABLE);
            return false;
        }

        const uint8_t totalLength =
            static_cast<uint8_t>(1U + payloadLength);

        uint8_t frameChecksum =
            static_cast<uint8_t>(totalLength ^ packetType);

        for (uint8_t i = 0;
             i < payloadLength;
             ++i)
        {
            frameChecksum ^= packetPayload[i];
        }

        RS485::BeginTransmission();

        bool success =
            RS485::Write(START_BYTE) == 1 &&
            RS485::Write(totalLength) == 1 &&
            RS485::Write(packetType) == 1;

        if (success && payloadLength > 0)
        {
            success =
                RS485::Write(
                    packetPayload,
                    payloadLength
                ) == payloadLength;
        }

        if (success)
        {
            success =
                RS485::Write(frameChecksum) == 1;
        }

        RS485::EndTransmission();

        if (!success)
            notifyError(ERROR_WRITE_FAILED);

        return success;
    }

    void handleRxStateMachine()
    {
        while (RS485::Available() > 0)
        {
            const int value =
                RS485::Read();

            if (value < 0)
                break;

            const uint8_t received =
                static_cast<uint8_t>(value);

            switch (state)
            {
                case State::WAIT_START:
                    if (received == START_BYTE)
                        state = State::WAIT_LEN;
                    break;

                case State::WAIT_LEN:
                    if (received == 0 ||
                        received > MAX_PAYLOAD_SIZE + 1U)
                    {
                        notifyError(ERROR_INVALID_LENGTH);
                        resetReceiver();
                        break;
                    }

                    packetLen = received;
                    index = 0;
                    checksum = received;
                    state = State::WAIT_TYPE;
                    break;

                case State::WAIT_TYPE:
                    type = received;
                    checksum ^= received;
                    state =
                        packetLen == 1
                            ? State::WAIT_CHKSUM
                            : State::WAIT_PAYLOAD;
                    break;

                case State::WAIT_PAYLOAD:
                    if (index >= MAX_PAYLOAD_SIZE)
                    {
                        notifyError(ERROR_PAYLOAD_TOO_LARGE);
                        resetReceiver();
                        break;
                    }

                    payload[index++] = received;
                    checksum ^= received;

                    if (index >= packetLen - 1U)
                        state = State::WAIT_CHKSUM;
                    break;

                case State::WAIT_CHKSUM:
                    if (checksum == received)
                    {
                        processPacket(
                            type,
                            payload,
                            static_cast<uint8_t>(packetLen - 1U)
                        );
                    }
                    else
                    {
                        notifyError(ERROR_CHECKSUM);
                    }

                    resetReceiver();
                    return;
            }
        }
    }

    void processPacket(
        uint8_t packetType,
        uint8_t* packetPayload,
        uint8_t payloadLength)
    {
        if (packetType == ACK_TYPE)
        {
            awaitingAck = false;
            retryCount = 0;
            return;
        }

        if (packetType == NACK_TYPE)
        {
            retrySend();
            return;
        }

        if ((packetType & 0x80U) != 0)
            sendAck();

        if (packetCallback)
        {
            packetCallback(
                packetType,
                packetPayload,
                payloadLength
            );
        }
    }

    void sendAck()
    {
        sendPacket(
            ACK_TYPE,
            nullptr,
            0,
            false
        );
    }

    void handleAckTimeout()
    {
        if (!awaitingAck)
            return;

        if (millis() - lastSendTime <= ACK_TIMEOUT_MS)
            return;

        if (retryCount < MAX_RETRIES)
        {
            retrySend();
            return;
        }

        awaitingAck = false;

        if (timeoutCallback)
            timeoutCallback();
    }

    void retrySend()
    {
        if (!awaitingAck ||
            retryCount >= MAX_RETRIES)
        {
            return;
        }

        ++retryCount;
        lastSendTime = millis();

        if (!transmitFrame(
                lastTypeSent,
                lastPayload,
                lastPayloadLen))
        {
            awaitingAck = false;
        }
    }
};

} // namespace RS485
} // namespace DMPlatform
