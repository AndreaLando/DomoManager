[Documentation index](../README.md) | [English README](../../README.md)

# DomoManager - Execution Cycle

## 1. Purpose

This document describes the actual DomoManager execution cycle, distinguishing:

- operations performed on every iteration;
- operations dependent on backend-cycle completion;
- weighted tasks distributed over time;
- independent schedulers and state machines;
- frontend lifecycles;
- actual cycle completion;
- diagnostics and watchdog.

> **DomoManager does not use a monolithic sequence in which backend, application, automation, and communication are all executed in full on every `loop()`. The runtime progresses through steps, events, prerequisites, and weighted tasks.**

## 2. Entry Point

```text
ARDUINO loop()
      |
      v
DomoManagerFrontendEngine::loop()
      |
      +--> frontend services
      |
      +--> DomoManager / DMRuntime loop
      |
      +--> protocol and domain orchestrators
```

The entry point delegates work to the owning components. It must not duplicate the internal loops of individual engines.

## 3. General Sequence of a DMRuntime Iteration

```text
DMRuntime::loop(client)
        |
        +--> 1. acquire current time
        |
        +--> 2. PhysicalIOManager::update(now)
        |
        +--> 3. network protocol available?
        |        |
        |        +--> yes: Update(Modbus client, now)
        |        |
        |        +--> no: mark backend prerequisites ready
        |
        +--> 4. EventManager::process(bounded count)
        |
        +--> 5. backend/IP cycle completed?
        |        |
        |        +--> no: return
        |        |
        |        +--> yes: continue
        |
        +--> 6. execute one weighted runtime task
        |
        +--> 7. advance task index
        |
        +--> 8. end of task table?
                 |
                 +--> no: wait for next loop
                 |
                 +--> yes: mark backend cycle completion flags
```

The loop distributes work while preserving the progress of non-blocking protocols.

## 4. Physical I/O Cycle

```text
CURRENT TIME
     |
     v
POLLING INTERVAL ELAPSED?
     |
     +--> no: return
     |
     v
READ CONFIGURED INPUTS
     |
     v
DETECT RAW CHANGE
     |
     v
DEBOUNCE ELAPSED?
     |
     +--> no: continue
     |
     v
VALUE ALREADY PUBLISHED?
     |
     +--> yes: continue
     |
     v
EVENTMANAGER PUSH
     |
     +--> failed: preserve previous published state
     |             and retry on a later cycle
     |
     +--> success: update published state
```

Local inputs do not update consumers directly. They publish events through a dedicated source.

## 5. Modbus Backend Cycle

```text
RUN MODBUS CYCLE
      |
      v
IP LIST AVAILABLE?
      |
      +--> no: return ERROR / not executed
      |
      v
PENDING WRITE FOR CURRENT OR NEXT IP?
      |
      +--> yes: select write target
      |
      +--> no: select normal round-robin target
      |
      v
IP MANAGER ALLOWS QUERY?
      |
      +--> no: advance or retry later
      |
      v
DMNETWORKMANAGER::tryAcquire()
      |
      +--> failed: retry later
      |
      v
MODBUS RunClient()
      |
      +--> update protocol state
      +--> report success or error
      +--> update IP cooldown/exclusion state
      |
      v
DMNETWORKMANAGER::release()
      |
      v
RETURN STATE + EXECUTED FLAG
```

Execution measures Modbus cycle time only when a transaction has actually progressed.

### 5.1 Pending Writes

Writes receive controlled priority over the normal round-robin:

```text
CURRENT IP HAS PENDING WRITE?
      |
      +--> yes: service current IP
      |
      +--> no: next IP has pending write?
                    |
                    +--> yes: service next IP
                    |
                    +--> no: normal read cycle
```

Priority must not bypass `ShouldQuery()`, network arbitration, or resource release.

## 6. EventManager Cycle

