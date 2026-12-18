[Documentation index](README.md) | [Italian original](../it/2_PANORAMICA.md)

# DomoManager - General System Overview

## 1. Introduction

DomoManager is not simply firmware, a hub, or a gateway. It is an **embedded runtime for residential infrastructure**, designed to govern the home as a unified system.

Its task is not merely to connect different devices. The system must be capable of:

- acquiring information from the physical world;
- representing the home's application state;
- evaluating conditions;
- making decisions;
- controlling devices and actuators;
- coordinating automations;
- managing climate control, energy, and security;
- integrating external systems;
- diagnosing its own behavior.

The fundamental philosophy is:

> **Home automation should not be a collection of smart devices, but a coherent system that acquires, interprets, decides, and acts.**

DomoManager is designed to be deterministic, non-blocking, robust, modular, extensible, readable, diagnosable, local-first, embedded-first, and aware of hardware resources.

Each component must have a precise responsibility. Every shared piece of information must have a coherent representation. Every significant decision must be reconstructible.

## 2. General Model

The architecture can be described through distinct but coordinated domains:

```text
PHYSICAL WORLD
      |
      v
+-------------------+
|      BACKEND      |
| Device / Modbus   |
| Local I/O / RS485 |
+---------+---------+
          |
          v
+-------------------+       +-------------------+
|      BUFFER       |       |   RUNTIME STORE   |
| Numeric app state |       | Typed app state   |
+---------+---------+       +---------+---------+
          |                           |
          +-------------+-------------+
                        |
              +---------+---------+
              |                   |
              v                   v
       RUNTIME / TASKS       AUTOMATION
              |                   |
              +---------+---------+
                        |
                        v
             FRONTEND / INTEGRATION
                        |
          +-------------+-------------+
          |             |             |
          v             v             v
        MQTT         WEB API        BRIDGE
```

Cross-cutting services operate around these domains:

- TimeManager;
- diagnostics;
- watchdog;
- resource management;
- networking;
- Hot Standby, when enabled.

The main flow can be summarized as:

**Acquisition → shared state → processing → decision → integration → action.**

Not all data necessarily follows the same pipeline. The various engines retain their own lifecycles and technical state, while sharing common contracts, access rules, and observability models.

## 3. Physical World

The first layer is the physical reality of the installation:

- sensors;
- digital and analog inputs;
- actuators;
- pumps and valves;
- fan coils;
- electrical loads;
- Modbus devices;
- RS485 devices;
- Ethernet devices;
- RTC;
- wireless devices, where useful.

The backend acquires information from this layer and translates system decisions into hardware operations.

Hardware configuration must have an explicit owner. Initialization of pins, buses, expanders, and peripherals must not be duplicated between the entry point, runtime, and drivers.

## 4. Backend

The backend connects the physical world to the home's software model.

It mainly includes:

- Device Manager;
- Modbus engine;
- local I/O;
- RS485 protocols;
- device management;
- error detection;
- retries and timeouts;
- priorities and pacing;
- cooldown and temporary exclusion;
- network resource coordination.

Its responsibility is:

> **Acquire, validate, and publish physical-world state without embedding the home's application logic.**

The driver knows the device and protocol. It must not decide why a domestic function should be activated.

## 5. Shared State Model

### 5.1 Buffer

Buffer is the authoritative source of **shared numeric application state**.

It can represent:

- temperatures;
- states and commands;
- alarms;
- power and electrical measurements;
- analog values;
- bitmasks;
- security information;
- HVAC, Weather, and Power data;
- virtual areas;
- automation results and states.

Buffer also provides:

- indexed access;
- timestamps;
- change tracking;
- virtual areas;
- reverse;
- split;
- toggle;
- diagnostics of initialization and changes.

> **Buffer is the common language of shared numeric state, not a container for every piece of internal technical state.**

### 5.2 RuntimeStore

RuntimeStore complements Buffer for data that cannot properly be represented as an area → long.

It supports typed values such as:

- booleans;
- 32-bit integers;
- floating-point numbers;
- strings;
- opaque JSON documents.

The model is:

```text
BUFFER
  area -> numeric value
RUNTIME STORE
  handle -> typed value
```

RuntimeStore is suitable, for example, for identifiers, codes, text payloads, information produced by external services, and properties publishable through introspection.

