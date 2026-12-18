[Documentation index](../README.md) | [English project README](../../README.md)

# DomoManager - File and Module Dependencies

## 1. Purpose

This document describes three distinct categories of dependencies:

1. **Physical compilation dependencies**, expressed primarily through `#include` directives;
2. **Architectural dependencies**, meaning the knowledge permitted between modules;
3. **Runtime dependencies**, meaning the services and objects that must be available during execution.

These three views are not equivalent. A file may include another without owning its lifecycle; likewise, a component may receive an interface at runtime without directly depending on its concrete implementation.

The goal is not to minimize the number of includes, but to maintain dependencies that are:

- understandable;
- predominantly unidirectional;
- consistent with ownership;
- free of unnecessary cycles;
- verifiable in the repository;
- compatible with an embedded runtime.

> **Files, classes, engines, and architectural services must be represented in separate views.**

## 2. Conventions

The document uses the following notation:

```text
A --> B     A depends on B
A ..> B     runtime or contract dependency
A o-- B     A aggregates B without necessarily owning its storage
A *-- B     A owns B lifecycle
```

The file names are shown with extensions consistent with the corpus under examination. Where the repository uses `.cpp` files as includable units with guards or `#pragma once`, the document retains the actual filename rather than inventing a corresponding `.hpp`.

## 3. Physical File View

### 3.1 Entry Point and Composition Root

```text
DomoManager.ino
  |
  +--> DMFrontend.*
  +--> DMSetup.cpp
  +--> DMPlatform.hpp
  +--> DMLogger.*
```

Responsibilities:

- `DomoManager.ino` contains the Arduino entry point and final configuration;
- `DMSetup.cpp` composes areas, devices, engines, and frontends;
- `DMPlatform.hpp` abstracts Opta- and ESP32-specific hardware;
- the frontend starts and coordinates the configured system.

The entry point must not duplicate initialization owned by the runtime or platform backend.

### 3.2 Core and Runtime

```text
DMRuntime.hpp
  |
  +--> DMModbus.hpp
  +--> DMNetwork.*
  +--> DMAutomationBuilder.*
  +--> DMDeclares.h
  +--> DMHotStandby.hpp
  +--> DMPlatform.hpp
  +--> DMLogger.*

DMPLC.hpp
  |
  +--> device abstractions
  +--> DeviceManager
  +--> DeviceProfiles
  +--> area mappings
```

The **Physical I/O Manager** owns polling, debounce, and event publication for local I/O.

`DMRuntime.hpp` aggregates the operational cycle, but must not absorb the internal logic of protocols or domain engines.

### 3.3 Shared State

```text
Buffer engine
  +--> numeric areas
  +--> timestamps
  +--> change tracking
  +--> virtual areas

DMRuntimeStore.hpp
  +--> typed entries
  +--> static text pool
  +--> access control
  +--> dirty tracking
  +--> integrity validation
```

Buffer and RuntimeStore are complementary:

```text
Buffer          : area   --> long
RuntimeStore    : handle --> typed value
```

Neither must depend on the frontends that publish a projection of its state.

### 3.4 Structural and Semantic Model

```text
DMIntrospection.hpp
  |
  +--> configuration references
  +--> Buffer
  +--> DMRuntimeStore.hpp
  +--> DeviceProfiles
  +--> Automation
  +--> domain registrations

DMSemanticResolver.hpp
  |
  +--> DMIntrospection.hpp
  +--> semantic dictionary
```

The permitted direction is:

```text
CONFIGURATION / RUNTIME OBJECTS
              |
              v
      DMIntrospection.hpp
              |
              v
    DMSemanticResolver.hpp
```

The semantic resolver must not depend on MQTT clients or Home Assistant payloads.

### 3.5 MQTT and Home Assistant

```text
DMMQTT.hpp
  +--> MQTT client library
  +--> frontend MQTT configuration
  +--> normalized inbound message
  +--> backend implementations

DMHomeAssistant.hpp
  +--> DomoIntrospection model
  +--> semantic metadata
  +--> RuntimeStore metadata
  +--> MQTT topic and payload generation

DMHAOrchestrator
  +--> DMHomeAssistant
  +--> transport callbacks
  +--> Buffer command routing
  +--> RuntimeStore command routing
  +--> connection lifecycle
```