```text
EVENT QUEUE
     |
     v
PROCESS UP TO BOUNDED LIMIT
     |
     +--> Modbus consumer
     +--> Physical output consumer
     +--> Route manager
     +--> Toggle manager
     +--> Split manager
     +--> Automation or frontend consumers
     |
     v
RETURN TO MAIN LOOP
```

The per-iteration limit prevents an event backlog from monopolizing the runtime. Remaining events are available in subsequent cycles.

## 7. Weighted Task Rotation

The runtime does not execute every application task on each iteration. It uses a weighted table with counters.

```text
CURRENT TASK
     |
     v
COUNTER == 0?
     |
     +--> no: decrement counter
     |
     +--> yes:
            +--> execute task
            +--> reload counter with weight
     |
     v
ADVANCE TASK INDEX
     |
     +--> end of table: wrap to zero
```

The current table includes tasks equivalent to:

```text
Task_Splits
Task_Automation
Task_ActivityLoop
Task_Scheduler
Task_WatchdogAndRunningT
Task_RestartIP
```

Weight distributes relative frequency. It does not represent an exact time duration or replace each task's internal intervals.

## 8. Split Cycle

```text
Task_Splits
     |
     v
ACTIVE SPLITS PRESENT?
     |
     +--> no: return
     |
     v
SplitOutManager::update()
     |
     v
OUTPUT EVENTS / TIMEOUT HANDLING
```

The task runs only when active splits exist.

## 9. Automation Cycle

```text
Task_Automation
      |
      v
IP/BACKEND CYCLE COMPLETED?
      |
      +--> no: return
      |
      v
AutomationEngine::update(now)
      |
      v
ACTIONS COLLECTION
      |
      v
for each action
      |
      v
forceEvent(targetArea, value, automationSource)
      |
      v
BUFFER CHANGE + EVENTMANAGER PUSH
```

Actions are converted into application events. The Automation Engine does not write directly to the actuator protocol.

## 10. Activity Loop Cycle

```text
Task_ActivityLoop
      |
      v
ACTIVITY PREPARE READY?
      |
      +--> no: return
      |
      v
CALLBACK CONFIGURED?
      |
      +--> no: return
      |
      v
RATE LIMIT INTERVAL ELAPSED?
      |
      +--> no: return
      |
      v
MEASURE CALLBACK EXECUTION
      |
      v
UPDATE WATCHDOG TIMING
      |
      v
CLEAR PREPARE READY FLAG
```

The application callback is rate-limited and measured. Successful execution consumes the current readiness state.

## 11. Asynchronous Scheduler Cycle

```text
Task_Scheduler
      |
      v
scheduler.run(now)
      |
      +--> due callback
      +--> delayed actions
      +--> sequence progression
```

The scheduler uses the current time from `TimeManager`. Jobs that are not yet due are not executed.

## 12. Watchdog and RunningT Cycle

```text
Task_WatchdogAndRunningT
        |
        v
CHECK INTERVAL ELAPSED?
        |
        +--> no: return
        |
        v
WATCHDOG ENABLED AND POWER-ON CYCLE COMPLETED?
        |
        +--> yes: watchdog.check(now)
        |
        v
UPDATE CYCLE TIMING CHANGED?
        |
        +--> no: finish
        |
        v
forceInternalEvent(areaRunningT, updateCycle)
```

Watchdog checking is activated only after the minimum progression required by the power-on cycle.

## 13. Restart IP Cycle

```text
Task_RestartIP
      |
      v
CHECK INTERVAL ELAPSED?
      |
      +--> no: return
      |
      v
INSPECT ALL IP STATES
      |
      v
EVERY IP IN COOLDOWN OR EXCLUDED
AND ERROR COUNT ABOVE THRESHOLD?
      |
      +--> no: continue normally
      |
      +--> yes: platform restart
```

Reset is an extreme response to global IP status, not to an individual failed transaction.

## 14. SomethingChanged Cycle

```text
BUFFER CHANGE NOTIFICATION
       |
       v
SomethingChangedNotify()
       |
       v
SET PENDING FLAG
       |
       v
SomethingChangedWrapper()
       |
       +--> inspect changed map
       +--> update watched-area diagnostics
       +--> execute application callback
       +--> measure callback duration
       +--> update watchdog timing
```

