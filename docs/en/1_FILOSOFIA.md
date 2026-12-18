[Documentation index](README.md) | [Italian original](../it/1_FILOSOFIA.md)

# DomoManager - Project Philosophy

## 1. Why DomoManager Was Created

DomoManager originated from a simple yet radical idea:

> **Home automation should not be a collection of devices that talk to one another, but a coherent system that thinks.**

For years, the home automation industry has produced fragmented solutions:

- devices tied to proprietary applications;
- incompatible protocols;
- logic duplicated across cloud services, gateways, and firmware;
- dependence on external services;
- lost or degraded functionality without Internet access;
- automations that are difficult to understand;
- non-deterministic behavior;
- insufficient diagnostics;
- state distributed among uncoordinated components.

DomoManager was created in response to this fragmentation. It does not aim to be merely a hub, gateway, bridge, firmware, or supervisory system.

DomoManager is conceived as an **operating system for the home**: a runtime environment that governs, coordinates, synchronizes, and interprets the entire domestic ecosystem as a unified system.

The goal is to build a system that is:

- deterministic;
- reliable;
- understandable;
- extensible;
- secure;
- diagnosable;
- local-first;
- independent of the cloud for essential functions;
- aware of the limits and costs of hardware resources.

A system that does not merely automate the home, but **governs it**.

## 2. Design Principles

DomoManager's design follows explicit architectural principles. These are not merely stylistic guidelines, but criteria against which every technical decision and new feature is evaluated.

### 2.1 Determinism Above All

Every decision starts from one principle:

> **The system must behave predictably.**

Its behavior must not depend uncontrollably on:

- momentary load;
- random ordering of operations;
- transient network conditions;
- unbounded latency;
- external services;
- recurring dynamic allocations;
- unmanaged callbacks;
- unpredictable timeouts.

DomoManager therefore favors:

- explicit execution cycles;
- controlled scheduling;
- defined intervals;
- observable states;
- deterministic timeouts;
- controlled retries;
- structured error handling;
- clear lifecycles;
- fewer dynamic allocations during normal runtime operation.

Determinism does not imply rigidity. A system can be dynamic while still behaving in an understandable, traceable, and controllable way.

> **Complexity can be dynamic. Behavior must not be unpredictable.**

### 2.2 Explicit Responsibilities

Each component must have a clear responsibility and a recognizable boundary. Initialization, state management, hardware access, and event publication must have a defined owner.

A responsibility should not be duplicated across layers, because duplication makes the following uncertain:

- execution order;
- side effects;
- the correct place to make changes;
- behavior in the event of failure;
- diagnostics.

### 2.3 Explicitness and Traceability, No Magic

DomoManager deliberately avoids implicit behavior or behavior that is difficult to reconstruct.

There should be no operations that:

- activate without an identifiable cause;
- change state without leaving a trace;
- depend on hidden conditions;
- require undocumented knowledge from the programmer.

Every significant behavior must be:

- declared;
- visible;
- predictable;
- traceable;
- diagnosable.

The fundamental questions are:

- **Why did it happen?**
- **Why did it not happen?**

The system must make it possible to reconstruct both answers from state, events, logs, and diagnostics.

## 3. The State Model

### 3.1 Buffer as the Authoritative Source of Shared State

DomoManager has a fundamental concept:

> **Buffer is the authoritative source of shared application state.**

State shared among sensors, actuators, automations, HVAC, Security, Power, Weather, MQTT, and Web API must not be arbitrarily distributed among independent modules.

```text
PHYSICAL WORLD
      |
      v
   BACKEND
      |
      v
+------------------+
|      BUFFER      |
| SHARED APP STATE |
+--------+---------+
         |
   +-----+-----+
   |     |     |
   v     v     v
 TASKS  LOGIC  FRONTEND
   |     |     |
   +-----+-----+
         |
         v
  COMMUNICATION
```

Buffer provides:

- numeric areas;
- centralized state;
- timestamps;
- change tracking;
- virtual areas;
- reverse;
- split;
- toggle;
- fast access;
- diagnostics.

This helps reduce:

- duplicated application state;
- unsynchronized copies;
- phantom variables;
- hidden dependencies;
- manual synchronization between modules.

Buffer is not merely a data structure. It is the **common language of shared numeric state**.

### 3.2 Shared State and Internal Technical State

