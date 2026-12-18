[Documentation index](../README.md) | [English project README](../../README.md)

# DomoManager - Block Architecture

## 1. Purpose

This document represents DomoManager's architecture through block diagrams consistent with the project's technical model.

The views distinguish:

- physical acquisition;
- shared application state;
- event propagation;
- runtime coordination;
- domain engines and automations;
- introspection and semantics;
- frontends and protocols;
- networking and resource ownership;
- cross-cutting services.

> **The diagrams describe responsibilities and architectural flows. They do not replace the physical `#include` graph.**

## 2. Complete Model

```text
+-----------------------------------------------------------------------+
|                         PHYSICAL WORLD                                  |
| Sensors, actuators, Modbus, RS485, local I/O, Ethernet, RTC         |
+---------------------------------+-------------------------------------+
                                  |
                                  v
+-----------------------------------------------------------------------+
|                    BACKEND AND DEVICE LAYER                             |
| DeviceManager, DeviceProfiles, Modbus, PhysicalIOManager, driver     |
| acquisition, actuation, polling, timeout, retry, error handling    |
+-------------------------+---------------------------------------------+
                          |
                          v
+-------------------------+------------------+--------------------------+
|          BUFFER                            |      DMRUNTIMESTORE       |
| shared numeric state                   | shared typed state|
| area -> long                               | handle -> typed value    |
| timestamp, change tracking, virtual areas  | metadata, access, dirty  |
+-------------------------+------------------+--------------------------+
                          |                  |
                          +--------+---------+
                                   |
                                   v
+-----------------------------------------------------------------------+
|                    EVENT E RUNTIME LAYER                              |
| EventManager, DMRuntime, scheduler asincrono, task pesati            |
| bounded event processing, timing, progressione del ciclo             |
+----------------------+----------------------+-------------------------+
                       |                      |
                       v                      v
+--------------------------------+  +-----------------------------------+
|        DOMAIN ENGINES          |  |        AUTOMATION ENGINE          |
| Security, HVAC, Power, Weather |  | scene, regole, sequenze, trend    |
| Solar, Averages, Access Control|  | soglie, bitmask, condizioni       |
+----------------+---------------+  +----------------+------------------+
                 |                                   |
                 +-----------------+-----------------+
                                   |
                                   v
                         BUFFER / RUNTIMESTORE
                                   |
                  +----------------+----------------+
                  |                                 |
                  v                                 v
+-----------------------------------+   +-------------------------------+
|       DOMOINTROSPECTION           |   |       ORCHESTRATORS           |
| entity, relation, origin, group   |   | lifecycle, recovery, queue    |
| references to the original model  |   | command routing           |
+----------------+------------------+   +---------------+---------------+
                 |                                      |
                 v                                      v
+-----------------------------------+   +-------------------------------+
|     DOMOSEMANTICRESOLVER          |   |       PROTOCOL ENGINES        |
| kind, unit, class, state class    |   | MQTT, Web API, Bridge, RS485  |
| access, group, visibility       |   | Modbus TCP, Solar TCP/UART    |
+----------------+------------------+   +---------------+---------------+
                 |                                      |
                 v                                      v
+-----------------------------------+   +-------------------------------+
|      FRONTEND PROJECTIONS          |   | DMNETWORKMANAGER              |
| Home Assistant, diagnostics       |   | arbitration, pacing, status    |
| external read-only models         |   | SocketManager e ownership     |
+-----------------------------------+   +-------------------------------+
```

The diagram does not represent Buffer and RuntimeStore as a single structure. These two stores are complementary:

```text
Buffer          : area   -> long
DMRuntimeStore  : handle -> typed value
```

## 3. Ownership and State Flow

```text
PHYSICAL WORLD
     |
     v
BACKEND / DRIVER
     |
     v
DATA VALIDATION
     |
     +----------------------+
     |                      |
     v                      v
BUFFER                 DMRUNTIMESTORE
     |                      |
     +-----------+----------+
                 |
                 v
            EVENTMANAGER
                 |
                 v
       RUNTIME CONSUMERS
                 |
       +---------+----------+
       |                    |
       v                    v
DOMAIN ENGINE         FRONTEND UPDATE
```