Modified areas are aggregated in the changed map. The application callback receives the set of changed areas.

## 15. Security Cycle

The Security cycle is governed by its orchestrator and frontend configuration, not implicitly by the internal weighted table of `DMRuntime`.

```text
SECURITY INTERVAL ELAPSED?
       |
       +--> no: return
       |
       v
READ WIRED SENSORS / PANEL STATE
       |
       v
DEBOUNCE AND STARTUP INHIBIT
       |
       v
UPDATE CHANNELS AND ZONES
       |
       v
SECURITY CODEC
       |
       v
STATUS AREAS / EVENTS / CALLBACKS
       |
       v
DIAGNOSTIC AND FRONTEND UPDATE
```

The command path uses the same canonical codec:

```text
COMMAND AREA / FRONTEND COMMAND
       |
       v
VALIDATION
       |
       v
SECURITY CODEC
       |
       v
PANEL / ZONE / SENSOR HANDLER
```

## 16. Power Cycle

```text
POWER INTERVAL ELAPSED?
       |
       +--> no: return
       |
       v
READ MAIN POWER
READ 24V / FAULT / BATTERY MODE
READ EXTRA SIGNALS
       |
       v
VALIDATE READINGS
       |
       v
CLASSIFY MAIN POWER WITH HYSTERESIS
       |
       v
DETECT STATE TRANSITIONS
       |
       v
UPDATE ALARMS / SNAPSHOT / CALLBACKS
```

An invalid reading updates validity status without inventing a valid application value.

## 17. Weather Cycle

```text
WEATHER INTERVAL ELAPSED?
       |
       +--> no: return
       |
       v
READ TEMPERATURE / WIND / RAIN / LIGHT
       |
       v
VALIDATE SAMPLE
       |
       v
UPDATE MOVING WINDOWS
       |
       v
DAY/NIGHT HYSTERESIS
RAIN / GUST DETECTION
       |
       v
DEBOUNCED EVENTS / ALARMS
```

The first sample must be handled explicitly. Getters and averages must not divide by zero before initialization.

## 18. Solar Cycle

```text
SOLAR ENGINE LOOP
       |
       v
TRANSPORT STATE MACHINE
       |
       +--> UART
       +--> TCP
       |
       v
DISCOVERY REQUIRED?
       |
       +--> yes: advance command discovery
       |
       +--> no: paced polling
       |
       v
PARSE RESPONSE / CRC
       |
       v
UPDATE SNAPSHOT
       |
       v
COMPARE WITH PREVIOUS SNAPSHOT
       |
       v
AREA / FRONTEND UPDATE
```

Discovery and polling progress step by step. Pacing and timeouts belong to the Solar transport/runtime.

## 19. Introspection Lifecycle

Introspection and Semantic Resolver are not rebuilt on every normal iteration.

```text
CONFIGURATION AND REGISTRATIONS READY
             |
             v
DomoIntrospection::build()
             |
             v
DomoIntrospection::finalize()
             |
             v
DomoSemanticResolver::resolve()
             |
             v
CONTROLLED MODEL VIEW
             |
      +------+------+----------------+
      |             |                |
      v             v                v
DIAGNOSTICS   HOME ASSISTANT   OTHER CONSUMERS
```

Rebuilding is required when the configured model changes or structural metadata that must be included in the publishable model is registered.

## 20. Home Assistant Connection Cycle in DMHAOrchestrator

```text
MQTT CONNECTED?
   |
   +--> no:
   |      +--> mark disconnected
   |      +--> reset subscriptions
   |      +--> reset availability
   |      +--> reset discovery
   |      +--> reset snapshot
   |      +--> retry later
   |
   +--> yes:
          |
          v
   SUBSCRIBE AREA AND RUNTIME COMMAND TOPICS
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
   PUBLISH PENDING STATES
          |
          v
   PROCESS INCREMENTAL CHANGES
```

