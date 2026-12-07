#ifndef DMTransports_HPP
#define DMTransports_HPP

#pragma once

/* ============================================================================
   SVILUPPATORE
   ============================================================================

   Nome:            Andrea Lando
   Contatto:        mail@domo-manager.it
  
   Versione modulo: 1.0.0
   Ultima modifica: 2026‑08‑24
   Note:
                    • Nessuna

   ============================================================================ */

#include <Arduino.h>
#include <functional>
#include <utility>
#include <String>

#include "DMEthernet.hpp"
#include "DMNetwork.hpp"

#define LOG_LEVEL LogLevel::INFO
#include "DMLogger.hpp"


// ============================================================
//  TRANSPORT INTERFACE
// ============================================================
class ICommandTransport {
public:
    using ResponseCallback = std::function<void(const String&)>;

    virtual ~ICommandTransport() {}
    virtual bool begin() = 0;
    virtual bool send(const String& payload) = 0;
    virtual bool request(const String& payload, ResponseCallback cb, unsigned long timeoutMs = 3000) = 0;
    virtual void loop(unsigned long now) = 0;
    virtual bool isOnline() const = 0;
    virtual bool receive(String& out) = 0;
    virtual size_t maxPacketSize() const { return 512; }

};

class TransportBase : public ICommandTransport {
protected:
    bool online = false;
    unsigned long lastRx = 0;
    unsigned long timeoutMs = 5000;

public:
    virtual ~TransportBase() {}

    void setTimeout(unsigned long ms) { timeoutMs = ms; }

    bool isOnline() const override {
        return online;
    }

    // ------------------------------------------------------------
    // RECEIVE BASE
    // ------------------------------------------------------------
    bool receive(String& out) override {
        if (!rawReceive(out))   // delega al transport concreto
            return false;

        online = true;
        lastRx = millis();
        return true;
    }

    // ------------------------------------------------------------
    // LOOP BASE
    // ------------------------------------------------------------
    void loop(unsigned long now) override {
        rawLoop(now);  // delega al transport concreto

        if (online && (now - lastRx > timeoutMs)) {
            online = false;
        }
    }

protected:
    // Questi due metodi li implementano gli adapter concreti
    virtual bool rawReceive(String& out) = 0;
    virtual void rawLoop(unsigned long now) = 0;
};

class IBridgePacer {
public:
    virtual ~IBridgePacer() {}

    virtual bool acquire(unsigned long now) = 0;
    virtual void release(unsigned long now) = 0;
};

// ============================================================================
// HTTP OBJECTS
// ============================================================================
struct HttpCredentials
{
    const char* username =
        nullptr;

    const char* password =
        nullptr;


    inline bool isConfigured() const
    {
        return
            username &&
            username[0] != '\0';
    }
};

struct HttpRequest
{
    String method;

    String url;

    String body;

    uint32_t timeoutMs =
        0;


    // ========================================================================
    // OPTIONAL HTTP AUTHENTICATION
    // ========================================================================

    HttpCredentials credentials;
};

struct HttpResponse
{
    int statusCode = 0;

    String headers;

    String body;

    bool success = false;
};

// ============================================================================
// HTTP SERVER REQUEST
// ============================================================================

struct HttpServerRequest
{
    String method;
    String path;
    String query;
    String body;

    String contentType;
    String authorization;

    size_t contentLength = 0;

    String getQueryValue(const char* key) const
    {
        if (!key || !query.length())
            return "";

        const String target =
            String(key) + "=";

        int start = 0;

        while (start < query.length())
        {
            int end =
                query.indexOf('&', start);

            if (end < 0)
                end = query.length();

            const String item =
                query.substring(start, end);

            if (item.startsWith(target))
                return item.substring(target.length());

            start = end + 1;
        }

        return "";
    }
};


// ============================================================================
// HTTP SERVER RESPONSE
// ============================================================================

struct HttpServerResponse
{
    int statusCode = 200;

    String contentType =
        "text/plain";

    String body = "OK";

    bool closeConnection = true;
};

// ============================================================================
// HTTP SERVER HANDLER
// ============================================================================

class IHttpServerHandler
{
public:

    virtual ~IHttpServerHandler() = default;

    virtual bool matches(
        const HttpServerRequest& request) const = 0;

    virtual void handle(
        const HttpServerRequest& request,
        HttpServerResponse& response) = 0;
};

// ============================================================================
// HTTP SERVER TRANSPORT INTERFACE
// ============================================================================

class IHttpServerTransport
{
public:

    virtual ~IHttpServerTransport() = default;

    virtual bool begin() = 0;

    virtual void loop(
        unsigned long now) = 0;

    virtual bool addHandler(
        IHttpServerHandler* handler) = 0;

    virtual bool isRunning() const = 0;

    virtual uint16_t getPort() const = 0;
};

// ============================================================================
// HTTP TRANSPORT
// ============================================================================