It does not replace Buffer for I/O, route, toggle, split, or high-frequency real-time numeric variables.

### 5.3 Application State and Technical State

Engines may maintain internal technical state, including:

- timers and debounce;
- state machines;
- connections;
- pending requests;
- queues;
- polling cursors;
- retries and cooldowns;
- protocol snapshots;
- diagnostic counters.

The rule is:

- **shared application state** must be exposed through Buffer or RuntimeStore;
- **internal technical state** remains encapsulated in the owning component, but must be diagnosable when it affects operation.

## 6. Events and Change Propagation

The runtime uses an event model to decouple the production and consumption of changes.

Sources may include:

- Modbus;
- physical I/O;
- route;
- toggle;
- split;
- automations;
- MQTT;
- internal commands.

Changes are published and processed during the normal runtime cycle, avoiding uncontrolled chains of synchronous callbacks.

This model makes it possible to:

- identify the origin of a change;
- limit the work performed in each cycle;
- separate acquisition, transformation, and consumption;
- reduce recursion and coupling;
- feed diagnostics and the watchdog.

## 7. TimeManager

Time is a fundamental dimension of the architecture.

TimeManager provides the time reference for:

- timestamps;
- scheduling;
- timeouts;
- retries;
- cooldowns;
- automations;
- HVAC and domestic hot water (DHW);
- security;
- Power;
- events;
- diagnostics.

The system must know:

- what the state is;
- when it was detected;
- how long it has persisted;
- when the last transition occurred.

> **TimeManager is the runtime's metronome.**

Actual time sources depend on the platform and configuration. This overview does not assume that RTC, NTP, and peer synchronization are always active at the same time.

## 8. Runtime and Scheduling

DomoManager does not use one uniform scheduler for every subsystem.

Depending on the component, coordination uses:

- weighted tasks and rotation;
- time intervals;
- callbacks;
- enable conditions;
- cycle prerequisites;
- pacing;
- state machines;
- resource availability.

The runtime coordinates:

- acquisition of local I/O;
- the Modbus cycle;
- event processing;
- split;
- automations;
- activity loop;
- asynchronous scheduler;
- watchdog;
- diagnostic updates.

The goal is to ensure progress, separation of responsibilities, and predictable cycles.

## 9. Automation Engine

Automation Engine is the system's behavioral layer.

```text
STATE + CONDITIONS + TIME
           |
           v
        DECISION
           |
           v
         ACTION
```

It supports concepts such as:

- scenes;
- threshold rules;
- trends;
- bitmasks;
- multiple conditions;
- time-based rules;
- sequences;
- composite rules;
- JSON definitions;
- validation.

Automation Engine operates on the state model, not on the details of the physical protocol.

This separates:

- **how the device works**;
- **why the system decides to use it**.

## 10. Application Engines

Application engines implement specific functional domains. Not all are necessarily enabled in every configuration.

### 10.1 HVAC

The HVAC domain includes:

- heat pumps;
- zones;
- setpoints;
- fan coils;
- circulation;
- domestic hot water;
- defrosting;
- three-way valves;
- anti-legionella cycles;
- protections related to open windows and doors.

### 10.2 Power and Power Supervisor

The Power domain includes energy management and supervision, such as:

- loads;
- power limits;
- priorities;
- load connection and disconnection recommendations;
- main voltage supervision;
- fault and power supply inputs;
- battery operation;
- thresholds with hysteresis;
- alarms and diagnostics.

Available functions depend on the concrete configuration and must not be confused with planned but inactive features.

### 10.3 Weather

The Weather domain manages:

- temperature;
- wind;
- rain;
- brightness;
- moving averages;
- day/night transitions;
- weather events;
- alarms with debounce.

### 10.4 Security and Intrusion

The Security domain includes:

- wired sensors;
- alarm channels;
- zones;
- state aggregation;
- bitmasks;
- tamper and trouble;
- partitions;
- bypass;
- events and audit trails;
- alarm panel diagnostics.

### 10.5 AEE and Bridge

The AEE domain manages synchronizable variables, transfer directions, schema, and application of updates.

Bridge coordinates:

- peer availability;
- acknowledgements and retransmission;
- alignment;
- initial snapshot;
- schema transfer;
- multiframe communication.