An initial snapshot failure must not leave the system permanently in an error state. After disconnection and reconnection, the lifecycle must be able to restart.

## 21. PendingState Cycle

```text
STATE CHANGE
     |
     v
QUEUE OR UPDATE PENDING STATE
     |
     v
PUBLISH BUDGET AVAILABLE?
     |
     +--> no: keep pending
     |
     v
CONVERT SCALE / TYPE
     |
     v
MQTT PUBLISH
     |
     +--> failed: retain or recover according to policy
     |
     +--> success: remove or mark completed
```

The queue must prevent a burst of state updates from blocking the MQTT cycle or the main runtime.

## 22. Command Cycle

### 22.1 Area Command

```text
MQTT MESSAGE
      |
      v
PARSE AREA TOPIC
      |
      v
FIND ENTITY
      |
      v
VERIFY VISIBLE AND WRITABLE
      |
      v
PARSE PAYLOAD BY ENTITY TYPE
      |
      v
COMMAND CALLBACK
      |
      v
BUFFER / EVENTMANAGER / OWNER ENGINE
      |
      v
LATER STATE FEEDBACK
```

### 22.2 RuntimeStore Command

```text
MQTT MESSAGE
      |
      v
PARSE RUNTIME ID
      |
      v
FIND HANDLE AND ENTRY
      |
      v
VERIFY TYPE AND ACCESS
      |
      v
DMRUNTIMESTORE WRITE
      |
      v
NORMALIZED NOTIFICATION
      |
      v
STATE FEEDBACK IF READABLE
```

Immediate feedback is allowed only when the written value matches authoritative application state. For asynchronous device commands, feedback must reflect the actually confirmed state.

## 23. Communication Runtime

There is no universal Communication Scheduler for every protocol. In the Frontend, however, Web API, Bridge, and MQTT are advanced by `Task_Communication` using an internal round-robin.

The model is:

```text
FRONTEND / PROTOCOL LOOPS
  +-- MQTT lifecycle
  +-- Home Assistant orchestrator
  +-- Web API state machines
  +-- Bridge state machine
  +-- Modbus cycle
  +-- Solar transport
            |
            v
DMNETWORKMANAGER
  +-- protocol registration
  +-- pacing
  +-- arbitration
  +-- protocol state
            |
            v
SOCKETMANAGER
  +-- owner
  +-- kind
  +-- exact slot
  +-- release lifecycle
```

Each service progresses according to its own interval, state, and prerequisites. Shared resources are coordinated through explicit ownership.

## 24. FrontendStatus Cycle

```text
ORCHESTRATOR STATE CHANGE
         |
         v
UPDATE FRONTENDSTATUS BITS
         |
         v
RESERVED BITS SANITIZATION
         |
         v
STATUS WORD CHANGED?
         |
         +--> no: nothing to publish
         |
         v
CONSUME CHANGED WORD
         |
         v
BUFFER / DIAGNOSTIC PUBLICATION
```

The bits distinguish:

```text
Enabled
Running
Initialized
Connected
Active
Recovering
Degraded
Fault
```

`Connected` is not a universal prerequisite for operation across all frontends.

## 25. Full-Cycle Synchronization

Completion must indicate work that has actually progressed.

```text
IP / BACKEND PROGRESSION
          |
          v
ipCycleCompleted
          |
          v
WEIGHTED TASK TABLE WRAPPED
          |
          v
backendCycleDone
backend1StCycleDone
          |
          v
POWER-ON CYCLE COMPLETED
          |
          v
WATCHDOG ELIGIBLE
```

Rules:

- entering a function does not mean a cycle has completed;
- a protocol that has not acquired its resource must not be reported as executed;
- the first complete cycle enables checks requiring a stabilized system;
- one-shot flags must be consumed or reset by their owner.

## 26. Timing and Spike Detection

