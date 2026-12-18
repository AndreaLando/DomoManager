[Documentation index](README.md) | [Italian original](../it/3_ARCHITETTURA.md)

# DomoManager - Detailed Technical Architecture

## 1. Purpose

DomoManager is an embedded runtime for residential infrastructure. Its architecture separates:

- physical acquisition;
- shared application state;
- internal technical state;
- event propagation;
- application logic;
- automation;
- structural and semantic modeling;
- external integration and communication;
- diagnostics and runtime protection.

The fundamental principle is:

> **Each component must know its responsibility, permitted dependencies, execution timing, owned resources, and how to make its behavior observable.**

This architecture does not require every subsystem to use the same internal mechanism. Instead, it requires consistent contracts, explicit ownership, and separation of responsibilities.

## 2. General Architectural Model

```text
PHYSICAL WORLD
     |
     v
+----------------------------------+
|             BACKEND              |
| Device Manager / Modbus / I/O    |
| RS485 / drivers / field protocols|
+----------------+-----------------+
                 |
                 v
+-------------------------------+     +-------------------------------+
|            BUFFER             |     |        RUNTIME STORE          |
| shared numeric state          |     | shared typed state            |
| area -> long                  |     | handle -> typed value         |
+---------------+---------------+     +---------------+---------------+
                |                                     |
                +------------------+------------------+
                                   |
                                   v
+---------------------------------------------------------------------+
|                         EVENT / RUNTIME LAYER                       |
| EventManager / weighted tasks / scheduler / timing / watchdog      |
+----------------------+----------------------+-----------------------+
                       |                      |
                       v                      v
              +----------------+      +-------------------+
              | DOMAIN ENGINES |      | AUTOMATION ENGINE |
              +--------+-------+      +---------+---------+
                       |                        |
                       +------------+-----------+
                                    |
                                    v
                      BUFFER / RUNTIME STORE
                                    |
               +--------------------+--------------------+
               |                                         |
               v                                         v
      +-------------------+                     +---------------------+
      |  INTROSPECTION    |                     | ORCHESTRATORS       |
      | structural model  |                     | protocol lifecycle  |
      +---------+---------+                     +----------+----------+
                |                                          |
                v                                          v
      +-------------------+                      MQTT / WEB API / BRIDGE
      | SEMANTIC RESOLVER |
      +---------+---------+
                |
                v
        EXTERNAL PROJECTIONS
```

Buffer and RuntimeStore represent shared application state through different models:

- **Buffer** governs the numeric domain of areas;
- **RuntimeStore** governs typed variables that do not naturally map to a numeric area.

Engines also maintain internal technical state where necessary. This state is not a second arbitrary source of application truth: it belongs to the component that owns its lifecycle and diagnostics.

## 3. Architectural Principles

### 3.1 Determinism

Behavior must remain predictable through:

- explicit scheduling;
- defined intervals and conditions;
- controlled timeouts and retries;
- observable states;
- predictable lifecycles;
- resource ownership;
- no implicit dependence on external services.

### 3.2 Non-Blocking Operation

Networking, MQTT, Web API, Bridge, RS485, Modbus, and dedicated drivers must advance in controlled steps where the protocol allows it.

> **No secondary service must indefinitely block the application cycle.**

The non-blocking requirement does not imply one universal scheduler. Each subsystem may use dedicated state machines, pacing, intervals, queues, or orchestrators.

### 3.3 Separation of Responsibilities

```text
Device Manager         -> devices, channels and profiles
Backend / Modbus       -> acquisition and actuation
Physical I/O Manager   -> local I/O, polling and debounce
Buffer                 -> shared numeric state
DMRuntimeStore         -> shared typed state
EventManager           -> deferred event propagation
DMRuntime              -> backend and runtime-task coordination
Automation Engine      -> declarative behavior
Domain Engines         -> Security, HVAC, Power, Solar, Weather, Averages
DomoIntrospection      -> structural model
DomoSemanticResolver   -> semantic model
DMHomeAssistant        -> Home Assistant protocol and discovery
DMHAOrchestrator       -> Home Assistant integration lifecycle
DMNetworkManager       -> network protocol coordination
SocketManager          -> socket ownership and lifecycle
Diagnostics            -> observability
Watchdog               -> detection of missing progression
```