The publication path is:

```text
BUFFER / RUNTIME STORE
          |
          v
    INTROSPECTION
          |
          v
  SEMANTIC RESOLVER
          |
          v
 DMHOMEASSISTANT
          |
          v
  MQTT TRANSPORT
```

The command path is:

```text
MQTT BROKER
    |
    v
TRANSPORT CALLBACK
    |
    v
DMHA ORCHESTRATOR
    |
    +--> validate area ------> Buffer / EventManager
    |
    +--> validate runtime ---> DMRuntimeStore
```

### 3.6 Web API and Access Control

```text
DMWebAPI.hpp
  +--> HTTP client/server state machines
  +--> request queue
  +--> response correlation
  +--> authentication
  +--> parsers

DMWebAPIDefs.hpp
  +--> DMWebAPI.hpp contracts
  +--> device profiles
  +--> AccessControlService
  +--> Fanvil / AxessTMC / Reolink definitions
```

Application definitions may depend on the Web API engine. The generic engine must not depend on concrete application profiles.

### 3.7 Security and Wired Sensors

```text
DMIntrusion.hpp
  +--> AlarmPanelInterface
  +--> partitions
  +--> zones
  +--> events and diagnostics

DMWiredSensors.hpp
  +--> wired channel engine
  +--> debounce
  +--> startup inhibit
  +--> zone aggregation
  +--> AlarmBitmaskManager
```

The Security domain owns:

- bitmask codecs;
- status words;
- commands;
- zone and partition semantics.

Frontends consume these contracts without replicating the bit maps.

### 3.8 Power, Weather, HVAC, and Solar

```text
DMPower.hpp
  +--> PowerSupervisor
  +--> thresholds and hysteresis
  +--> alarm state
  +--> diagnostics

DMWeather.hpp
  +--> acquisition readers
  +--> moving averages
  +--> day/night hysteresis
  +--> weather events

DMHVAC.hpp
  +--> HeatPumpController
  +--> zones and setpoints
  +--> ACS / defrost / anti-legionella

DMSolarInverter.hpp
  +--> UART transport
  +--> TCP transport
  +--> command discovery
  +--> paced polling
  +--> inverter snapshot
```

These engines depend on the necessary foundation services, not on the frontends that expose their state.

### 3.9 Platform and Networking

```text
DMPlatform.hpp
  +--> Arduino core
  +--> platform-specific GPIO
  +--> RTC support
  +--> Wire / expander
  +--> status LEDs

DMPlatformNetwork.hpp
  +--> Ethernet backend
  +--> W5500 on ESP32
  +--> network recovery
  +--> TCP client/server factories

DMPlatformModbus.hpp
  +--> ArduinoModbus
  +--> common Modbus API

DMNetworkManager
  +--> protocol registration
  +--> arbitration and pacing
  +--> protocol state
  +--> SocketManager
```

The platform backend must remain below the runtime and application protocols.

## 4. Architectural Layers

```text
LAYER 0 - PLATFORM
  Arduino core
  DMPlatform
  DMPlatformNetwork
  DMPlatformModbus

LAYER 1 - FOUNDATION
  DMDeclares
  DMLogger
  common types
  base utilities
  time primitives

LAYER 2 - STATE AND RESOURCES
  Buffer
  DMRuntimeStore
  EventManager
  DeviceProfiles
  DeviceManager
  DMNetworkManager
  SocketManager

LAYER 3 - BACKEND AND PROTOCOL ENGINES
  Modbus
  Physical I/O
  RS485
  Bridge
  MQTT
  Web API
  Solar transports

LAYER 4 - DOMAIN LOGIC
  Automation
  Security
  HVAC
  Power
  Weather
  Solar model
  Averages
  Access Control

LAYER 5 - STRUCTURAL AND SEMANTIC MODEL
  DomoIntrospection
  DomoSemanticResolver

LAYER 6 - FRONTEND ORCHESTRATION
  DMHomeAssistant
  DMHAOrchestrator
  frontend engines
  lifecycle coordinators

LAYER 7 - COMPOSITION AND APPLICATION
  DMSetup
  DomoManager entry point
  installation configuration
```