Not all state must reside in Buffer. Engines may maintain internal technical state when it is part of their implementation, for example:

- timers and debounce;
- request queues;
- pending requests;
- polling cursors;
- connections and retries;
- protocol snapshots;
- state-machine state;
- caches and diagnostic counters.

The distinction is clear:

- **shared application state** must be published through the common model;
- **internal technical state** remains within its owning engine, but must be diagnosable when relevant.

### 3.3 RuntimeStore for Typed State That Cannot Be Represented in Buffer

Numeric Buffer is not suitable for every value. Strings, JSON, identifiers, codes, and typed variables require a complementary model.

RuntimeStore extends the state model without replacing Buffer:

```text
BUFFER
  numeric area -> long

RUNTIME STORE
  handle -> typed value
```

The principle remains unchanged: every shared datum must have an explicit origin, type, access rules, and lifecycle.

## 4. A Common Language for All Engines

DomoManager is modular, but not fragmented.

> **Independent in operation, consistent in language.**

HVAC, Power, Weather, Security, Automation, MQTT, Web API, RS485, and Hot Standby may have different responsibilities, but they must integrate through common models.

An engine should not need to know:

- how another engine stores its data internally;
- which concrete driver a device uses;
- which protocol carries a value;
- where the logic that produced it is physically located.

It only needs to know the contract required to read, publish, or transform state.

## 5. Modularity Without Isolation

Modularity does not mean creating many separate systems. It means assigning each component a precise responsibility.

In general terms:

- **Device Manager** manages devices;
- **Modbus** handles industrial communication;
- **Buffer** manages shared numeric state;
- **RuntimeStore** manages complementary typed state;
- **Automation Engine** interprets rules;
- **HVAC** manages climate control;
- **Security** manages security;
- **Power** manages energy and electrical supervision;
- **Weather** manages meteorological data;
- **MQTT** manages MQTT integration;
- **Web API** manages HTTP integration;
- **runtime and scheduler** coordinate execution;
- **diagnostics** makes the system observable.

Modularity must reduce complexity, not transfer it from one module to another.

## 6. Runtime Orchestration

### 6.1 The System Must Know When to Work

A complex system cannot rely on a single `loop()` in which every component tries to do everything on every iteration.

DomoManager uses an orchestration model in which tasks and services are governed, depending on the subsystem, through:

- callbacks;
- weights and rotation;
- intervals;
- enable conditions;
- runtime state;
- cycle prerequisites;
- resource availability.

The runtime distinguishes between:

- application logic;
- scheduling;
- communication;
- state updates;
- cycle synchronization;
- diagnostics.

Orchestration determines not only **what** to execute, but also **when** and **under which conditions** it is appropriate to do so.

### 6.2 Non-Blocking as an Architectural Principle

Non-blocking operation follows directly from the philosophy of determinism.

A secondary service must not compromise the entire system. In particular, MQTT, Web API, Bridge, Modbus, HMI, and RS485 must not monopolize the runtime indefinitely.

Communication is therefore separated from application logic and coordinated through runtime, scheduler, and dedicated state machines.

```text
APPLICATION RUNTIME
        |
        v
COMMUNICATION COORDINATION
        |
  +-----+------+-------+
  |            |       |
  v            v       v
BRIDGE        MQTT   WEB API
```

Services may use:

- configurable intervals;
- priorities;
- pacing;
- timeouts;
- controlled retries;
- dedicated callbacks;
- execution distributed over time;
- network resource arbitration.

The goal is not to eliminate communication, but to prevent it from becoming the system's blocking point.

> **No secondary service must be able to block the main application cycle indefinitely.**

## 7. Time as a Foundation

Time is not merely a value used by programs. It is a fundamental dimension of the system.

TimeManager provides the common time reference for:

- automations;
- HVAC;
- domestic hot water (DHW);
- security;
- Power;
- scheduler;
- retries;
- timeouts;
- events;
- diagnostics.

The system must know not only:

- **What is the state?**
- **How long has it been in this state?**
- **When did the transition occur?**

Timestamps, intervals, timeouts, cooldowns, and scheduling are therefore part of the architectural model.

> **TimeManager is the system's metronome.**

## 8. Separation of State, Logic, and Communication

A fundamental consequence of DomoManager's philosophy is the separation of state, logic, and communication.