Rules:

- the backend publishes validated data;
- Buffer governs shared numeric state;
- RuntimeStore governs shared typed state;
- EventManager separates production and consumption;
- engines retain only the technical state for which they are responsible;
- frontends do not become owners of application state.

## 4. Event Path

```text
PRODUCER
  +-- Modbus
  +-- Physical I/O
  +-- MQTT command
  +-- Automation
  +-- Route / Toggle / Split
  +-- Internal service
            |
            v
+---------------------------+
|       EVENTMANAGER        |
| queue e source identifier |
+-------------+-------------+
              |
              v
+---------------------------+
| BOUNDED PROCESSING       |
| per loop iteration   |
+-------------+-------------+
              |
    +---------+----------+----------------+
    |                    |                |
    v                    v                v
BUFFER CONSUMERS   PHYSICAL OUTPUTS   DOMAIN LOGIC
```

Bounded processing prevents a burst of events from monopolizing the entire cycle.

## 5. Runtime and Scheduling

DomoManager does not use a single universal scheduler. Coordination combines different mechanisms:

```text
+------------------------------------------------------------------+
|                         DMRUNTIME                                |
+------------------------------------------------------------------+
| Physical I/O polling                                             |
| Modbus cycle                                                     |
| EventManager processing                                         |
| weighted task rotation                                          |
| asynchronous scheduler                                          |
| automation cycle                                                |
| watchdog and diagnostics                                        |
+------------+----------------+----------------+-------------------+
             |                |                |
             v                v                v
       WEIGHTED TASKS       INTERVALS       STATE MACHINES
             |                |                |
             +----------------+----------------+
                              |
                              v
                       LOOP PROGRESSION
```

Each subsystem must declare:

- progression criterion;
- frequency or interval;
- prerequisites;
- timeout;
- retries;
- owned resources;
- diagnostic status.

## 6. Introspection and Semantic Resolver

```text
CONFIGURATION AND RUNTIME OBJECTS
  +-- Buffer
  +-- DMRuntimeStore
  +-- DeviceProfiles
  +-- Automation
  +-- AEE
  +-- HVAC / Power / Solar / Averages
  +-- MQTT / Web API metadata
                 |
                 v
+--------------------------------+
|       DOMOINTROSPECTION        |
| read-only structural model  |
+---------------+----------------+
                |
                v
+--------------------------------+
|    DOMOSEMANTICRESOLVER        |
| publishable semantic model |
+---------------+----------------+
                |
         +------+------+----------------+
         |             |                |
         v             v                v
  DIAGNOSTICS    HOME ASSISTANT   OTHER PROJECTIONS
```

Introspection observes registered components but does not own their lifecycle or implement frontend protocol logic.

## 7. Home Assistant: Publication

```text
BUFFER / DMRUNTIMESTORE
          |
          v
   DOMOINTROSPECTION
          |
          v
 DOMOSEMANTICRESOLVER
          |
          v
   DMHOMEASSISTANT
 discovery, topic, payload,
 availability, device registry
          |
          v
   DMHAORCHESTRATOR
 lifecycle, queue, snapshot
          |
          v
    MQTT TRANSPORT
          |
          v
      MQTT BROKER
```

## 8. Home Assistant: Commands

```text
MQTT BROKER
     |
     v
MQTT TRANSPORT CALLBACK
     |
     v
DMHAORCHESTRATOR
     |
     +--> validate area topic
     |         |
     |         v
     |    BUFFER / EVENTMANAGER
     |
     +--> validate runtime ID and handle
               |
               v
          DMRUNTIMESTORE
```

The inbound path must apply:

- entity validation;
- type checking;
- access checking;
- payload conversion;
- updates through the correct owner;
- feedback on the state topic when required.