### 10.6 Access Control and Web API

Access Control coordinates:

- readers;
- code normalization;
- authorization;
- associated relays;
- correlated runtime state.

Web APIs provide non-blocking HTTP clients and servers, device profiles, bounded queues, response parsing, and webhooks.

### 10.7 Solar Inverter

The Solar subsystem supports UART and TCP transports, command discovery, asynchronous polling, pacing, structured snapshots, and diagnostics for configured inverters.

## 11. Frontend, Introspection, and Semantics

Frontend is not merely a transport. It coordinates the presentation and integration of state toward external systems.

The conceptual chain is:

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
 FRONTEND INTEGRATIONS
```

Introspection builds a model of entities, relationships, and sources. Semantic Resolver adds classification, units, device class, state class, access, and functional groups.

This model can be used by frontends, including Home Assistant, without manually duplicating the entire configuration.

## 12. MQTT and Home Assistant

The MQTT layer normalizes inbound messages and supports different backends.

It can manage:

- numeric mappings;
- text mappings;
- raw messages;
- Zigbee2MQTT;
- Home Assistant commands;
- commands targeting Buffer;
- commands targeting RuntimeStore.

Home Assistant integration includes:

- discovery;
- availability;
- command subscriptions;
- state publication;
- initial snapshots;
- entities derived from introspection.

MQTT and Home Assistant remain integration layers. They do not become owners of application logic.

## 13. Communication Layer

DomoManager can communicate through:

- MQTT;
- HTTP;
- Modbus TCP;
- Modbus RTU;
- RS485;
- UDP;
- AEE Bridge;
- dedicated inverter transports.

Communication is coordinated by specific engines, orchestrators, pacers, schedulers, and state machines. There is no universal scheduler through which every protocol must pass. In the current Frontend model, however, Web API, Bridge, and MQTT share a communication task that advances them in round-robin order; Modbus, Solar, and other subsystems retain their own progression criteria.

```text
APPLICATION STATE
       |
       v
ORCHESTRATORS / ENGINES
       |
 +-----+------+--------+--------+
 |            |        |        |
 v            v        v        v
MQTT        WEB API  MODBUS   BRIDGE
```

The fundamental principle is:

> **The home must continue processing its own state even when an external integration is slow or temporarily unavailable.**

## 14. Networking and Resource Management

On embedded platforms, CPU, RAM, sockets, buses, connections, and bandwidth are limited resources.

Network management includes:

- protocol ownership;
- arbitration;
- pacing;
- operational status;
- timeouts;
- retries;
- socket manager;
- persistent connections where useful;
- explicit resource release.

Where possible, the runtime must avoid:

- unnecessary simultaneous connections;
- uncontrolled retries;
- excessive timeouts;
- monopolization of the cycle;
- avoidable recurring allocations;
- failure to release sockets.

> **Every limited resource must have an owner, a lifecycle, and diagnostics.**

## 15. Diagnostics

Diagnostics is a structural part of the architecture.

It may cover:

- Buffer and RuntimeStore;
- tasks and scheduler;
- communications;
- devices;
- Modbus and RS485;
- RTC;
- automations;
- security;
- HVAC;
- Power and Weather;
- watchdog;
- monitored areas;
- network resources;
- introspection and the semantic model.

It must distinguish among:

```text
LOGIC ERROR
DEVICE ERROR
TIMEOUT OR RETRY
SLOW TASK
SLOW COMMUNICATION
EXHAUSTED RESOURCE
LACK OF PROGRESSION
INCONSISTENT CONFIGURATION
```

> **A reliable system must not merely work. It must be able to explain when, where, and why it does not work.**

## 16. Watchdog and Runtime Protection

The watchdog detects anomalous conditions such as:

- blocking;
- overload;
- instability;
- inactivity;
- abnormal execution times.

The watchdog does not replace diagnostics:

- diagnostics explains the problem;
- the watchdog protects the system when progression is no longer reliable.

Reactions must be proportionate to severity and observable in logs.

## 17. Hot Standby

DomoManager includes redundancy mechanisms aimed at operational continuity.

```text
      CLUSTER
         |
   +-----+-----+
   |           |
   v           v
 MASTER       SLAVE
 ACTIVE       READY