```text
          STATE
            |
            v
   BUFFER / RUNTIME STORE
            |
      +-----+-----+
      |           |
      v           v
    LOGIC      AUTOMATION
      |           |
      +-----+-----+
            |
            v
      COMMUNICATION
```

The system must continue reasoning about its state even when external communication is slow or temporarily unavailable.

This prevents:

- MQTT from becoming the system's logic;
- Home Assistant from becoming the system itself;
- a Web API from becoming the system;
- a physical device from directly embedding all application logic.

Communication is an **integration layer**, not the heart of the architecture.

## 9. The User as Architect, Not Programmer

DomoManager is intended for people who design and manage installations. Every functional requirement should not have to be translated into imperative code.

For this reason, the system favors:

- declarative automations;
- readable scenes;
- explicit conditions;
- structured sequences;
- JSON configuration;
- validation;
- observable behavior.

The goal is to allow technicians to describe complex logic without necessarily becoming software developers.

The system must be powerful enough for programmers and readable enough for designers.

## 10. Industrial Robustness, Domestic Flexibility

DomoManager draws inspiration from industrial system architecture.

From this world it inherits:

- watchdogs;
- timeouts;
- retries;
- fallbacks;
- structured error handling;
- protections;
- continuous diagnostics;
- explicit states;
- Hot Standby;
- deterministic behavior.

It combines these with characteristics of modern frameworks:

- MQTT;
- Web API;
- dynamic automations;
- advanced HVAC;
- Home Assistant integration;
- wireless devices where useful;
- declarative configuration.

The goal is not to turn a home into a factory, but to bring into the domestic environment what industry has learned about operational continuity.

> **As robust as an industrial system. As flexible as a modern framework.**

## 11. Embedded-First

DomoManager starts from a clear awareness:

> **Hardware resources are not infinite.**

CPU, RAM, memory, Ethernet connections, sockets, buses, and bandwidth are real resources.

An architecture that ignores these limits may work in a laboratory and fail in the field. DomoManager therefore considers hardware resources part of software architecture.

This requires attention to:

- dynamic allocations;
- memory;
- CPU;
- number of connections;
- Ethernet sockets;
- timeouts;
- retries;
- task frequency;
- concurrency;
- watchdogs.

The system must know not only what it can do, but also **how much it costs to do it**.

## 12. Resource Awareness

Resource management must not be applied only after a failure. It must be part of design.

Communication services may compete for limited resources. DomoManager therefore aims to:

- distribute communication work over time;
- avoid unnecessary concurrency;
- limit uncontrolled retries;
- control timeouts;
- separate application services from communication services;
- monitor available resources;
- make networking behavior observable.

This is especially important on embedded platforms with limited sockets and simultaneous connections.

> **A resource that can be exhausted must be observable, predictable, and manageable.**

## 13. Diagnostics as Part of the System

In many systems, diagnostics is added later. In DomoManager it is part of the architecture.

A reliable system must not merely work. It must also explain when and why something does not work.

The following must be observable:

- tasks and scheduler;
- communications;
- Buffer and RuntimeStore;
- devices;
- timeouts and retries;
- errors;
- watchdog;
- security;
- HVAC;
- Power;
- Weather;
- RTC;
- network resources.

Diagnostics must distinguish different categories of problems:

```text
SLOW TASK
  +-- CPU
  +-- LOGIC
SLOW COMMUNICATION
  +-- NETWORK
  +-- TIMEOUT
  +-- RETRY
EXHAUSTED RESOURCE
  +-- SOCKET
  +-- MEMORY
  +-- CONNECTION
DEVICE ERROR
  +-- MODBUS
  +-- RS485
  +-- DEVICE
```

> **An error must not merely be detected. It must be locatable.**

## 14. Local-First, Not Cloud-First

DomoManager was designed to operate locally.

Essential home functions must not depend on:

- Internet access;
- the cloud;
- external servers;
- remote accounts;
- proprietary services.

Cloud services may be used when they add value, but must not be required to keep the installation operational.

The architecture favors:

- local processing;
- Ethernet;
- RS485;
- Modbus;
- deterministic protocols;
- local automations;
- local state.

> **The home must keep working even when the Internet does not.**

## 15. Wired-First, Wireless When Useful

DomoManager does not regard wireless technology as an enemy. However, it treats infrastructure reliability as a priority.

