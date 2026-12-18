[Documentation index](../README.md) | [English project README](../../README.md)

# DomoManager - Data Flow

## 1. Purpose

This document describes the path data takes through DomoManager, from its physical source to application engines, automations, actuators, and external projections.

The views distinguish:

- physical acquisition;
- shared application state;
- events and change tracking;
- application processing;
- automations;
- actuation;
- construction of the structural and semantic model;
- external publication;
- inbound commands;
- communication lifecycles.

> **Data flow is not a single linear pipeline: Buffer, RuntimeStore, EventManager, domain engines, and orchestrators cooperate while retaining distinct ownership.**

## 2. State Types

DomoManager uses two complementary application stores:

```text
BUFFER
  numeric area -> long
  timestamp, change tracking, virtual areas

DMRUNTIMESTORE
  handle -> typed value
  BOOL, INT32, FLOAT, STRING, JSON
  metadata, access control, revision, dirty tracking
```

Engines may also maintain internal technical state, for example:

- debounce;
- timeouts;
- retries;
- connections;
- queues;
- pending requests;
- polling cursors;
- protocol snapshots;
- state machines.

Technical state does not replace shared application state and remains under the ownership of the component using it.

## 3. Physical Acquisition

```text
SENSORS / DEVICES
         |
         v
+-----------------------------+
| DRIVERS AND BACKEND            |
| Modbus, RS485, Local I/O    |
| Web API, Solar transport    |
+-------------+---------------+
              |
              v
+-----------------------------+
| VALIDATION AND NORMALIZATION|
| mapping, scale, type, error |
+-------------+---------------+
              |
      +-------+--------+
      |                |
      v                v
   BUFFER         DMRUNTIMESTORE
      |                |
      +-------+--------+
              |
              v
        CHANGE / EVENT
```

The backend must:

- acquire the value;
- validate the result;
- apply domain mapping and scaling;
- update the appropriate storage;
- produce change tracking or events when necessary;
- keep transport errors separate from application values.

### 3.1 Modbus

```text
MODBUS DEVICE
      |
      v
MODBUS TRANSACTION
      |
      v
REGISTER DECODING
      |
      v
DEVICE / CHANNEL MAPPING
      |
      v
BUFFER WRITE
      |
      v
FIELD CHANGE CALLBACK / EVENT
```

Connection, cursor, pacing, retry, and cooldown belong to the Modbus runtime. The decoded value belongs to shared application state.

### 3.2 Physical I/O

```text
GPIO INPUT
    |
    v
PHYSICALIOMANAGER
    |
    +--> polling
    +--> active-level conversion
    +--> debounce
    |
    v
EVENTMANAGER PUSH
    |
    v
CENTRAL CONSUMER
    |
    v
BUFFER UPDATE
```

A full queue must not permanently lose the value: published state is updated only after a successful push, allowing another attempt on the next cycle.

### 3.3 RuntimeStore

```text
APPLICATION / EXTERNAL SOURCE
             |
             v
      RESOLVE HANDLE
             |
             v
    TYPE AND ACCESS CHECK
             |
             v
      DMRUNTIMESTORE WRITE
             |
             +--> source
             +--> changedAt
             +--> revision
             +--> dirty flag
```

The handle is used in the ordinary runtime path. Lookup by textual ID is reserved for setup, introspection, and parsing commands that have not yet been resolved.

## 4. Event Propagation

```text
EVENT PRODUCERS
  +-- Modbus
  +-- Physical I/O
  +-- MQTT commands
  +-- Route / Toggle / Split
  +-- Automation
  +-- Internal services
          |
          v
+----------------------------+
|        EVENTMANAGER        |
| source, area, value, ID    |
+-------------+--------------+
              |
              v
+----------------------------+
| BOUNDED PROCESSING         |
| events limited per loop   |
+-------------+--------------+
              |
   +----------+-----------+----------------+
   |                      |                |
   v                      v                v
BUFFER CONSUMERS    PHYSICAL OUTPUTS   DOMAIN LOGIC
```

Deferred processing prevents recursive callback chains and limits the work performed in a single iteration.

## 5. Application Processing

```text
        BUFFER / DMRUNTIMESTORE
                  |
    +-------------+--------------+
    |             |              |
    v             v              v
 SECURITY        HVAC          AVERAGES
    |             |              |
    +------+------+------+-------+
           |             |
           v             v
         POWER         WEATHER
           |             |
           +------+------+------+
                  |             |
                  v             v
               SOLAR      ACCESS CONTROL
                  |
                  v
       STATE UPDATE / EVENT / ACTION
```

Engines:

- read the shared state they need;
- maintain their own technical state internally;
- produce results, commands, or events through system contracts;
- do not directly access the private state of other engines;
- do not depend on the frontends that publish their data.

## 6. Automations

```text
BUFFER / TIME / AVERAGES / EVENTS
                 |
                 v
+--------------------------------+
| CONDITIONS                     |
| threshold, trend, bitmask,     |
| time, multi, composite         |
+---------------+----------------+
                |
                v
+--------------------------------+
| AUTOMATION ENGINE              |
| rules, scenes, sequences       |
+---------------+----------------+
                |
                v
+--------------------------------+
| ACTION                         |
| target area, value, scheduling |
+---------------+----------------+
                |
                v
       BUFFER WRITE + EVENT
```

Automation Engine makes decisions based on the application model. It must not need to know the actuator's concrete protocol.

## 7. Route, Toggle, and Split

```text
SOURCE AREA EVENT
        |
        +--> ROUTE MANAGER ----> TARGET AREA EVENT
        |
        +--> TOGGLE MANAGER ---> TOGGLED VALUE EVENT
        |
        +--> SPLIT MANAGER ----> OUTPUT AREA EVENTS
```

Route, toggle, and split operate within the area domain, but belong to their respective logic managers. They are not internal functions of Buffer storage.

## 8. Output to the Physical World

```text
APPLICATION COMMAND
        |
        v
BUFFER WRITE / EVENT
        |
        v
OWNER VALIDATION
        |
   +----+---------+-----------+
   |              |           |
   v              v           v
MODBUS WRITE   RS485 WRITE   LOCAL OUTPUT
   |              |           |
   +--------------+-----------+
                  |
                  v
         ACTUATOR / DISPOSITIVO
```

The output path must:

- validate the area and value;
- identify the owning component;
- apply domain encoding;
- use the correct protocol;
- update observed state only according to the device contract;
- distinguish the requested command from the actually confirmed state.

## 9. Building the Structural Model

```text
CONFIGURAZIONE E RUNTIME OBJECTS
  +-- areas and devices
  +-- DeviceProfiles
  +-- route / toggle / split
  +-- Automation
  +-- HVAC / Averages / Power / Solar
  +-- MQTT / AEE / Web API
  +-- Buffer
  +-- DMRuntimeStore
              |
              v
+--------------------------------+
| DOMOINTROSPECTION              |
| Entity, Relation, Origin,      |
| Group, IOType, source refs     |
+---------------+----------------+
                |
                v
+--------------------------------+
| FINALIZATION                  |
| validataon, implementationOnly|
+--------------------------------+
```

Introspection describes the system without duplicating configuration or becoming the owner of observed objects.

## 10. Semantic Resolution with DomoSemanticResolver

```text
STRUCTURAL MODEL
       |
       v
SPECIALIZED SOURCE SEMANTICS
       |
       v
PHYSICAL AND DERIVED RELATIONS
       |
       v
LABEL DICTIONARY FALLBACK
       |
       v
SEMANTIC MODEL
  +-- kind
  +-- unit
  +-- device class
  +-- state class
  +-- access
  +-- group
  +-- visibility
```

Semantic Resolver interprets the structural model. It does not build MQTT payloads and must not contain installation-specific `AREA_*` identifiers.

## 11. Home Assistant Exposure

```text
SEMANTIC MODEL
      |
      v
DMHOMEASSISTANT
  discovery, topic, payload,
  availability, device registry
      |
      v
DMHAORCHESTRATOR
  connection lifecycle,
  snapshot, PendingState
      |
      v
MQTT TRANSPORT
      |
      v
MQTT BROKER
      |
      v
HOME ASSISTANT
```

### 11.1 Outbound Area Flow

```text
BUFFER CHANGE / EVENT
        |
        v
DMHAORCHESTRATOR::publishEvent
        |
        v
PENDING STATE
        |
        v
SCALE AND TYPE CONVERSION
        |
        v
<prefix>/area/<area>/state
```

Publication must use the resolved entity's scale and semantics.

### 11.2 Outbound RuntimeStore Flow

```text
DIRTY RUNTIME ENTRY
        |
        v
INTROSPECTION RUNTIME ENTITY
        |
        v
TYPE-SPECIFIC READ
        |
        v
SENSITIVE VALUE POLICY
        |
        v
<prefix>/runtime/<id>/state
```

Entries that are not readable or publishable must not be exposed as state.

### 11.3 Initial Snapshot

```text
MQTT CONNECTION
      |
      v
SUBSCRIBE COMMAND TOPICS
      |
      v
PUBLISH AVAILABILITY
      |
      v
PUBLISH DISCOVERY
      |
      v
QUEUE INITIAL SNAPSHOT
      |
      v
PUBLISH CURRENT STATES
```