```text
MEASURE EXECUTION TIME
         |
         v
UPDATE LAST VALUE
         |
         v
UPDATE FIXED-POINT MOVING AVERAGE
         |
         v
COMPUTE DYNAMIC THRESHOLD
         |
         v
EXECUTION > THRESHOLD?
         |
         +--> no: clear spike state
         |
         +--> yes:
                +--> update max spike
                +--> increment spike count
                +--> store timestamp
                +--> rate-limit warning log
```

The dynamic threshold must retain an operational minimum to avoid false positives for very fast tasks.

## 27. Parallel Diagnostics

Diagnostics observes the runtime without replacing its control flow.

```text
DIAGNOSTIC INPUTS
  +-- cycle durations
  +-- callback timings
  +-- event backlog
  +-- pending state backlog
  +-- device and protocol errors
  +-- MQTT connection and recovery
  +-- Ethernet and socket ownership
  +-- unknown / hidden entities
  +-- Buffer / RuntimeStore integrity
  +-- Security / HVAC / Solar / Power / Weather
  +-- watchdog state
          |
          v
REPORTS / LOGS / STATUS AREAS
```

## 28. Cycle Invariants

The runtime must maintain the following invariants:

- no secondary protocol blocks the loop indefinitely;
- physical inputs use non-blocking debounce;
- EventManager processes a bounded number of events per iteration;
- weighted tasks distribute work but do not replace intervals;
- Modbus writes respect the IP manager and arbitration;
- every network resource acquisition has a consistent release;
- automation operates through state and events;
- Introspection is not rebuilt unnecessarily;
- Home Assistant repeats subscriptions, discovery, and snapshot after reconnection;
- a failed snapshot can be recovered;
- completion flags represent actual progress;
- watchdog and diagnostics are activated at the appropriate time;
- requested state and confirmed state remain distinct.

## 29. Checklist for New Tasks

Before adding a new task, verify:

- [ ] a defined owner;
- [ ] explicit eligibility criteria;
- [ ] documented interval or weight;
- [ ] prerequisites checked;
- [ ] non-blocking execution;
- [ ] per-iteration work budget;
- [ ] controlled timeouts and retries;
- [ ] encapsulated technical state;
- [ ] output through Buffer, RuntimeStore, or EventManager;
- [ ] measurable timing;
- [ ] defined first-cycle behavior;
- [ ] recovery after errors;
- [ ] completion flags updated only after actual work;
- [ ] sufficient diagnostics;
- [ ] no duplicate hardware initialization.

## 30. Final Principle

> **The DomoManager cycle is cooperative and incremental: each component progresses only when eligible, performs bounded work, updates state and diagnostics, then returns control to the runtime.**

---

**DOMOMANAGER**  
**EXECUTION CYCLE**  
**ELIGIBILITY. PROGRESSION. BOUNDED WORK. RECOVERY.**

### 23.1 Frontend Communication Task

The Frontend TaskEngine registers a task dedicated to external communications. The task does not run every engine at the same time: it maintains a round-robin cursor and advances one engine per activation.

```text
TASK_COMMUNICATION(now)
        |
        v
   ROUND-ROBIN INDEX
        |
        +-- 0 --> WebAPIEngine::Loop(now)
        +-- 1 --> BridgeEngine::Loop(now)
        +-- 2 --> MQTTEngine::Loop(manager, now)
        |
        v
   ADVANCE INDEX AND RETURN
```

The benefit is not merely performance. Rotation makes the task budget explicit, reduces traffic concentration, and prevents a single integration from being treated as the owner of the entire cycle.

The communication task does not replace internal state machines. Web API still manages its queue, pending request, and timeout; Bridge still manages session, schema, and ACK; MQTT still manages connection, subscriptions, and publications.

### 23.2 AEE Synchronization at Cycle Completion

When Buffer reports changes, the Frontend builds AEE updates for the configured sources. DMAEE applies conversions and scaling; variables that actually changed are then registered in the registry's change list.

Bridge does not read Buffer's changed map. It reads AEE change tracking. This separation allows Buffer to remain the local operational reference while AEE transfers only the view selected for the peer.