Where possible, the system favors:

- wiring;
- Ethernet;
- RS485;
- Modbus RTU;
- Modbus TCP;
- local I/O.

Wireless technologies may be used where convenient, but should not necessarily form the foundation of critical functions.

> **Wireless when useful. Wired when it matters.**

## 16. Hot Standby and Operational Continuity

The industrial philosophy naturally leads to redundancy.

When required, DomoManager can use a master/slave architecture:

```text
      CLUSTER
         |
   +-----+-----+
   |           |
   v           v
 MASTER       SLAVE
 ACTIVE       READY
```

The active node handles normal operation. The secondary node remains ready to take over.

Operational continuity may involve:

- state;
- process data;
- timestamps;
- master/slave roles;
- failover;
- communications.

Redundancy must not introduce unpredictable behavior. It must increase system predictability in the presence of faults.

## 17. The Home as an Ecosystem

DomoManager can be described using two complementary metaphors:

- architecturally, it is the **operating system of the home**;
- functionally, it is its **nervous system**.

In this model:

- devices are the organs;
- Buffer and RuntimeStore represent the circulation of state;
- TimeManager sets the rhythm;
- runtime and scheduler coordinate activities;
- automations produce behavior;
- communication forms the peripheral nervous system;
- diagnostics performs a function similar to the immune system;
- the watchdog represents a safety reflex;
- Hot Standby adds operational redundancy.

Each component has a specific function. Value comes from their **overall coherence**.

## 18. The Fundamental Principle

All the preceding principles can be summarized in one idea:

> **DomoManager must not be a collection of features that coexist. It must be a system in which every feature follows the same architectural rules.**

The fundamental criteria are:

- determinism;
- non-blocking operation;
- coherent shared state;
- modularity;
- explicit ownership;
- diagnostics;
- local-first;
- embedded-first;
- resource awareness.

These are not merely goals. They are the criteria against which the project's evolution must be evaluated.

## 19. Rules for Future Evolution

Every new DomoManager feature should be able to answer the following questions positively.

### Is It Deterministic?

Is its behavior predictable even in the presence of errors, latency, and variable load?

### Is It Non-Blocking?

Can it slow down or indefinitely block the rest of the system?

### Does It Have a Clear Owner?

Is it clear which component owns initialization, state, lifecycle, and side effects?

### Does It Use the Common Model?

Does it correctly publish shared application state through Buffer or RuntimeStore?

### Does It Distinguish Application State from Technical State?

Does internal state remain encapsulated, while shared state is exposed consistently?

### Is It Diagnosable?

Can we understand what it is doing, why it is doing it, and why it might not have done it?

### Is It Modular?

Does it have a precise responsibility and limited contracts?

### Is It Resource-Aware?

Does it account for CPU, RAM, socket, bus, bandwidth, and cycle-time limits?

### Is It Local-First?

Can it operate without unnecessary cloud dependencies?

### Is It Understandable?

Can a technician reconstruct its configuration, state, and behavior?

If the answer to any of these questions is negative, the feature is not yet fully integrated into the DomoManager philosophy.

## 20. The Philosophy in One Sentence

> **DomoManager brings the discipline of industrial systems into the home without sacrificing the flexibility of modern software. Complexity must be managed by the system, not passed on to the user.**

---

**DOMOMANAGER**  
**DETERMINISTIC. NON-BLOCKING. MODULAR. DIAGNOSABLE.**  
**EMBEDDED-FIRST. LOCAL-FIRST.**

### 17.1 Projections and Integrations: An Essential Distinction

External integrations do not constitute a second layer of home logic. MQTT, Home Assistant, and Web API observe or modify state through explicit contracts; they do not become owners of application behavior.

AEE has a different role. It is not a mandatory passage for every external datum, but a **typed, synchronizable projection** of selected local sources. A value can live in Buffer, be used by automations, and never be published through AEE. When it needs to be transferred to another node, DMAEE translates it into the AEE model and Bridge governs its synchronization.

This distinction keeps the system understandable:

- Buffer and RuntimeStore represent shared application state;
- engines interpret and transform that state;
- Introspection and Semantic Resolver describe it;
- MQTT, Home Assistant, and Web API integrate it with external systems;
- AEE and Bridge synchronize selected variables between nodes.

The principle remains the same: **every datum must have an identifiable owner, representation, and path**.