The snapshot realigns Home Assistant with the current state after startup or reconnection.

## 12. External Commands

An external command does not reach an actuator directly or bypass application state or the owning domain.

### 12.1 Area Command

```text
HOME ASSISTANT
      |
      v
MQTT BROKER
      |
      v
TRANSPORT CALLBACK
      |
      v
DMHAORCHESTRATOR
      |
      v
PARSE TOPIC AND PAYLOAD
      |
      v
VALIDATE ENTITY / ACCESS / TYPE
      |
      v
COMMAND CALLBACK
      |
      v
BUFFER WRITE / EVENTMANAGER
      |
      v
OWNER ENGINE / BACKEND
      |
      v
STATE FEEDBACK
```

### 12.2 RuntimeStore Command

```text
<prefix>/runtime/<id>/set
       |
       v
DMHAORCHESTRATOR
       |
       v
LOOKUP HANDLE
       |
       v
TYPE AND ACCESS CHECK
       |
       v
DMRUNTIMESTORE WRITE
       |
       v
NORMALIZED INBOUND MESSAGE
       |
       v
STATE FEEDBACK IF READABLE
```

### 12.3 Normalized MQTT Message

```text
MQTT RAW MESSAGE
       |
       v
BACKEND DECODING
       |
       v
MQTTINBOUNDMESSAGE
  +-- origin
  +-- value type
  +-- client / backend
  +-- topic / payload
  +-- device / mapping
  +-- area
  +-- runtime handle / ID
       |
       v
APPLICATION CALLBACK
```

Topics and payloads are valid only during the synchronous callback. Consumers that need to retain them must make copies.

## 13. Security Bitmask Read/Write

Bit ordering belongs to the Security domain and must be shared between read and write paths.

### 13.1 Outbound State

```text
PANEL / SENSOR / ZONE STATE
             |
             v
SECURITY CODEC / HELPERS
  canonical bit order
             |
             v
STATUS WORDS / AREAS
             |
             v
BUFFER / INTROSPECTION
             |
             v
EXTERNAL PROJECTION
```

### 13.2 Inbound Command

```text
EXTERNAL COMMAND
       |
       v
ENTITY VALIDATION
       |
       v
SECURITY CODEC / HELPERS
  same canonical bit order
       |
       v
COMMAND AREA / EVENT
       |
       v
SECURITY ENGINE
       |
       v
PANEL / ZONE COMMAND
```

Frontend must not duplicate offsets, descriptors, or bit ordering.

## 14. Averages and Scaling

```text
SOURCE BUFFER VALUES
        |
        v
INPUT SCALE
        |
        v
GROUP AGGREGATION
        |
        v
OUTPUT SCALE
        |
        v
DESTINATION BUFFER AREA
        |
        v
ENTITY SCALE FOR PUBLICATION
```

Semantic relationship:

```text
published value = Buffer value * Entity::scale
Entity::scale   = 1 / outScale
```

Every division must validate its scale and denominator.

## 15. Networking and Resources

There is no single universal Communication Scheduler. Within Frontend, Web API, Bridge, and MQTT are distributed by a communication task with an internal round-robin; each engine still retains its own lifecycle. Modbus, Solar, and other protocols use separate progression criteria and coordinate shared resources when required.

```text
PROTOCOL ENGINES
  +-- Modbus
  +-- MQTT
  +-- Web API
  +-- Bridge
  +-- Solar TCP
          |
          v
+-----------------------------+
| DMNETWORKMANAGER            |
| registration, arbitration,  |
| pacing, protocol state      |
+-------------+---------------+
              |
              v
+-----------------------------+
| SOCKETMANAGER               |
| owner, socket kind, slot    |
+-------------+---------------+
              |
              v
      PLATFORM NETWORK
```

### 15.1 Slot Lifecycle

```text
PROTOCOL REQUEST
       |
       v
TRY ACQUIRE
       |
       +--> unavailable -> retry in later cycle
       |
       v
STORE OWNER AND SLOT
       |
       v
CONNECT / TRANSACT
       |
       +--> success
       +--> failure
       +--> timeout
       +--> endpoint change
       |
       v
STOP IF REQUIRED
       |
       v
RELEASE EXACT SLOT
```

Retries and recovery must distribute work over time without monopolizing the runtime.

## 16. FrontendStatus

```text
FRONTEND LIFECYCLE
       |
       v
+-------------------------------+
| FRONTENDSTATUS                |
| Enabled / Running             |
| Initialized / Connected       |
| Active / Recovering           |
| Degraded / Fault              |
+---------------+---------------+
                |
                v
CHANGE DETECTION AND PUBLICATION
```