class IHttpTransport
{
public:

    using HttpCallback =
        std::function<void(
            const HttpResponse&
        )>;

    virtual ~IHttpTransport()
    {
    }

    virtual bool begin() = 0;

    virtual bool request(
        const HttpRequest& request,
        HttpCallback callback
    ) = 0;

    virtual bool isBusy() const = 0;

    virtual void cancel() = 0;

    virtual void loop(
        unsigned long now
    ) = 0;
};


// ============================================================================
// SIMPLE HTTP TRANSPORT
//
// Client HTTP/1.1 non bloccante.
//
// Supporta:
//   • HTTP
//   • GET
//   • POST
//   • host e porta estratti dalla URL
//
// Non supporta HTTPS/TLS.
// ============================================================================

class HttpClientTransport :
    public IHttpTransport
{
private:
    enum class State : uint8_t
    {
        Idle,
        Connecting,
        Sending,
        WaitingResponse,
        Reading,
        Error
    };

    static constexpr size_t MAX_RESPONSE_HEADER_SIZE = 2048;
    static constexpr size_t MAX_RESPONSE_BODY_SIZE = 8192;
    static constexpr size_t MAX_CHUNKED_ENCODED_SIZE = 10240;

    DMEthernetClient client;
    HttpCallback callback;
    State state = State::Idle;
    bool online = false;

    String method;
    String url;
    String body;
    HttpCredentials credentials;
    String host;
    String path;
    String response;

    uint16_t port = 80;
    uint32_t timeoutMs = 2000;
    unsigned long stateStartedAt = 0;

    bool headersParsed = false;
    bool contentLengthKnown = false;
    bool chunkedTransfer = false;
    size_t bodyStart = 0;
    size_t expectedBodyLength = 0;
    int responseStatusCode = 0;

public:
    explicit HttpClientTransport(
        uint32_t timeout = 2000)
        : timeoutMs(timeout)
    {
    }

    bool begin() override
    {
        cancel();
        return true;
    }

    bool request(
        const HttpRequest& req,
        HttpCallback cb) override
    {
        if (isBusy())
        {
            LOG_WF(
                "WEBAPI-HTTP",
                "Unable to start request: transport busy"
            );
            return false;
        }

        callback =
            std::move(cb);

        timeoutMs =
            req.timeoutMs > 0
                ? req.timeoutMs
                : 2000UL;

        if (
            startRequest(
                req.method,
                req.url,
                req.body,
                req.credentials
            )
        )
        {
            return true;
        }

        callback =
            nullptr;
        return false;
    }

    void loop(
        unsigned long now) override
    {
        switch (state)
        {
            case State::Idle:
                return;

            case State::Connecting:
            {
                const unsigned long connectStartedAt =
                    micros();

                const bool connected =
                    client.connect(
                        host.c_str(),
                        port
                    );

                const unsigned long connectDurationUs =
                    micros() -
                    connectStartedAt;

                LOG_DF(
                    "WEBAPI-HTTP",
                    "Connect attempt: host=%s port=%u result=%u duration=%lu us",
                    host.c_str(),
                    static_cast<unsigned>(port),
                    connected ? 1U : 0U,
                    connectDurationUs
                );

                if (connected)
                {
                    state = State::Sending;
                    stateStartedAt = now;
                }
                else if (expired(now))
                {
                    fail("Connection timeout");
                }
                break;
            }

            case State::Sending:
                sendHeaders();
                state = State::WaitingResponse;
                stateStartedAt = now;
                break;

            case State::WaitingResponse:
            case State::Reading:
            {
                const size_t previousLength =
                    response.length();

                if (client.available() > 0)
                {
                    state = State::Reading;
                    readAvailable();

                    if (response.length() > previousLength)
                    {
                        stateStartedAt = now;
                    }
                }

                if (
                    !headersParsed &&
                    !tryParseResponseHeaders()
                )
                {
                    if (
                        response.length() >
                        MAX_RESPONSE_HEADER_SIZE
                    )
                    {
                        fail("Response headers too large");
                        break;
                    }
                }

                if (headersParsed)
                {
                    const size_t receivedBodyLength =
                        response.length() >= bodyStart
                            ? response.length() - bodyStart
                            : 0;

                    if (
                        receivedBodyLength >
                        (
                            chunkedTransfer
                                ? MAX_CHUNKED_ENCODED_SIZE
                                : MAX_RESPONSE_BODY_SIZE
                        )
                    )
                    {
                        fail("Response body too large");
                        break;
                    }

                    if (isResponseComplete())
                    {
                        completeRequest();
                        return;
                    }
                }

                if (!client.connected())
                {
                    if (
                        headersParsed &&
                        !contentLengthKnown &&
                        !chunkedTransfer
                    )
                    {
                        completeRequest();
                        return;
                    }

                    fail(
                        response.length() > 0
                            ? "Connection closed with incomplete response"
                            : "Connection closed without response"
                    );
                    break;
                }

                if (expired(now))
                {
                    fail(
                        state == State::Reading
                            ? "Read timeout"
                            : "Response timeout"
                    );
                }
                break;
            }

            case State::Error:
                dispatchError();
                break;
        }
    }

    bool isBusy() const override
    {
        return state != State::Idle;
    }

    bool isOnline() const
    {
        return online;
    }

    void cancel() override
    {
        client.stop();
        resetState();
    }

private:
    bool startRequest(
        const String& requestMethod,
        const String& requestUrl,
        const String& requestBody,
        const HttpCredentials& requestCredentials)
    {
        if (isBusy())
            return false;

        method = requestMethod;
        method.toUpperCase();
        url = requestUrl;
        body = requestBody;
        credentials = requestCredentials;

        resetResponseState();
        response.reserve(512);

        if (!parseUrl(url))
        {
            LOG_EF(
                "WEBAPI-HTTP",
                "Invalid URL: %s",
                url.c_str()
            );
            resetState();
            return false;
        }

        state = State::Connecting;
        stateStartedAt = millis();
        return true;
    }

    void resetResponseState()
    {
        response = "";
        headersParsed = false;
        contentLengthKnown = false;
        chunkedTransfer = false;
        bodyStart = 0;
        expectedBodyLength = 0;
        responseStatusCode = 0;
    }

    bool tryParseResponseHeaders()
    {
        const int headerEnd =
            response.indexOf("\r\n\r\n");

        if (headerEnd < 0)
            return false;

        if (
            static_cast<size_t>(headerEnd + 4) >
            MAX_RESPONSE_HEADER_SIZE
        )
        {
            fail("Response headers too large");
            return false;
        }

        const int statusLineEnd =
            response.indexOf("\r\n");

        if (
            statusLineEnd <= 0 ||
            statusLineEnd > headerEnd
        )
        {
            fail("Invalid HTTP status line");
            return false;
        }

        const int firstSpace =
            response.indexOf(' ');

        if (
            firstSpace <= 0 ||
            firstSpace >= statusLineEnd
        )
        {
            fail("Invalid HTTP status line");
            return false;
        }

        int statusPosition =
            firstSpace + 1;

        while (
            statusPosition < statusLineEnd &&
            response[statusPosition] == ' '
        )
        {
            ++statusPosition;
        }

        int statusCode = 0;
        int statusDigits = 0;

        while (
            statusPosition < statusLineEnd &&
            response[statusPosition] >= '0' &&
            response[statusPosition] <= '9'
        )
        {
            statusCode =
                statusCode * 10 +
                (response[statusPosition] - '0');
            ++statusPosition;
            ++statusDigits;
        }

        if (statusDigits != 3)
        {
            fail("Invalid HTTP status code");
            return false;
        }

        responseStatusCode =
            statusCode;

        int position =
            statusLineEnd + 2;

        while (position < headerEnd)
        {
            const int lineEnd =
                response.indexOf(
                    "\r\n",
                    position
                );

            if (
                lineEnd < 0 ||
                lineEnd > headerEnd
            )
            {
                fail("Malformed HTTP headers");
                return false;
            }

            const int separator =
                response.indexOf(
                    ':',
                    position
                );

            if (
                separator > position &&
                separator < lineEnd
            )
            {
                if (
                    equalsIgnoreCaseRange(
                        response,
                        position,
                        separator,
                        "Content-Length"
                    )
                )
                {
                    size_t parsedLength = 0;

                    if (
                        !parseUnsignedRange(
                            response,
                            separator + 1,
                            lineEnd,
                            parsedLength
                        ) ||
                        parsedLength >
                            MAX_RESPONSE_BODY_SIZE
                    )
                    {
                        fail("Invalid Content-Length");
                        return false;
                    }

                    contentLengthKnown = true;
                    expectedBodyLength = parsedLength;
                }
                else if (
                    equalsIgnoreCaseRange(
                        response,
                        position,
                        separator,
                        "Transfer-Encoding"
                    ) &&
                    rangeContainsIgnoreCase(
                        response,
                        separator + 1,
                        lineEnd,
                        "chunked"
                    )
                )
                {
                    chunkedTransfer = true;
                }
            }

            position =
                lineEnd + 2;
        }

        if (
            chunkedTransfer &&
            contentLengthKnown
        )
        {
            contentLengthKnown = false;
            expectedBodyLength = 0;
        }

        bodyStart =
            static_cast<size_t>(
                headerEnd + 4
            );

        if (contentLengthKnown)
        {
            response.reserve(
                bodyStart +
                expectedBodyLength
            );
        }

        headersParsed = true;
        return true;
    }

    bool isResponseComplete() const
    {
        if (!headersParsed)
            return false;

        const size_t receivedBodyLength =
            response.length() - bodyStart;

        if (contentLengthKnown)
        {
            return
                receivedBodyLength >=
                expectedBodyLength;
        }

        if (chunkedTransfer)
        {
            size_t decodedLength = 0;
            return scanChunkedBody(
                response,
                bodyStart,
                decodedLength
            );
        }

        return false;
    }

    void completeRequest()
    {
        String responseBody;
        bool decoded = true;

        if (contentLengthKnown)
        {
            responseBody = response.substring(
                bodyStart,
                bodyStart + expectedBodyLength
            );
        }
        else if (chunkedTransfer)
        {
            decoded = decodeChunkedBody(
                response,
                bodyStart,
                responseBody
            );
        }
        else
        {
            responseBody = response.substring(
                bodyStart
            );
        }

        if (!decoded)
        {
            fail("Invalid chunked response");
            return;
        }

        const int statusCode =
            responseStatusCode;

        HttpCallback completedCallback =
            std::move(callback);

        client.stop();
        resetState(false);
        online = true;

        if (!completedCallback)
            return;

        HttpResponse httpResponse;
        httpResponse.statusCode = statusCode;
        httpResponse.success =
            statusCode >= 200 &&
            statusCode < 300;
        httpResponse.body =
            std::move(responseBody);

        completedCallback(httpResponse);
    }

    void dispatchError()
    {
        HttpCallback errorCallback =
            std::move(callback);

        client.stop();
        resetState(false);

        if (errorCallback)
        {
            HttpResponse errorResponse;
            errorResponse.success = false;
            errorResponse.statusCode = -1;
            errorCallback(errorResponse);
        }
    }

    static bool equalsIgnoreCaseRange(
        const String& text,
        int begin,
        int end,
        const char* expected)
    {
        if (!expected || begin < 0 || end < begin)
            return false;

        size_t expectedIndex = 0;

        while (begin < end && expected[expectedIndex])
        {
            if (
                tolower(
                    static_cast<unsigned char>(text[begin])
                ) !=
                tolower(
                    static_cast<unsigned char>(expected[expectedIndex])
                )
            )
            {
                return false;
            }
            ++begin;
            ++expectedIndex;
        }

        return
            begin == end &&
            expected[expectedIndex] == '\0';
    }

    static bool rangeContainsIgnoreCase(
        const String& text,
        int begin,
        int end,
        const char* token)
    {
        if (!token || token[0] == '\0')
            return false;

        const size_t tokenLength =
            strlen(token);

        for (int position = begin; position < end; ++position)
        {
            size_t index = 0;

            while (
                index < tokenLength &&
                position + static_cast<int>(index) < end &&
                tolower(static_cast<unsigned char>(text[position + index])) ==
                tolower(static_cast<unsigned char>(token[index]))
            )
            {
                ++index;
            }

            if (index == tokenLength)
                return true;
        }

        return false;
    }

    static bool parseUnsignedRange(
        const String& text,
        int begin,
        int end,
        size_t& value)
    {
        value = 0;

        while (
            begin < end &&
            isspace(
                static_cast<unsigned char>(text[begin])
            )
        )
        {
            ++begin;
        }

        while (
            end > begin &&
            isspace(
                static_cast<unsigned char>(text[end - 1])
            )
        )
        {
            --end;
        }

        if (begin >= end)
            return false;

        for (int position = begin; position < end; ++position)
        {
            const char current =
                text[position];

            if (current < '0' || current > '9')
                return false;

            const size_t digit =
                static_cast<size_t>(
                    current - '0'
                );

            if (
                value >
                (static_cast<size_t>(-1) - digit) / 10U
            )
            {
                return false;
            }

            value =
                value * 10U +
                digit;
        }

        return true;
    }

    static int hexadecimalValue(char value)
    {
        if (value >= '0' && value <= '9')
            return value - '0';
        if (value >= 'A' && value <= 'F')
            return value - 'A' + 10;
        if (value >= 'a' && value <= 'f')
            return value - 'a' + 10;
        return -1;
    }

    static bool parseChunkSizeRange(
        const String& text,
        size_t begin,
        size_t end,
        size_t& chunkSize)
    {
        chunkSize = 0;
        size_t digits = 0;

        while (
            begin < end &&
            isspace(
                static_cast<unsigned char>(text[begin])
            )
        )
        {
            ++begin;
        }

        for (size_t position = begin; position < end; ++position)
        {
            const char current = text[position];

            if (
                current == ';' ||
                current == ' ' ||
                current == '\t'
            )
            {
                break;
            }

            const int digit =
                hexadecimalValue(current);

            if (digit < 0)
                return false;

            if (
                chunkSize >
                (static_cast<size_t>(-1) - static_cast<size_t>(digit)) / 16U
            )
            {
                return false;
            }

            chunkSize =
                chunkSize * 16U +
                static_cast<size_t>(digit);
            ++digits;
        }

        return digits > 0;
    }

    static bool scanChunkedBody(
        const String& source,
        size_t start,
        size_t& decodedLength)
    {
        decodedLength = 0;
        size_t position = start;

        while (position < source.length())
        {
            const int sizeLineEnd =
                source.indexOf(
                    "\r\n",
                    static_cast<unsigned int>(position)
                );

            if (sizeLineEnd < 0)
                return false;

            size_t chunkSize = 0;

            if (
                !parseChunkSizeRange(
                    source,
                    position,
                    static_cast<size_t>(sizeLineEnd),
                    chunkSize
                )
            )
            {
                return false;
            }

            position =
                static_cast<size_t>(sizeLineEnd) + 2U;

            if (chunkSize == 0)
            {
                return
                    position + 2U <= source.length() &&
                    source[position] == '\r' &&
                    source[position + 1U] == '\n';
            }

            if (
                decodedLength > MAX_RESPONSE_BODY_SIZE ||
                chunkSize > MAX_RESPONSE_BODY_SIZE - decodedLength
            )
            {
                return false;
            }

            if (
                position + chunkSize + 2U >
                source.length()
            )
            {
                return false;
            }

            position += chunkSize;

            if (
                source[position] != '\r' ||
                source[position + 1U] != '\n'
            )
            {
                return false;
            }

            position += 2U;
            decodedLength += chunkSize;
        }

        return false;
    }

    static bool decodeChunkedBody(
        const String& source,
        size_t start,
        String& decoded)
    {
        size_t decodedLength = 0;

        if (
            !scanChunkedBody(
                source,
                start,
                decodedLength
            )
        )
        {
            return false;
        }

        decoded = "";
        decoded.reserve(decodedLength);

        size_t position = start;

        while (position < source.length())
        {
            const int sizeLineEnd =
                source.indexOf(
                    "\r\n",
                    static_cast<unsigned int>(position)
                );

            size_t chunkSize = 0;
            parseChunkSizeRange(
                source,
                position,
                static_cast<size_t>(sizeLineEnd),
                chunkSize
            );

            position =
                static_cast<size_t>(sizeLineEnd) + 2U;

            if (chunkSize == 0)
                return true;

            decoded += source.substring(
                position,
                position + chunkSize
            );

            position +=
                chunkSize + 2U;
        }

        return false;
    }

    bool parseUrl(const String& value)
    {
        int begin = 0;
        int end = value.length();

        while (
            begin < end &&
            isspace(static_cast<unsigned char>(value[begin]))
        )
        {
            ++begin;
        }

        while (
            end > begin &&
            isspace(static_cast<unsigned char>(value[end - 1]))
        )
        {
            --end;
        }

        if (begin >= end)
            return false;

        if (
            end - begin >= 8 &&
            value.substring(begin, begin + 8).equalsIgnoreCase("https://")
        )
        {
            return false;
        }

        if (
            end - begin >= 7 &&
            value.substring(begin, begin + 7).equalsIgnoreCase("http://")
        )
        {
            begin += 7;
        }

        const int pathPosition =
            value.indexOf('/', begin);

        const int authorityEnd =
            pathPosition >= 0 && pathPosition < end
                ? pathPosition
                : end;

        int colon = -1;

        for (int position = authorityEnd - 1; position > begin; --position)
        {
            if (value[position] == ':')
            {
                colon = position;
                break;
            }
        }

        if (colon > begin)
        {
            size_t parsedPort = 0;

            if (
                !parseUnsignedRange(
                    value,
                    colon + 1,
                    authorityEnd,
                    parsedPort
                ) ||
                parsedPort == 0 ||
                parsedPort > 65535U
            )
            {
                return false;
            }

            host = value.substring(begin, colon);
            port = static_cast<uint16_t>(parsedPort);
        }
        else
        {
            host = value.substring(begin, authorityEnd);
            port = 80;
        }

        path =
            pathPosition >= 0 && pathPosition < end
                ? value.substring(pathPosition, end)
                : String("/");

        host.trim();
        return host.length() > 0;
    }

    static String EncodeBase64(
        const String& input)
    {
        static const char alphabet[] =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "abcdefghijklmnopqrstuvwxyz"
            "0123456789+/";

        const size_t inputLength = input.length();
        String output;
        output.reserve(((inputLength + 2U) / 3U) * 4U);

        size_t index = 0;

        while (index + 2U < inputLength)
        {
            const uint32_t value =
                (static_cast<uint32_t>(static_cast<uint8_t>(input[index])) << 16) |
                (static_cast<uint32_t>(static_cast<uint8_t>(input[index + 1U])) << 8) |
                static_cast<uint32_t>(static_cast<uint8_t>(input[index + 2U]));

            output += alphabet[(value >> 18) & 0x3FU];
            output += alphabet[(value >> 12) & 0x3FU];
            output += alphabet[(value >> 6) & 0x3FU];
            output += alphabet[value & 0x3FU];
            index += 3U;
        }

        const size_t remaining = inputLength - index;

        if (remaining > 0)
        {
            uint32_t value =
                static_cast<uint32_t>(static_cast<uint8_t>(input[index])) << 16;

            if (remaining == 2U)
            {
                value |=
                    static_cast<uint32_t>(static_cast<uint8_t>(input[index + 1U])) << 8;
            }

            output += alphabet[(value >> 18) & 0x3FU];
            output += alphabet[(value >> 12) & 0x3FU];
            output += remaining == 2U
                ? alphabet[(value >> 6) & 0x3FU]
                : '=';
            output += '=';
        }

        return output;
    }

    void sendHeaders()
    {
        LOG_DF(
            "WEBAPI-HTTP",
            "Sending request: method=%s host=%s port=%u path=%s auth=%u",
            method.c_str(),
            host.c_str(),
            static_cast<unsigned>(port),
            path.c_str(),
            credentials.isConfigured() ? 1U : 0U
        );

        client.print(method);
        client.print(' ');
        client.print(path);
        client.println(" HTTP/1.1");

        client.print("Host: ");
        client.print(host);

        if (port != 80)
        {
            client.print(':');
            client.print(port);
        }

        client.println();

        if (credentials.isConfigured())
        {
            String plainCredentials;
            plainCredentials.reserve(
                strlen(credentials.username) +
                1U +
                (credentials.password ? strlen(credentials.password) : 0U)
            );

            plainCredentials += credentials.username;
            plainCredentials += ':';

            if (credentials.password)
                plainCredentials += credentials.password;

            const String encodedCredentials =
                EncodeBase64(plainCredentials);

            client.print("Authorization: Basic ");
            client.println(encodedCredentials);
            plainCredentials = "";
        }

        client.println("Accept: */*");
        client.println("Connection: close");

        if (
            method == "POST" ||
            method == "PUT" ||
            method == "PATCH"
        )
        {
            client.println("Content-Type: application/json");
            client.print("Content-Length: ");
            client.println(body.length());
            client.println();

            if (body.length() > 0)
                client.print(body);
        }
        else
        {
            client.println();
        }
    }

    void readAvailable()
    {
        while (client.available())
        {
            const int value = client.read();

            if (value < 0)
                break;

            response +=
                static_cast<char>(value);

            if (
                !headersParsed &&
                response.length() > MAX_RESPONSE_HEADER_SIZE
            )
            {
                return;
            }

            if (
                headersParsed &&
                response.length() - bodyStart >
                    (
                        chunkedTransfer
                            ? MAX_CHUNKED_ENCODED_SIZE
                            : MAX_RESPONSE_BODY_SIZE
                    )
            )
            {
                return;
            }
        }
    }

    bool expired(
        unsigned long now) const
    {
        return
            static_cast<uint32_t>(
                now - stateStartedAt
            ) >= timeoutMs;
    }

    static const char* StateToString(State value)
    {
        switch (value)
        {
            case State::Idle:
                return "Idle";
            case State::Connecting:
                return "Connecting";
            case State::Sending:
                return "Sending";
            case State::WaitingResponse:
                return "WaitingResponse";
            case State::Reading:
                return "Reading";
            case State::Error:
                return "Error";
            default:
                return "Unknown";
        }
    }

    void fail(const char* reason)
    {
        LOG_EF(
            "WEBAPI-HTTP",
            "%s: state=%s host=%s port=%u received=%u",
            reason ? reason : "HTTP error",
            StateToString(state),
            host.c_str(),
            static_cast<unsigned>(port),
            static_cast<unsigned>(response.length())
        );

        client.stop();
        state = State::Error;
    }

    void resetState(bool clearCallback = true)
    {
        state = State::Idle;
        online = false;
        method = "";
        url = "";
        body = "";
        credentials = HttpCredentials{};
        host = "";
        path = "";
        port = 80;
        stateStartedAt = 0;
        resetResponseState();

        if (clearCallback)
            callback = nullptr;
    }
};