```

Synchronization may include:

- heartbeat;
- master/slave roles;
- failover and failback;
- state;
- process data;
- timestamps.

The actual implementation depends on the platform and subsystem. Redundancy must prevent uncontrolled concurrent execution of operational functions.

## 18. Example of Cooperation Between Domains

A weather event can pass through several layers without creating direct dependencies between engines:

```text
WEATHER
  | detects rain
  v
SHARED STATE / EVENT
  |
  +------------+
  |            |
  v            v
SECURITY    AUTOMATION
  |            |
  +------+-----+
         |
         v
      DECISION
         |
         v
      ACTUATOR
```

Weather must not know the actuator's protocol. Security must not embed HVAC logic. Automation must not directly control the Modbus or MQTT transport.

Shared state, events, and runtime provide the common language.

## 19. System Growth

Introducing a new engine should mainly require:

- defining its responsibility and owner;
- defining shared application state;
- choosing between Buffer and RuntimeStore;
- implementing internal technical state;
- integrating with events and runtime;
- integrating with time services;
- integrating diagnostics;
- optionally integrating frontend or communication;
- validating required resources.

A new component must not introduce a parallel model incompatible with the rest of the system.

Modularity does not create islands. It allows modules to evolve while maintaining the same architectural language.

## 20. Complete Cycle

Overall operation can be summarized as:

```text
PHYSICAL WORLD
      |
      v
  ACQUISITION
      |
      v
BUFFER / RUNTIME STORE
      |
  +---+-------------+
  |                 |
  v                 v
LOGIC          AUTOMATION
  |                 |
  +--------+--------+
           |
           v
        DECISION
           |
           v
ORCHESTRATOR / PROTOCOL
           |
           v
        ACTUATOR
           |
           v
     PHYSICAL WORLD
```

The cycle is not simply input → output, but a continuous sequence of:

**Acquisition → representation → processing → decision → action → observation.**

## 21. The Home as an Organism

DomoManager can be described through two complementary metaphors:

- architecturally, it is the **operating system of the home**;
- functionally, it is its **nervous system**.

In this representation:

- devices are the organs;
- the backend is the sensory system;
- Buffer and RuntimeStore form the circulation of state;
- TimeManager sets the rhythm;
- runtime and scheduler coordinate activities;
- Automation produces behavior;
- engines perform specialized functions;
- Communication Layer forms the peripheral nervous system;
- diagnostics acts like an immune system;
- the watchdog represents a safety reflex;
- Hot Standby adds redundancy.

Every part has a responsibility, but no single part represents the entire system.

## 22. Final Architectural Principle

The architecture can be summarized as follows:

> **The physical world produces data. The backend acquires it. Buffer and RuntimeStore represent shared state. Runtime, logic, and automations process it. Orchestrators translate decisions into the required protocols. Diagnostics makes the entire cycle observable.**

Everything must follow the same criteria:

- determinism;
- non-blocking operation;
- modularity;
- explicit ownership;
- coherent state;
- traceability;
- diagnostics;
- local-first;
- embedded-first;
- resource awareness.

Complexity does not need to be eliminated. It must be **governed by the architecture**.

**DOMOMANAGER**  
**GENERAL SYSTEM OVERVIEW**  
**DETERMINISTIC. NON-BLOCKING. DIAGNOSABLE.**

### 12.1 How MQTT, Web API, AEE, and Bridge Cooperate

These subsystems cooperate without depending directly on one another.

- **MQTT** translates topics and payloads into normalized messages primarily associated with Buffer areas or RuntimeStore entries.
- **Web API** handles the HTTP exchange, interprets the response, and delivers it to an application callback. The callback decides whether to update Buffer, RuntimeStore, or a domain service.
- **AEE** projects explicitly configured sources, such as Buffer areas, generic sensors, or functions, into typed variables.
- **Bridge** transfers AEE schemas and changes between nodes, adding sessions, acknowledgements, retransmission, and peer monitoring.

The most common path is therefore:

```text
MQTT / WEB API
       |
       v
BUFFER / RUNTIME STORE / SERVICE
       |
       +--> local logic and automations
       |
       +--> DMAEE --> AEE REGISTRY --> BRIDGE  [when configured]
```

AEE is not a universal repository for external protocols. It is a selective view of the state that needs to be synchronized.