The status word distinguishes operational state, health, and recovery phase. `Connected` is not a universal requirement for all frontends.

## 17. Recovery After Disconnection

```text
CONNECTED
   |
   v
NORMAL PUBLICATION
   |
   v
CONNECTION LOST
   |
   +--> mark disconnected
   +--> reset subscription state
   +--> reset availability state
   +--> reset discovery state
   +--> reset snapshot state
   |
   v
RECONNECT ATTEMPTS
   |
   v
CONNECTED AGAIN
   |
   v
SUBSCRIBE -> AVAILABILITY -> DISCOVERY -> SNAPSHOT
```

An initial snapshot failure must not prevent realignment after a subsequent reconnection.

## 18. Complete Flow

```text
                         PHYSICAL WORLD
                              |
                              v
                     BACKEND / DRIVER
                              |
                 +------------+-------------+
                 |                          |
                 v                          v
              BUFFER                 DMRUNTIMESTORE
                 |                          |
                 +------------+-------------+
                              |
                              v
                         EVENTMANAGER
                              |
                 +------------+-------------+
                 |                          |
                 v                          v
          DOMAIN ENGINES              AUTOMATION
                 |                          |
                 +------------+-------------+
                              |
                              v
                   SHARED STATE / COMMANDS
                              |
               +--------------+---------------+
               |                              |
               v                              v
       INTROSPECTION / SEMANTICS       OWNER / BACKEND OUTPUT
               |                              |
               v                              v
       EXTERNAL PROJECTIONS              PHYSICAL WORLD
```

## 19. Data Flow Invariants

The system must maintain the following invariants:

- Buffer is authoritative for shared numeric area state;
- RuntimeStore is authoritative for shared typed state;
- technical state belongs to its owning engine;
- EventManager decouples production and consumption;
- Introspection describes without owning;
- Semantic Resolver interprets without encoding protocols;
- frontends project state without owning application logic;
- external commands pass through validation and the owning domain;
- codecs and bit ordering are not duplicated;
- sockets and connections have explicit owners and lifecycles;
- retries and recovery do not block the main loop;
- snapshots and subscriptions are realigned after reconnection.

## 20. Checklist for New Flows

Before introducing a new data flow, verify:

- [ ] source identified;
- [ ] data owner defined;
- [ ] type and scale declared;
- [ ] Buffer or RuntimeStore chosen correctly;
- [ ] technical state separated from application state;
- [ ] validation before publication;
- [ ] events produced only when necessary;
- [ ] consumers and source IDs documented;
- [ ] requested commands distinguished from confirmed state;
- [ ] read/write access checked;
- [ ] codec shared between reading and writing;
- [ ] recovery after errors or disconnection;
- [ ] network resources acquired and released;
- [ ] diagnostics available;
- [ ] no direct dependency on frontend from domain engines.

## 21. Fundamental Rule

> **Buffer is authoritative for numeric areas. RuntimeStore is authoritative for typed variables. EventManager propagates changes. Engines decide. Introspection describes. Semantic Resolver interprets. Orchestrators govern lifecycles. Protocols transport data without owning application logic.**

**DOMOMANAGER**  
**DATA FLOW**  
**ACQUIRE. VALIDATE. PUBLISH. DECIDE. ACT. OBSERVE.**

### 12.4 From External Data to AEE Synchronization

Data received from MQTT or Web API does not automatically enter AEE. It first reaches its operational destination.

```text
MQTT MESSAGE
    |
    v
MAPPING / APPLICATION CALLBACK
    |
    +--> BUFFER AREA
    |
    +--> RUNTIME STORE

WEB API RESPONSE
    |
    v
RESPONSE CALLBACK
    |
    +--> BUFFER AREA
    +--> RUNTIME STORE
    +--> DOMAIN SERVICE
```

If the updated destination is a configured AEE source, the path continues:

```text
BUFFER CHANGE
    |
    v
DMAEE
    |
    v
AEE VARIABLE + CHANGE TRACKING
    |
    v
BRIDGE TRANSMISSION
```

This separation allows MQTT and Web API to be used without Bridge, and Bridge to be used without requiring every local datum to become a synchronized variable.

### 15.2 Adapter Status

The transport interface describes a common contract, but implementations do not all provide the same coverage:

| Adapter | Documented status | Main model |
|---|---|---|
| UDP | Operational for Bridge | `send/receive` |
| HTTP | Operational for requests | `request/callback` |
| MQTT adapter | Placeholder | Not operational as a Bridge transport |

The MQTT client used by MQTT and Home Assistant integrations is a subsystem distinct from `MqttAdapter`. The similar name does not imply that the generic adapter is the transport actually used by Bridge.