## 9. Home Assistant Connection Sequence

```text
MQTT CONNECTED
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
PUBLISH INCREMENTAL CHANGES
```

On disconnection, the subscription, availability, discovery, and snapshot flags must be reset to allow complete reinitialization.

## 10. Security Read/Write

The Security codec must be shared between read and write paths.

```text
PANEL / WIRED SENSORS
          |
          v
+---------------------------+
| SECURITY CODEC / HELPERS  |
| bit order and semantics     |
+-------------+-------------+
              |
              v
     STATUS AREAS / BUFFER
              |
              v
      INTROSPECTION MODEL
              |
              v
          FRONTEND
```

Command path:

```text
FRONTEND COMMAND
       |
       v
ENTITY VALIDATION
       |
       v
+---------------------------+
| SECURITY CODEC / HELPERS  |
| same bit order   |
+-------------+-------------+
              |
              v
     COMMAND AREAS / EVENT
              |
              v
       SECURITY ENGINE
              |
              v
      PANEL / ACTUATION
```

Frontend must not duplicate bit descriptors, offsets, or meanings.

## 11. Networking and Socket Ownership

```text
PROTOCOL ENGINE
 MQTT / Modbus / Web API / Bridge / Solar TCP
                 |
                 v
+----------------------------------+
|        DMNETWORKMANAGER          |
| registration, arbitration,      |
| pacing, protocol state           |
+----------------+-----------------+
                 |
                 v
+----------------------------------+
|          SOCKETMANAGER           |
| owner, kind, slot, lifecycle     |
+----------------+-----------------+
                 |
                 v
+----------------------------------+
|       PLATFORM NETWORK           |
| Ethernet / W5500 / TCP / UDP     |
+----------------------------------+
```

Minimum slot lifecycle:

```text
REQUEST
   |
   v
ACQUIRE OWNER + SLOT
   |
   v
CONNECT / TRANSACT
   |
   +--> success ------------+
   |                         |
   +--> failure / timeout ---+
                             |
                             v
                       STOP IF NEEDED
                             |
                             v
                       RELEASE SLOT
```

A protocol that acquires a slot must retain its identity and release it when the operation ends, the endpoint changes, the connection is lost, or the owner changes.

## 12. FrontendStatus

```text
+---------------------------------------------------------+
|                   FRONTENDSTATUS                        |
+---------------------------------------------------------+
| bit 0   Enabled                                         |
| bit 1   Running                                         |
| bit 2   Initialized                                     |
| bit 3   Connected                                       |
| bit 4   Active                                          |
| bit 5   Recovering                                      |
| bit 6   Degraded                                        |
| bit 7   Fault                                           |
| bit 8-15 Reserved                                       |
+---------------------------------------------------------+
```

FrontendStatus distinguishes:

- enablement;
- execution;
- initialization;
- connection;
- activity;
- recovery;
- degradation;
- faults.

`Connected` must not be interpreted as a universal operational requirement for every frontend.

## 13. Cross-Cutting Services

```text
+----------------------+  +----------------------+  +----------------------+
| TIME MANAGER         |  | DIAGNOSTICS          |  | WATCHDOG             |
| millis, epoch, RTC   |  | model, runtime,      |  | progress, spike,     |
| sync if available |  | network, resources   |  | overload, inactivity |
+----------------------+  +----------------------+  +----------------------+

+----------------------+  +----------------------+  +----------------------+
| DMNETWORKMANAGER     |  | FRONTENDSTATUS       |  | HOT STANDBY          |
| pacing, arbitration |  | health and lifecycle |  | heartbeat, role,     |
| protocol state      |  | change detection     |  | state synchronization|
+----------------------+  +----------------------+  +----------------------+
```

These services are cross-cutting, but must not arbitrarily access private domain-engine state.

## 14. Startup Lifecycle