The layers describe architectural direction; they do not require a separate file for each layer.

## 5. Permitted Dependency Direction

```text
APPLICATION / COMPOSITION
            |
            v
FRONTEND ORCHESTRATION
            |
     +------+------+----------------+
     |             |                |
     v             v                v
DOMAIN LOGIC    MODEL         PROTOCOL ENGINES
     |             |                |
     +------+------+----------------+
            |
            v
STATE / EVENTS / RESOURCES
            |
            v
FOUNDATION / PLATFORM
```

Rules:

- upper layers may depend on lower-layer contracts;
- domain engines do not depend on Home Assistant;
- frontends do not own the internal semantics of domains;
- Introspection observes authorized references without owning the engines;
- Semantic Resolver depends on the structural model;
- Buffer and RuntimeStore do not depend on publication protocols;
- the platform backend does not depend on installation configuration.

## 6. Architectural Dependencies Between Modules

### 6.1 State and Runtime

```text
DMRuntime *-- EventManager
DMRuntime *-- PhysicalIOManager
DMRuntime *-- runtime task table
DMRuntime o-- Buffer
DMRuntime o-- DeviceManager
DMRuntime o-- DMNetworkManager
DMRuntime o-- TimeManager
DMRuntime o-- AutomationEngine
```

`DMRuntime` coordinates these components, but actual storage ownership may belong to the composition root or main manager.

### 6.2 Introspection

```text
DomoIntrospection ..> Buffer
DomoIntrospection ..> DMRuntimeStore
DomoIntrospection ..> DeviceProfiles
DomoIntrospection ..> AutomationEngine
DomoIntrospection ..> domain configuration
DomoSemanticResolver --> DomoIntrospection
Diagnostics --> DomoIntrospection
DMHomeAssistant --> DomoIntrospection
```

Introspection produces a structural read-only view. It does not directly command the observed domains.

### 6.3 Networking

```text
ProtocolEngine ..> DMNetworkManager
ProtocolEngine ..> SocketManager
DMNetworkManager *-- protocol runtime state
SocketManager *-- socket ownership table
PlatformNetwork --> Ethernet implementation
```

Whoever acquires a socket must retain its owner and slot, then release it according to the protocol lifecycle.

## 7. Runtime Dependencies

Runtime dependencies express availability, not necessarily direct inclusion.

### 7.1 DMRuntime

During execution it requires valid references to:

- DomoManager;
- TimeManager;
- DeviceManager;
- DMNetworkManager;
- IpManager;
- Buffer;
- LedController;
- DeviceProfiles;
- configuration.

### 7.2 Home Assistant

The orchestrator requires:

- valid MQTT transport;
- connection state;
- resolved Introspection model;
- callbacks to Buffer/EventManager;
- RuntimeStore for runtime entities;
- consistent metadata and topics.

### 7.3 Modbus TCP

The Modbus runtime requires:

- platform Modbus client;
- IP manager;
- DeviceManager;
- Buffer;
- DMNetworkManager;
- SocketManager owner and slot;
- current timestamp.

### 7.4 Web API

The Web API engine requires:

- TCP client or server;
- device configurations;
- request queue and state;
- timeouts;
- application callbacks;
- network arbitration when resources are shared.

## 8. Dependencies to Avoid and Prefer

### 8.1 Avoid

```text
HVAC                 --> MQTT implementation
Power                --> Home Assistant internals
Security             --> duplicated frontend bit tables
DMHomeAssistant      --> installation-specific AREA_* constants
DomoIntrospection    --> MQTT payload encoding
DMRuntimeStore       --> DMHAOrchestrator
Buffer               --> frontend engines
Logger               --> domain engines
Platform backend     --> installation configuration
Protocol engine A    --> private state of protocol engine B
```

### 8.2 Prefer