### 3.4 Explicit Ownership

Every resource and initialization phase must have one owner.

This principle applies to:

- pins and hardware peripherals;
- buses;
- sockets;
- connections;
- queues;
- timers;
- entity registration;
- topics and subscriptions;
- shared application state;
- internal technical state.

Hardware initialization must not be duplicated among entry point, runtime, and driver. The composition root configures the system; the owning component initializes and manages the resource.

### 3.5 No Duplicated Configuration

Introspection retains references to configuration and domain objects. Communication layers must not introduce parallel maps of areas, bits, entities, or signals already described by the owning component.

### 3.6 Read/Write Symmetry

When a datum can be commanded, encoding and decoding must share the same semantics.

For bitmasks, status words, and compound commands:

- bit ordering belongs to the owning domain;
- frontend uses the domain contract;
- the external protocol does not maintain a second independent table.

### 3.7 Application State and Technical State

State is divided into two categories:

- **shared application state**, published through Buffer or RuntimeStore;
- **internal technical state**, encapsulated in the owning engine.

Examples of internal technical state include:

- debounce;
- timeouts;
- retries;
- queues;
- pending requests;
- cursors;
- connections;
- protocol snapshots;
- state-machine state.

Technical state must be exposed to diagnostics when it affects operation.

## 4. Composition Root and Initialization Lifecycle

Configuration is composed before the runtime starts. The composition root defines:

- hardware target;
- network;
- devices;
- areas;
- local I/O;
- automations;
- frontend;
- integrations;
- diagnostic parameters.

The logical lifecycle is:

```text
BOOT
  |
  v
COMPOSITION ROOT
  | build configuration
  v
FRONTEND SETUP
  | network and frontend services
  v
DOMOMANAGER SETUP
  | Buffer, devices, runtime and backend
  v
RUNTIME REGISTRATION
  | event sources, I/O, RuntimeStore, engines
  v
INTROSPECTION BUILD
  v
SEMANTIC RESOLUTION
  v
PROTOCOL / ORCHESTRATOR SETUP
  v
POWER-ON PROGRESSION
  v
NORMAL OPERATION
```

The actual order may include conditional phases depending on enabled subsystems. It must not be interpreted as a rigid pipeline identical for every configuration.

## 5. Backend, Device Manager and Physical I/O

### 5.1 Device Manager

Device Manager governs:

- programmable devices;
- profiles;
- channels;
- associations between channels and areas;
- error state;
- parked state;
- device diagnostics.

### 5.2 Modbus

The Modbus subsystem includes:

- Modbus TCP and RTU;
- IP-based selection;
- priorities;
- round-robin;
- pacing;
- resumption of interrupted reads;
- pending writes;
- persistent connections;
- timeouts;
- cooldown;
- exclusion;
- integration with DMNetworkManager and SocketManager.

A persistent connection explicitly owns:

- current IP;
- connection state;
- last activity;
- socket owner;
- assigned slot;
- release and reconnection conditions.

### 5.3 Physical I/O Manager

Physical I/O Manager handles:

- local I/O initialization;
- input polling;
- non-blocking debounce;
- event publication;
- output commands through EventManager.

Input acquisition does not arbitrarily update every consumer directly. It publishes an event processed during the normal runtime cycle.

## 6. Buffer

Buffer stores shared numeric state:

- areas;
- long values;
- timestamps;
- change tracking;
- virtual areas;
- reverse;
- write mappings;
- change frequency;
- initialization diagnostics.

Route, split, and toggle operate on the area domain but belong to their respective logic managers.

Application engines must not bypass Buffer when the datum belongs to the shared numeric domain.

Buffer must not be presented as the repository of all system state. Connections, retries, queues, and state machines remain within their owning components.

## 7. DMRuntimeStore

DMRuntimeStore manages shared variables that do not naturally fit the area → long model.

It supports:

- O(1) handles;
- textual IDs used during setup and discovery;
- BOOL;
- INT32;
- FLOAT;
- STRING32 and STRING64;
- JSON128 and JSON256;
- READ_ONLY, WRITE_ONLY, and READ_WRITE access;
- optional publication;
- declared persistence;
- sensitive flags;
- semantic metadata;
- minimum, maximum, step, and precision;
- source of the most recent write;
- revisions and dirty tracking;
- integrity checking.

Storage is static and uses a shared text pool. Handles should be retained along ordinary runtime paths, avoiding repeated lookups by ID.

Runtime entities are indexed by Introspection and can be projected onto topics:

```text
<prefix>/runtime/<id>/state
<prefix>/runtime/<id>/set
```

## 8. EventManager and Propagation

EventManager decouples event production from consumption.

Sources include, among others:

- Modbus;
- physical I/O;
- route;
- toggle;
- split;
- automations;
- internal events;
- commands from frontends.

The model is:

```text
PRODUCER
   |
   v
EVENT QUEUE
   |
   v
BOUNDED PROCESSING PER LOOP
   |
   +--> Buffer consumers
   +--> Physical outputs
   +--> Route / Toggle / Split
   +--> Frontend publication
```

Callbacks must not form uncontrolled recursive synchronous chains. The number of events processed per cycle can be limited to preserve runtime progression.

## 9. DMRuntime and Scheduling

DMRuntime coordinates:

- EventManager;
- physical I/O;
- Modbus;
- route, toggle, split, and threshold logic;
- Automation Engine;
- asynchronous scheduler;
- averages;
- watchdog;
- area diagnostics;
- application callbacks;
- backend cycle completion.

The runtime does not use just one timing model. It combines:

- weighted tasks;
- rotation counters;
- internal intervals;
- cycle prerequisites;
- callbacks;
- network pacing.

Each subsystem must declare its own progression criterion.

## 10. Automation Engine

Automation Engine supports:

- scenes;
- threshold rules;
- trends;
- bitmasks;
- multiple conditions;
- time-based rules;
- sequences;
- composite rules;
- JSON configuration;
- validation of areas and parameters.

The logical flow is:

```text
BUFFER / TIME / AVERAGES
          |
          v
      CONDITIONS
          |
          v
       DECISION
          |
          v
        ACTION
          |
          v
     BUFFER EVENT
```

Automation Engine must not need to know the actuator's concrete protocol.

## 11. Domain Engines

### 11.1 Security and Intrusion

The domain includes:

```text
Security orchestration
  +-- Wired sensors
  +-- zones and channel aggregation
  +-- alarm panel abstraction
  +-- command and status areas
  +-- event and diagnostic reporting
```

It manages:

- RT, H24, MASK, and LEN channels;
- zones;
- startup inhibit;
- arming;
- alarms;
- tamper and trouble;
- bypass;
- memory and silencing;
- communication faults;
- partitions;
- events and audit trails;
- status words and bitmasks.

The read/write path must use shared codecs and helpers belonging to the Security domain. Home Assistant and other frontends must not maintain a second bit map.

### 11.2 HVAC

The HVAC domain manages:

- zones;
- setpoints;
- temperatures;
- fan coils;
- heat pumps;
- circulation;
- domestic hot water (DHW);
- three-way valves;
- defrosting;
- anti-legionella functions;
- protections related to open windows and doors.

### 11.3 Averages

Each group:

- reads sensors according to the configured scale;
- calculates the aggregated value;
- writes to the output area according to outScale.

The semantic projection must respect the relationship:

```text
published value = Buffer value * Entity::scale
Entity::scale    = 1 / outScale
```

Divisions must be validated against zero or invalid scale values.

### 11.4 Power and Power Supervisor

The Power domain includes the functions actually configured and implemented, including:

- loads;
- limits;
- priorities;
- load connection or disconnection recommendations;
- voltage supervision;
- thresholds with hysteresis;
- 24 V status;
- faults;
- battery operation;
- additional signals;
- alarms and diagnostics.

Future or experimental functions must not be presented as operational capabilities without verified implementation.

### 11.5 Solar

The Solar subsystem includes:

- configuration of multiple inverters;
- UART or TCP transport;
- asynchronous command discovery;
- paced polling;
- structured snapshots;
- CRC;
- diagnostics;
- association with Introspection areas;
- the SOLAR semantic group.

### 11.6 Weather

The Weather domain manages:

- temperature;
- rain;
- wind;
- brightness;
- moving averages;
- day/night transitions;
- events;
- alarms with debounce.

Getters and averages must explicitly handle the state before the first valid sample.

### 11.7 AEE and Bridge

AEE manages:

- variable definitions;
- registry;
- synchronization directions;
- application of updates;
- schema serialization.

Bridge manages:

- peer monitoring;
- heartbeat;
- acknowledgements;
- retransmission;
- alignment;
- initial snapshot;
- multiframe schema transfer;
- network pacing.

### 11.8 Access Control and Web API

Access Control manages:

- readers;
- code normalization;
- authorization;
- relays;
- callbacks;
- associated RuntimeStore variables.

Web API manages:

- HTTP clients and servers;
- multiple devices;
- queued requests;
- response correlation;
- timeouts;
- authentication;
- key/value and JSON parsing;
- chunked bodies;
- webhooks.

## 12. DomoIntrospection

DomoIntrospection builds a structural view of the system without duplicating the owning configuration.

### 12.1 Context

Context aggregates references to required components, including:

- configuration;
- DeviceProfiles;
- Automation Engine;
- AEERegistry;
- Buffer;
- RuntimeStore;
- AverageCalculator;
- TimeManager;
- MQTT;
- Web API;
- HVAC;
- Averages;
- Solar.

### 12.2 Entity

Each Entity may describe:

- area;
- kind;
- origin;
- group;
- I/O type;
- references to configuration and device;
- device and channel indices;
- runtime handle and entry;
- semantic metadata;
- read/write access;
- visibility;
- structural relationships;
- provenance flags;
- scale;
- Number and Climate configuration.

### 12.3 EntityOrigin

Available origins include:

```text
AREA
DERIVED
SECURITY
HVAC
AVERAGE
SOLAR
POWER
AEE
RUNTIME
EXTERNAL_SOURCE
```

### 12.4 EntityGroup

```text
ROOT             -> DomoManager controller
PHYSICAL_DEVICE  -> physical device
SECURITY         -> security system
SOLAR            -> solar inverter
```

### 12.5 Relation

Relations describe connections such as:

- route;
- toggle;
- split;
- automation input and output;
- AEE binding;
- MQTT;
- Web API.

### 12.6 Finalization and Visibility

`finalize()` identifies technical, incomplete, or otherwise non-publishable entities.

`implementationOnly` prevents external publication while keeping the entity available in the diagnostic model.

## 13. DomoSemanticResolver

DomoSemanticResolver transforms the structural model into a publishable semantic model.

It determines:

- EntityKind;
- units;
- device class;
- state class;
- access;
- group;
- final visibility.

Resolution takes place in several passes:

- individual semantics;
- semantics derived from route, split, and toggle;
- result and statistics calculation.

The conceptual precedence order is:

- source-specific semantics;
- physical structure and relations;
- lexical label dictionary;
- UNKNOWN fallback.

The resolver must not contain installation-specific `AREA_*` IDs.

## 14. FrontendStatus

FrontendStatus represents common technical frontend state using a 16-bit word.

The defined common bits are:

```text
bit 0     Enabled
bit 1     Running
bit 2     Initialized
bit 3     Connected
bit 4     Active
bit 5     Recovering
bit 6     Degraded
bit 7     Fault
bits 8-15 Reserved
```

The class supports:

- sanitization of reserved bits;
- individual or masked updates;
- operational state;
- health state;
- change detection;
- consumption of the changed word.

Connected is not a universal requirement for `IsOperational()`, because some frontends can operate without a connected client.

## 15. Home Assistant

### 15.1 DMHomeAssistant

Responsibilities:

- MQTT Discovery generation;
- topics for areas and RuntimeStore;
- payloads and metadata;
- Device Registry;
- availability;
- state publication.

### 15.2 DMHAOrchestrator