```text
BOOT
  |
  v
COMPOSITION ROOT
  | configuration and registrations
  v
PLATFORM / NETWORK SETUP
  v
CORE AND RUNTIME SETUP
  | Buffer, devices, EventManager, Physical I/O
  v
DOMAIN ENGINE SETUP
  v
RUNTIMESTORE REGISTRATION
  v
INTROSPECTION BUILD
  v
SEMANTIC RESOLUTION
  v
FRONTEND ORCHESTRATOR SETUP
  v
POWER-ON PROGRESSION
  v
NORMAL OPERATION
```

The diagram represents the logical order. Phases may be conditional depending on platform and enabled services.

Initialization of the same resource must not be duplicated across different phases.

## 15. Dependency Rules

```text
APPLICATION / COMPOSITION
            |
            v
FRONTEND ORCHESTRATION
            |
   +--------+--------+----------------+
   |                 |                |
   v                 v                v
DOMAIN ENGINES    MODEL        PROTOCOL ENGINES
   |                 |                |
   +--------+--------+----------------+
            |
            v
STATE / EVENTS / RESOURCES
            |
            v
FOUNDATION / PLATFORM
```

Rules:

- domain engines do not depend on Home Assistant;
- Buffer and RuntimeStore do not depend on frontends;
- Semantic Resolver depends on the Introspection model;
- protocols use DMNetworkManager and SocketManager when sharing resources;
- lateral collaboration passes through state, events, or common interfaces;
- the platform backend does not depend on installation configuration.

## 16. Architectural Checklist

Before adding a new block, verify:

- [ ] single responsibility;
- [ ] explicit owner;
- [ ] application state distinguished from technical state;
- [ ] correct use of Buffer or RuntimeStore;
- [ ] produced and consumed events documented;
- [ ] scheduling criterion declared;
- [ ] non-blocking behavior;
- [ ] timeouts and retries defined;
- [ ] network resources owned and released;
- [ ] initialization not duplicated;
- [ ] recovery after disconnection;
- [ ] diagnostics available;
- [ ] no dependencies on upper layers;
- [ ] no duplicated semantic maps in frontend.

## 17. Final Principle

> **No secondary service must block the application cycle. State, events, resources, and lifecycles must have explicit owners and be diagnosable.**

DomoManager's architecture does not require all components to use the same internal mechanism. It requires each component to declare:

- what it owns;
- what it depends on;
- how it progresses;
- how it communicates;
- how it recovers;
- how it is observed.

---

**DOMOMANAGER**  
**BLOCK ARCHITECTURE**  
**STATE. EVENTS. OWNERSHIP. PROGRESSION.**

### 11.1 Frontend Communications and Round-Robin

Frontend coordinates Web API, Bridge, and MQTT through a shared task. Each activation advances one service, leaving internal state management to the engines.

```text
+--------------------------------------------------+
|          FRONTEND TASK ENGINE                    |
+--------------------------------------------------+
|              TASK_COMMUNICATION                  |
|                                                  |
|   tick N     --> WEB API                         |
|   tick N+1   --> BRIDGE                          |
|   tick N+2   --> MQTT                            |
|   tick N+3   --> WEB API                         |
+--------------------------------------------------+
```

Round-robin distributes the work, but is not a universal scheduler. Modbus, Solar, and other protocols continue progressing within their own runtimes.

### 11.2 AEE Projection and Bridge Synchronization

```text
+-------------------+       +-------------------+
| BUFFER AREA       |       | GENERIC / FUNCTION|
+---------+---------+       +---------+---------+
          |                           |
          +-------------+-------------+
                        |
                        v
                    +-------+
                    | DMAEE |
                    +---+---+
                        |
                        v
              +------------------+
              | AEE MANAGEMENT   |
              | AEE REGISTRY     |
              +--------+---------+
                       |
                       v
              +------------------+
              | AEE PROTOCOL     |
              | DM BRIDGE        |
              +--------+---------+
                       |
                       v
                  UDP ADAPTER
```

MQTT and Web API may modify data that feeds this path, but do not directly write to the registry as a general behavior.
