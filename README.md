# DomoManager

**Embedded Automation Framework**  
*Deterministic. Non-blocking. Local-first. Embedded-first.*

**Language:** English | [Italiano](README-IT.md)

DomoManager is an embedded framework for building home automation and local control systems with an architecture inspired by industrial automation. It coordinates devices, shared application state, events, automations, functional domains, and external integrations.

**It is not a replacement for the Home Assistant user interface.** DomoManager runs local control logic; Home Assistant can provide supervision and interaction.

> Bring industrial-system discipline to home automation: coherent state, bounded progression, explicit resource ownership, and local operation.

[Website](https://www.domo-manager.it) · [Documentation](https://www.domo-manager.it/biblioteca-documenti/) · [Community](https://www.facebook.com/groups/1310697874371245/) · [Contact](mailto:mail@domo-manager.it)

## What can you build?

- **Wired I/O automation:** read physical inputs, control outputs, and coordinate devices through Modbus and local I/O.
- **Local rules and scenes:** combine conditions, thresholds, trends, sequences, and scheduling without depending on a cloud service.
- **Supervised installations:** expose application entities to Home Assistant through the project's MQTT Discovery integration while keeping control logic local.
- **Integrated building functions:** explore the Security, HVAC, Power, Weather, Access Control, and Solar modules where supported by your configuration.

These are framework capabilities, not claims that every combination of board, device, and module is production-certified. Check the target platform and test the configuration before deployment.

## Start here

DomoManager is currently a **source-oriented embedded framework**, not a one-click appliance or a universally packaged Arduino library. A complete, pinned dependency matrix and universal installation procedure are not yet provided.

1. Explore the [examples](examples/) and [documentation](docs/) to choose a suitable application and platform.
2. Open `DomoManager.ino` as the application entry point in the relevant source/sketch directory.
3. Check board selection and platform abstractions in `DMPlatform.hpp` and `DMPlatformNetwork.hpp`.
4. Review `DMSetup.hpp` and the sketch's `ConfigureFrontend()` function.
5. Adapt network addresses, device mappings, areas, pins, and enabled services to **your** installation.
6. Install dependencies appropriate to your board/core version, compile, and validate behavior on the target hardware before connecting actuators.

**Important:** the repository does not currently establish a universal tested combination of board core and library versions. The steps above are an orientation guide, not a guaranteed build recipe. See the [project status](#project-status) and [license](LICENSE.md).

## Why DomoManager?

An embedded automation system must do more than read inputs and switch outputs. It must coordinate device lifecycles, maintain consistent shared state, advance communications without blocking the main loop, and recover predictably from errors.

- **Deterministic:** components define responsibilities, prerequisites, timing, resources, and recovery conditions.
- **Non-blocking:** protocols and services advance through bounded steps instead of monopolizing the application loop.
- **Local-first:** essential logic runs locally, without requiring the Internet or cloud services.
- **Embedded-first:** CPU, RAM, sockets, buses, and cycle time are explicitly managed resources.
- **Explicit ownership:** every resource and initialization has an identifiable owner.
- **Single source of truth:** mapping, scaling, bitmasks, and read/write semantics belong to their owning domain, rather than being duplicated in frontends.

## Features at a glance

| Area | Responsibilities |
|---|---|
| Runtime and state | Numeric Buffer, `DMRuntimeStore`, events, scheduler, callbacks |
| Devices and I/O | Device Manager, hardware profiles, `PhysicalIOManager` |
| Protocols | Modbus TCP/RTU, MQTT, Web API, dedicated transports |
| Automation | Scenes, thresholds, trends, conditions, composite rules, sequences |
| Functional domains | Security, HVAC, Power, Weather, Access Control, Solar |
| Semantics | Introspection, entity model, Semantic Resolver |
| Supervision | Home Assistant MQTT Discovery and command routing |
| Networking | Protocol registration, arbitration, pacing, socket ownership |
| Reliability | Diagnostics, watchdog, frontend status, recovery mechanisms |

The presence of a module in the code does not mean it is enabled in every configuration or that every hardware combination has been validated.

## Architecture overview

The physical layer feeds backend drivers, which update shared numeric and typed state. Runtime and events coordinate domain engines and automations. Introspection, semantic models, and protocol engines expose state and commands to external clients.

```text
PHYSICAL DEVICES / I/O
          |
          v
   BACKENDS & DRIVERS
          |
     +----+----+
     |         |
     v         v
  BUFFER   DMRuntimeStore
     |         |
     +----+----+
          |
          v
 EVENT MANAGER / DMRuntime
          |
     +----+----------------+
     |                     |
     v                     v
 DOMAIN ENGINES       AUTOMATION ENGINE
     |                     |
     +----------+----------+
                |
                v
      APPLICATION STATE / COMMANDS
                |
        +-------+--------+
        |                |
        v                v
  INTROSPECTION     PROTOCOL ENGINES
        |                |
        v                v
  SEMANTIC MODEL     MQTT / WEB API / BRIDGE
```

### Shared state

- **Buffer:** numeric shared application areas, including their state and associated diagnostics.
- **`DMRuntimeStore`:** typed values accessed through handles for state that does not naturally fit a numeric area.
- **Internal engine state:** timers, queues, retries, and state machines remain with the components that own them.

### Runtime and events

`EventManager` decouples producers from consumers. `DMRuntime` coordinates bounded progression across physical I/O, protocol cycles, automation, scheduling, diagnostics, and other application work. Not every subsystem runs to completion on every loop iteration.

### Backend and protocols

Device and physical I/O management connect the application to hardware. Modbus TCP/RTU, MQTT, Web API, Bridge, and other transports have their own lifecycle, progress, timeout, and recovery requirements.

### Domain engines and automation

Domain engines address application areas such as Security, HVAC, Power, Weather, Access Control, and Solar. The Automation Engine handles declarative rules and coordinated actions. Availability depends on configuration and platform.

### Introspection and Home Assistant

Introspection and semantic resolution describe application entities and their capabilities. Home Assistant integration is a supervision interface, not the authoritative controller for the local runtime.

### Networking and resources

`DMNetworkManager` coordinates registered protocols, arbitration, pacing, and protocol state. `SocketManager` tracks socket ownership, kind, slot, and lifecycle. Each protocol should define its owner, progression policy, priority or pacing, timeout, retry, resource needs, release conditions, and diagnostics.

### Bridge and AEE

Bridge/AEE provides an integration path for external clients and controls. As with other protocol interfaces, command semantics and resource ownership remain with the appropriate domain or component.

## Platforms and hardware

DomoManager includes platform abstractions for embedded targets, including Arduino Opta and ESP32-related development. **Do not assume identical feature coverage or pin/network behavior across boards.** Review the platform headers and the specific example before building or wiring an installation.

For a first practical test, use an isolated bench setup and validate each input/output mapping before connecting real loads. A documented 4DI + 4DO Modbus test bench is a useful future onboarding example, but is not presented here as a fully verified, ready-to-run package.

## Project files

The current project uses C++ header-oriented modules and an application sketch. Important entry points and modules include:

| File | Role |
|---|---|
| `DM.hpp` | Main facade and DomoManager model |
| `DMBuffers.hpp` | Shared numeric state |
| `DMRuntimeStore.hpp` | Handle-based typed state |
| `DMRuntime.hpp` | Runtime and event coordination |
| `DMPLC.hpp` | Devices and PLC profiles |
| `DMModbus.hpp` | Modbus engine |
| `DMNetwork.hpp` | Network and socket management |
| `DMAutomation.hpp` / `DMAutomationBuilder.hpp` | Automation engine and configuration |
| `DMFrontendEngines.hpp` | Application engines and frontends |
| `DMFrontendOrchestrators.hpp` | Frontend orchestration |
| `DMHomeAssistant.hpp` | Home Assistant model |
| `DMIntrospection.hpp` / `DMSemanticResolver.hpp` | Structural and semantic model |
| `DMSetup.hpp` | Example application definitions and configuration |
| `DomoManager.ino` | Application sketch entry point |

Locate these files within the provided source/example structure; the table describes their roles, not a claim that each file is at repository root.

## Documentation and support

- [Official website](https://www.domo-manager.it)
- [Public documentation](https://www.domo-manager.it/biblioteca-documenti/)
- [Repository documentation](docs/)
- [Examples](examples/)
- [Facebook group](https://www.facebook.com/groups/1310697874371245/)
- [Facebook page](https://www.facebook.com/people/DOMO-Manager/61573260488406)
- Email: [mail@domo-manager.it](mailto:mail@domo-manager.it)
- [Italian README](README-IT.md)

## Contributing

Before proposing a new module or modification, describe:

- responsibility and resource owner;
- dependencies and affected shared state;
- events produced and consumed;
- progression policy, timeout, and retry;
- resource lifecycle;
- recovery and diagnostics;
- platforms and configurations actually tested.

Contributions should preserve single ownership, bounded work per iteration, index and scale validation, handling of uninitialized state, and separation of installation-specific mappings from generic modules. See [CONTRIBUTING.md](CONTRIBUTING.md).

## Project status

DomoManager is evolving. Architecture, firmware, documentation, and distribution must progress together. Before treating a feature as stable, verify it on the target platform, including recovery, resource usage, diagnostics, and regressions.

### License

The repository includes [LICENSE.md](LICENSE.md), which specifies **non-commercial use by default** and requires prior written authorization for commercial use. **Do not assume an OSI-approved open-source license or unrestricted commercial redistribution.** Review the complete terms before reuse or distribution; contact [mail@domo-manager.it](mailto:mail@domo-manager.it) for commercial licensing.

---

**DOMOMANAGER** · **THE OPERATING SYSTEM FOR THE HOME**  
*State. Events. Ownership. Progression.*