// ============================================================================
// HTTP SERVER TRANSPORT
//
// Server HTTP/1.1 non bloccante.
//
// Responsabilità:
//   • ascolto su porta configurabile
//   • ricezione richiesta HTTP
//   • parsing request line e header
//   • lettura body
//   • routing verso handler registrati
//   • invio risposta HTTP
//
// Non contiene logica specifica Fanvil o di altri dispositivi.
// ============================================================================

class HttpServerTransport :
    public IHttpServerTransport
{
private:

    enum class State : uint8_t
    {
        Idle,
        ReadingHeaders,
        ReadingBody,
        Dispatching,
        Responding,
        Closing
    };

    static constexpr size_t MAX_HANDLERS = 8;
    static constexpr size_t MAX_HEADER_SIZE = 2048;
    static constexpr size_t MAX_BODY_SIZE = 4096;

    uint16_t port = 80;

    DMEthernetServer server;
    DMEthernetClient client;

    State state = State::Idle;

    IHttpServerHandler*
        handlers[MAX_HANDLERS] {};

    size_t handlerCount = 0;

    HttpServerRequest request;
    HttpServerResponse response;

    String headerBuffer;

    unsigned long stateStartedAt = 0;

    uint32_t timeoutMs = 3000;

    bool running = false;


public:

    explicit HttpServerTransport(
        uint16_t listenPort = 80,
        uint32_t timeout = 3000)
        : port(listenPort),
          server(listenPort),
          timeoutMs(timeout)
    {
    }


    // ========================================================================
    // INIT
    // ========================================================================

    bool begin() override
    {
        resetRequest();

        server.begin();

        running = true;

        LOG_DF(
            "WEBAPI-SERVER",
            "HTTP server started on port %u",
            port
        );

        return true;
    }


    // ========================================================================
    // CONFIGURATION
    // ========================================================================

    void setTimeout(uint32_t timeout)
    {
        timeoutMs = timeout;
    }


    bool addHandler(
        IHttpServerHandler* handler) override
    {
        if (!handler)
            return false;

        if (handlerCount >= MAX_HANDLERS)
        {
            LOG_E(
                "WEBAPI-SERVER",
                "Maximum handler count reached"
            );

            return false;
        }

        handlers[handlerCount++] =
            handler;

        return true;
    }


    // ========================================================================
    // STATUS
    // ========================================================================

    bool isRunning() const override
    {
        return running;
    }


    uint16_t getPort() const override
    {
        return port;
    }


    // ========================================================================
    // LOOP
    // ========================================================================

    void loop(unsigned long now) override
    {
        if (!running)
            return;

        switch (state)
        {
            case State::Idle:
                acceptClient(now);
                break;

            case State::ReadingHeaders:
                readHeaders(now);
                break;

            case State::ReadingBody:
                readBody(now);
                break;

            case State::Dispatching:
                dispatch();
                state = State::Responding;
                break;

            case State::Responding:
                sendResponse();
                state = State::Closing;
                break;

            case State::Closing:
                closeClient();
                break;
        }
    }


private:

    // ========================================================================
    // ACCEPT CLIENT
    // ========================================================================

    void acceptClient(unsigned long now)
    {
        DMEthernetClient incoming =
            server.available();

        if (!incoming)
            return;

        client = incoming;

        resetRequest();

        state = State::ReadingHeaders;
        stateStartedAt = now;
    }


    // ========================================================================
    // READ HEADERS
    // ========================================================================

    void readHeaders(unsigned long now)
    {
        while (client.available())
        {
            const int value =
                client.read();

            if (value < 0)
                break;

            headerBuffer +=
                static_cast<char>(value);

            stateStartedAt = now;

            if (
                headerBuffer.length() >
                MAX_HEADER_SIZE
            )
            {
                buildErrorResponse(
                    413,
                    "Request headers too large"
                );

                state = State::Responding;
                return;
            }

            if (headerBuffer.endsWith("\r\n\r\n"))
            {
                if (!parseHeaders())
                {
                    buildErrorResponse(
                        400,
                        "Bad Request"
                    );

                    state = State::Responding;
                    return;
                }

                if (
                    request.contentLength >
                    MAX_BODY_SIZE
                )
                {
                    buildErrorResponse(
                        413,
                        "Request body too large"
                    );

                    state = State::Responding;
                    return;
                }

                state =
                    request.contentLength > 0
                        ? State::ReadingBody
                        : State::Dispatching;

                stateStartedAt = now;

                return;
            }
        }

        if (!client.connected())
        {
            closeClient();
            return;
        }

        if (expired(now))
        {
            buildErrorResponse(
                408,
                "Request Timeout"
            );

            state = State::Responding;
        }
    }


    // ========================================================================
    // READ BODY
    // ========================================================================

    void readBody(unsigned long now)
    {
        while (
            client.available() &&
            request.body.length() <
                request.contentLength
        )
        {
            const int value =
                client.read();

            if (value < 0)
                break;

            request.body +=
                static_cast<char>(value);

            stateStartedAt = now;
        }

        if (
            request.body.length() >=
            request.contentLength
        )
        {
            state = State::Dispatching;
            return;
        }

        if (!client.connected())
        {
            buildErrorResponse(
                400,
                "Incomplete request body"
            );

            state = State::Responding;
            return;
        }

        if (expired(now))
        {
            buildErrorResponse(
                408,
                "Request Timeout"
            );

            state = State::Responding;
        }
    }


    // ========================================================================
    // PARSE HEADERS
    // ========================================================================

    bool parseHeaders()
    {
        const int firstLineEnd =
            headerBuffer.indexOf("\r\n");

        if (firstLineEnd <= 0)
            return false;

        const String requestLine =
            headerBuffer.substring(
                0,
                firstLineEnd
            );

        if (!parseRequestLine(requestLine))
            return false;

        int position =
            firstLineEnd + 2;

        while (position < headerBuffer.length())
        {
            const int lineEnd =
                headerBuffer.indexOf(
                    "\r\n",
                    position
                );

            if (lineEnd < 0)
                break;

            if (lineEnd == position)
                break;

            String line =
                headerBuffer.substring(
                    position,
                    lineEnd
                );

            parseHeaderLine(line);

            position = lineEnd + 2;
        }

        return true;
    }


    // ========================================================================
    // PARSE REQUEST LINE
    // ========================================================================

    bool parseRequestLine(
        const String& line)
    {
        const int methodEnd =
            line.indexOf(' ');

        if (methodEnd <= 0)
            return false;

        const int targetEnd =
            line.indexOf(
                ' ',
                methodEnd + 1
            );

        if (targetEnd <= methodEnd)
            return false;

        request.method =
            line.substring(
                0,
                methodEnd
            );

        String target =
            line.substring(
                methodEnd + 1,
                targetEnd
            );

        request.method.toUpperCase();

        const int queryStart =
            target.indexOf('?');

        if (queryStart >= 0)
        {
            request.path =
                target.substring(
                    0,
                    queryStart
                );

            request.query =
                target.substring(
                    queryStart + 1
                );
        }
        else
        {
            request.path = target;
            request.query = "";
        }

        return request.path.length() > 0;
    }


    // ========================================================================
    // PARSE HEADER
    // ========================================================================

    void parseHeaderLine(String line)
    {
        const int separator =
            line.indexOf(':');

        if (separator <= 0)
            return;

        String key =
            line.substring(
                0,
                separator
            );

        String value =
            line.substring(
                separator + 1
            );

        key.trim();
        value.trim();

        key.toLowerCase();

        if (key == "content-length")
        {
            request.contentLength =
                static_cast<size_t>(
                    value.toInt()
                );
        }
        else if (key == "content-type")
        {
            request.contentType =
                value;
        }
        else if (key == "authorization")
        {
            request.authorization =
                value;
        }
    }


    // ========================================================================
    // DISPATCH
    // ========================================================================

    void dispatch()
    {
        LOG_DF(
            "WEBAPI-SERVER",
            "%s %s query='%s' body='%s'",
            request.method.c_str(),
            request.path.c_str(),
            request.query.c_str(),
            request.body.c_str()
        );

        for (
            size_t i = 0;
            i < handlerCount;
            ++i
        )
        {
            IHttpServerHandler* handler =
                handlers[i];

            if (
                !handler ||
                !handler->matches(request)
            )
            {
                continue;
            }

            handler->handle(
                request,
                response
            );

            return;
        }

        buildErrorResponse(
            404,
            "Not Found"
        );
    }


    // ========================================================================
    // SEND RESPONSE
    // ========================================================================

    void sendResponse()
    {
        if (!client)
            return;

        client.print("HTTP/1.1 ");
        client.print(response.statusCode);
        client.print(' ');
        client.println(
            statusText(response.statusCode)
        );

        client.print("Content-Type: ");
        client.println(response.contentType);

        client.print("Content-Length: ");
        client.println(response.body.length());

        client.println(
            response.closeConnection
                ? "Connection: close"
                : "Connection: keep-alive"
        );

        client.println();

        if (response.body.length() > 0)
            client.print(response.body);
    }


    // ========================================================================
    // ERROR RESPONSE
    // ========================================================================

    void buildErrorResponse(
        int statusCode,
        const char* message)
    {
        response.statusCode =
            statusCode;

        response.contentType =
            "text/plain";

        response.body =
            message ? message : "";

        response.closeConnection =
            true;
    }


    // ========================================================================
    // RESET / CLOSE
    // ========================================================================

    void closeClient()
    {
        client.stop();

        resetRequest();

        state = State::Idle;
    }


    void resetRequest()
    {
        headerBuffer = "";

        request =
            HttpServerRequest{};

        response =
            HttpServerResponse{};

        stateStartedAt = 0;
    }


    // ========================================================================
    // TIMEOUT
    // ========================================================================

    bool expired(unsigned long now) const
    {
        return
            static_cast<uint32_t>(
                now - stateStartedAt
            ) >= timeoutMs;
    }


    // ========================================================================
    // STATUS TEXT
    // ========================================================================

    static const char* statusText(
        int statusCode)
    {
        switch (statusCode)
        {
            case 200:
                return "OK";

            case 201:
                return "Created";

            case 204:
                return "No Content";

            case 400:
                return "Bad Request";

            case 401:
                return "Unauthorized";

            case 403:
                return "Forbidden";

            case 404:
                return "Not Found";

            case 405:
                return "Method Not Allowed";

            case 408:
                return "Request Timeout";

            case 413:
                return "Payload Too Large";

            case 500:
                return "Internal Server Error";

            default:
                return "HTTP Response";
        }
    }
};

#endif