Responsibilities:

- transport validation;
- command-topic subscription;
- connection detection;
- recovery after reconnection;
- availability;
- discovery;
- initial snapshot;
- PendingState queue;
- command routing to Buffer or RuntimeStore;
- feedback on state topics.

### 15.3 HAMQTTTransport

HAMQTTTransport adapts the orchestrator to the actual MQTT client through callbacks for:

- connection state;
- publish;
- subscribe.

The Home Assistant layer does not directly assume ownership of the MQTT client.

### 15.4 Topics

```text
<prefix>/status
<prefix>/area/<area>/state
<prefix>/area/<area>/set
<prefix>/runtime/<id>/state
<prefix>/runtime/<id>/set
```

### 15.5 Reconnection Sequence

```text
CONNECTED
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
PUBLISH INITIAL SNAPSHOT
   |
   v
PUBLISH INCREMENTAL STATES
```

Subscription, availability, discovery, and snapshot flags are reinitialized when the connection is lost.

### 15.6 Device Registry

Stable identifiers group entities under:

- DomoManager controller;
- physical devices;
- Security system;
- Solar inverters.

Secondary devices may use `via_device` to refer to the root controller.

## 16. MQTT

The MQTT layer defines a normalized inbound message that can be used by mappings, backends, and Home Assistant.

Origins include:

- raw;
- numeric mapping;
- text mapping;
- Home Assistant area command;
- Home Assistant RuntimeStore command.

The message carries:

- originating client and backend;
- topic and payload;
- device and mapping;
- normalized value;
- area;
- runtime handle and ID;
- data type and sensitivity.

Callbacks are synchronous with MQTT reception. Consumers that need to retain topics or payloads must copy them.

## 17. Communication Runtime

Communication does not pass through one universal scheduler. Frontend groups Web API, Bridge, and MQTT into a communication task with an internal round-robin, while Modbus, Solar, and other subsystems retain their own lifecycles and progression criteria.

The overall model consists of:

```text
DMNetworkManager
  +-- protocol registration
  +-- pacing and arbitration
  +-- protocol state
  +-- SocketManager
Protocol engines
  +-- Modbus
  +-- MQTT
  +-- Web API
  +-- Bridge
  +-- Solar TCP
Frontend orchestrators
  +-- Home Assistant
  +-- Security
  +-- Power
  +-- Weather
  +-- Access Control
```

Each protocol must declare:

- owner;
- interval or progression criterion;
- priority or pacing;
- timeout;
- retries;
- network resources;
- release conditions;
- diagnostics.

## 18. DMNetworkManager and SocketManager

DMNetworkManager coordinates protocols integrated with it that share network resources. It must not be interpreted as a mandatory passage for every transport: each protocol retains its own lifecycle, but must declare ownership, pacing, timeouts, and resource release.

Responsibilities include:

- protocol registration;
- arbitration;
- `tryAcquire()` and `release()`;
- protocol state;
- pacing;
- SocketManager integration.

SocketManager assigns slots to explicit owners and distinguishes socket types. A component acquiring a slot must retain its identity and release it when:

- the operation ends;
- the owner or context changes;
- the connection is lost;
- the endpoint changes;
- the specified timeout is exceeded.

## 19. Diagnostics

Diagnostics must observe:

- Buffer and RuntimeStore;
- devices and profiles;
- areas never initialized or initialized more than once;
- Introspection relations;
- UNKNOWN, hidden, and implementation-only entities;
- origin, group, and scaling;
- EventManager;
- automations and scheduler;
- Modbus and timing;
- Ethernet, protocols, and sockets;
- FrontendStatus;
- Security, HVAC, Solar, Power, and Weather;
- watchdog;
- Hot Standby.

Diagnostics must distinguish at least:

```text
CONFIGURATION ERROR
DEVICE ERROR
PROTOCOL ERROR
TIMEOUT / RETRY
DEGRADED FRONTEND
RESOURCE EXHAUSTION
SLOW TASK
MISSING PROGRESSION
STATE INCONSISTENCY
```

## 20. Watchdog

The watchdog analyzes conditions such as:

- blocked;
- overload;
- unstable;
- inactive;
- execution-time spikes.

The runtime measures relevant callbacks and cycles, updates average and maximum times, and may react to severe conditions.

The watchdog does not replace protocol error handling. It protects overall runtime progression.

## 21. Hot Standby

Hot Standby support may include:

- heartbeat;
- peer detection;
- role switching;
- failover;
- failback;
- state replication;
- process-data replication;
- time synchronization.

Implementation depends on the platform and transport. Availability of support does not imply that it is enabled in every build or configuration.

## 22. Rules for New Modules

Each new module must declare:

- responsibility;
- owner;
- application state read or produced;
- internal technical state;
- use of Buffer or RuntimeStore;
- events produced and consumed;
- scheduling or progression criterion;
- non-blocking behavior;
- timeouts, retries, and fallbacks;
- consumed resources;
- permitted dependencies;
- lifecycle;
- diagnostics;
- any Introspection and semantic model;
- any public topics or endpoints.

### Integration Checklist

Before integration, verify:

- unique ownership of initialization;
- absence of duplicated configuration;
- distinction between shared and technical state;
- validation of indices and limits;
- handling of the first sample and uninitialized state;
- absence of division by zero;
- resource release;
- recovery after disconnection;
- publication of the initial snapshot, if required;
- consistent change tracking;
- sufficient diagnostics;
- compatibility with Opta and ESP32, where required.

## 23. Summary

DomoManager separates acquisition, state, events, logic, semantics, and communication.

- Buffer governs shared numeric state;
- RuntimeStore governs shared typed state;
- EventManager governs deferred propagation;
- DMRuntime coordinates backend and tasks;
- engines own their respective domains' technical state;
- Introspection describes structure;
- Semantic Resolver produces semantics;
- orchestrators govern frontend lifecycles;
- DMNetworkManager and SocketManager govern network resources;
- diagnostics makes the entire system observable.

> **The architecture does not eliminate complexity: it gives it boundaries, owners, contracts, and observation tools.**

**DOMOMANAGER**  
**DETAILED TECHNICAL ARCHITECTURE**  
**DETERMINISTIC. NON-BLOCKING. OWNERSHIP-DRIVEN.**

### 11.7.1 AEE as a State Projection

AEE does not replace Buffer or RuntimeStore and is not the general entry point for MQTT and Web API. Its purpose is to build a typed view of sources that must be described, tracked, or transferred to another node.

Responsibilities are distributed precisely:

- **AEEManagement** creates and owns variables;
- **AEERegistry** maintains references, metadata, and change tracking;
- **DMAEE** reads configured local sources and applies typed updates;
- **AEEProtocol** serializes schema and values compatible with the transfer direction;
- **Bridge** governs the peer session and application-level reliability.

Local sources supported by the current model are BufferArea, GenericSensor, and Function. MQTT and Web API are not native AEE sources. They can, however, modify an area or service that in turn feeds an AEE variable.

```text
BUFFER AREA / GENERIC SENSOR / FUNCTION
                    |
                    v
                  DMAEE
                    |
                    v
             AEE MANAGEMENT
                    |
                    v
              AEE REGISTRY
                    |
                    v
            AEE PROTOCOL / BRIDGE
```

When AEEEngine is built from Introspection, public Buffer entities can be automatically transformed into BufferArea definitions. This automation concerns projection configuration, not data ownership: operational state remains in Buffer.

### 17.1 Frontend Communication Coordination

Frontend uses its own TaskEngine to distribute application services. Web API, Bridge, and MQTT integrations are not all executed on every iteration: a shared communication task selects one service at a time using an internal round-robin.

This choice reduces the concentration of network work while preserving three distinct lifecycles. The round-robin decides which service advances; it does not merge connections, timeouts, or state machines.

```text
TASK_COMMUNICATION
       |
       +--> Web API loop
       +--> Bridge loop
       +--> MQTT loop
       |
       +--> return to TaskEngine
```

The model must not automatically be extended to Modbus, Solar, or other transports: they continue to use their own eligibility, pacing, and arbitration criteria.