```text
HVAC                 --> Buffer / domain contracts
Security             --> Buffer / EventManager / Security codec
Power                --> Buffer / callbacks / domain contracts
Home Assistant       --> Introspection / semantic model
MQTT command         --> Orchestrator --> Buffer or RuntimeStore
Diagnostics          --> read-only views
Cross-engine signal  --> state, event or shared interface
Network protocol     --> DMNetworkManager / SocketManager
```

## 9. Anti-Circular Dependency Rule

Lateral collaboration must pass through:

- Buffer;
- RuntimeStore;
- EventManager;
- common interfaces;
- callbacks;
- read-only Introspection;
- authorized orchestration services.

An engine must not include another engine merely to access its private state.

When an include cycle appears, check, in order:

1. whether the dependency is truly necessary;
2. whether a forward declaration is sufficient;
3. whether the contract should be extracted into a common type;
4. whether collaboration should take place through an event;
5. whether either module violates the other's ownership.

## 10. Cross-Cutting Services

Cross-cutting services include:

- TimeManager;
- Logger;
- Diagnostics;
- Watchdog;
- DMNetworkManager;
- SocketManager;
- FrontendStatus;
- Hot Standby.

Being cross-cutting does not authorize arbitrary reverse dependencies. A common service must depend on stable contracts or read-only views, not on concrete domain-engine implementations.

## 11. Verification of Physical Dependencies

The physical diagram must be periodically regenerated from the repository's actual `#include` directives.

The verification procedure must:

1. collect all source and header files;
2. extract local `#include` directives;
3. normalize extensions and aliases;
4. distinguish system includes from project includes;
5. detect missing files;
6. construct the directed graph;
7. identify cycles and strongly connected components;
8. compare the physical graph with the permitted layers.

Unverified names must not be presented as existing files. They may appear only as explicitly labeled architectural components.

## 12. Checklist for New Files

Before adding a new file or module, verify:

- [ ] name consistent with the domain;
- [ ] single responsibility;
- [ ] identified architectural layer;
- [ ] minimal and justified local includes;
- [ ] no dependencies on upper layers;
- [ ] forward declarations used where sufficient;
- [ ] storage ownership defined;
- [ ] application state separated from technical state;
- [ ] runtime dependencies documented;
- [ ] network and socket resources declared;
- [ ] diagnostics available;
- [ ] no duplicated maps;
- [ ] no installation-specific IDs in generic modules;
- [ ] compatibility with intended platforms.

## 13. Summary

DomoManager must maintain three coherent but separate views:

- the **physical graph**, derived from includes;
- the **architectural graph**, derived from responsibilities;
- the **runtime graph**, derived from references and services required during execution.

The final principle is:

> **A module may depend on the system's foundations, but must not know the details of higher-level or lateral modules when collaboration can take place through shared state, events, Introspection, or dedicated interfaces.**

---

**DOMOMANAGER**  
**FILE AND MODULE DEPENDENCIES**  
**UNIDIRECTIONAL. EXPLICIT. VERIFIABLE.**

## Additional Technical Details

#### 3.6.1 AEE, Bridge, and Adapters

The repository files for the synchronization subsystem include:

```text
DMAEE.hpp
  +--> AEE definitions
  +--> Buffer / GenericSensor / Function
  +--> application of updates

DMAEECore.hpp
  +--> AEEVariable
  +--> AEEManagement
  +--> AEERegistry
  +--> AEEProtocol

DMBridge.hpp
  +--> AEERegistry
  +--> AEEProtocol
  +--> ICommandTransport
  +--> handshake / schema / ACK / retry

DMAdapterUDP.hpp
  +--> DMNetworkManager
  +--> SocketManager
  +--> Ethernet or Wi-Fi UDP backend
```

The permitted architectural dependency is:

```text
LOCAL SOURCES --> DMAEE --> AEE REGISTRY --> DMBridge --> ICommandTransport
```

`DMAdapters.hpp` contains implementations with different levels of completeness. `HttpAdapter` implements the request/response model; `UdpAdapter` implements the send/receive model used by Bridge; `MqttAdapter` is still a placeholder and must not be presented as an operational Bridge transport.

This distinction matters in physical diagrams: the presence of a common interface does not prove that every adapter implements all operations.
