# DomoManager Changelog / Registro delle modifiche

**Language:** [English](#changelog-english) | [Italiano](#registro-delle-modifiche-italiano)

**Release:** [`v0.1.0-beta`](https://github.com/AndreaLando/DomoManager/releases/tag/v0.1.0-beta) · **Status:** Beta / Pre-release

The English and Italian sections cover the same release history. / Le sezioni inglese e italiana descrivono lo stesso storico di rilascio.

---

# Changelog (English)

This document records significant DomoManager changes. Entries distinguish additions, architectural changes, fixes, deprecations, known limitations, and planned work.

> Entries describe changes documented in the project, not universal validation on every board. The `v0.1.0-beta` grouping follows the maintainer's confirmation that the tag was created from the latest commit. Planned work remains planned, not shipped functionality.

## [Unreleased]

No post-release changes are recorded here yet.

## [0.1.0-beta]

First public Beta release. The following material was previously listed under `Unreleased` in the supplied changelog.

### Added

#### RuntimeStore and typed state
- Introduced `DMRuntimeStore` alongside the numeric Buffer.
- Added O(1) handle-based access.
- Added `BOOL`, `INT32`, `FLOAT`, `STRING32`, `STRING64`, `JSON128`, and `JSON256` types.
- Added access control, metadata, revisions, dirty tracking, and memory guards.
- Added runtime IDs to Introspection and Home Assistant models.

#### Introspection and semantic model
- Introduced `DomoIntrospection` to build the structural model without duplicating configuration.
- Added origin, group, relation, source references, and `implementationOnly` flags.
- Introduced `DomoSemanticResolver` for kind, units, device/state classes, access, and visibility.
- Added logical groups for controllers, physical devices, Security, and Solar.
- Added diagnostics for `UNKNOWN`, hidden, and implementation-only entities.

#### Home Assistant (`DMHAOrchestrator`)
- Added MQTT Discovery generation from the semantic model.
- Added a Device Registry for controllers, physical devices, Security, and Solar.
- Added topics for Buffer areas and RuntimeStore variables.
- Added availability, command subscriptions, initial snapshots, and incremental updates.
- Added the `PendingState` queue and inbound routing to Buffer, EventManager, or RuntimeStore.
- Added full recovery after disconnection.

#### Events and physical I/O
- Introduced `PhysicalIOManager` for polling, active-level conversion, and non-blocking debounce.
- Added dedicated input event sources and output consumers.
- Added implicit retry when pushing to the event queue fails.
- Consolidated producer/consumer separation through `EventManager`.

#### Networking and platforms
- Added a shared `DMPlatform` backend for Opta and ESP32-S3.
- Added common Ethernet and Modbus backends.
- Added W5500 and TCA9554 support for the intended ESP32-S3 platform.
- Introduced `DMNetworkManager` and `SocketManager` for arbitration, pacing, ownership, and network resource lifecycles.
- Added common technical frontend state through `FrontendStatus`.

#### Power, Weather, Solar, and Web API
- Added `PowerSupervisor` with validation, hysteresis, alarms, additional signals, and snapshots.
- Added Weather processing with moving averages, day/night, rain, gusts, and event debounce.
- Added Solar UART/TCP transports, discovery, paced polling, CRC, and snapshots.
- Added non-blocking Web API client/server processing with queues, response correlation, authentication, and parsing.
- Added application profiles for access control and Web API devices.

### Changed

#### State model
- Defined Buffer as the authoritative source of shared numeric application state.
- Defined RuntimeStore as the authoritative source of typed application state.
- Kept internal technical state under the ownership of each engine.
- Assigned route, toggle, and split behavior to their logic managers rather than Buffer storage.

#### Execution cycle
- Documented `DMRuntime::loop()` as a cooperative incremental loop.
- Separated I/O polling, Modbus progression, bounded event handling, and weighted tasks.
- Formalized `ipCycleCompleted`, `backendCycleDone`, and `backend1StCycleDone`.
- Bounded work per iteration to preserve runtime progression.
- Added callback timing, fixed-point averages, and spike detection.

#### Modbus
- Added controlled precedence for pending writes.
- Preserved `ShouldQuery()`, pacing, cooldown, and arbitration in write cycles.
- Updated protocol status through `DMNetworkManager`.
- Distinguished a started cycle from an actually executed cycle.

#### Security
- Consolidated state, memory, new-event, and silencing bitmasks.
- Made read/write paths symmetrical through shared codecs and helpers.
- Kept canonical bit definitions within the Security domain.
- Avoided duplicated mappings in the Home Assistant frontend.

#### MQTT
- Introduced normalized inbound messages for numeric, text, raw, and Home Assistant commands.
- Added area, runtime handle, Runtime ID, type, and message origin.
- Clarified the temporary lifetime of topic and payload during synchronous callbacks.

#### Documentation
- Refactored philosophy, overview, architecture, dependencies, diagrams, data flow, execution cycle, and README.
- Separated physical, architectural, and runtime-dependency graphs.
- Normalized headings, diagrams, terminology, and ownership.
- Replaced the universal Communication Scheduler model with actual protocol/orchestrator lifecycles.
- Documented the actual `Task_Communication` round-robin for Web API, Bridge, and MQTT.
- Aligned Italian and English READMEs and architecture documentation.

### Fixed
- Corrected the architectural description of Buffer so it does not own all technical state.
- Corrected the uniform Task Engine description to reflect weighted tasks, intervals, callbacks, and state machines.
- Clarified that there is no universal scheduler for all protocols; Web API, Bridge, and MQTT share the frontend `Task_Communication` round-robin.
- Clarified that a cycle completes only after actual progression.
- Clarified restoration of subscriptions, availability, discovery, and snapshots after disconnection.
- Distinguished requested commands from confirmed state.
- Formalized single ownership of hardware initialization.

### Deprecated
- Direct handling of complex communication in application code when a dedicated engine/orchestrator exists.
- Parallel Home Assistant maps for bitmasks or semantics owned by domain engines.
- Installation-specific `AREA_*` IDs in generic modules.
- Repeated Runtime ID lookups in normal execution where handles are available.
- The assumption of one timed round-robin scheduler for all communications; the specific frontend `Task_Communication` round-robin remains documented.

### Known issues
- Platform initialization must have a single owner to avoid duplicate calls.
- Weather getters must handle the period before the first valid sample.
- Weather configuration must use the intended readers and areas.
- Installation credentials, codes, and secrets must not enter public documentation or distributed sources.
- Solar floating-point snapshot comparisons need a consistent policy.
- Concurrent Ethernet services require target-platform validation.
- `std::initializer_list` APIs require storage with compatible lifetime.
- Web API definitions must use valid enum and type values.

### Planned
- Consolidate Opta and ESP32-S3 testing.
- Load-test concurrent Ethernet services.
- Test MQTT recovery and Home Assistant snapshots.
- Expand Hot Standby, RS485, Web API, and Solar testing.
- Improve diagnostics for sockets, queues, timing, and backlog.
- Automate physical dependency checks against actual `#include` directives.
- Harden configuration and secret management.
- Expand tests for Buffer, RuntimeStore, EventManager, and domain engines.

### Additional Beta documentation

#### AEE, Bridge, and adapters
- Clarified that AEE is a typed projection of selected local sources, not the general MQTT or Web API repository.
- Documented the distinct roles of `AEEManagement`, `AEERegistry`, `DMAEE`, `AEEProtocol`, and Bridge.
- Documented `BufferArea / GenericSensor / Function -> DMAEE -> AEERegistry -> Bridge`.
- Documented the operational UDP transport for Bridge.
- Distinguished the operational HTTP adapter from the placeholder `MqttAdapter`.

#### Frontend communication orchestration
- Documented `Task_Communication` as shared by Web API, Bridge, and MQTT.
- Documented the internal round-robin that advances one service per activation.
- Kept internal engine lifecycles and independent Modbus/Solar cycles separate.

## Historical Beta phase: Architecture and Runtime Stabilization

This phase consolidated Beta runtime architecture, focusing on determinism, non-blocking execution, diagnostics, and embedded resource usage.

### Added

#### Frontend orchestration
- Introduced a centralized structure for frontend task definition, configuration, and execution.
- Added Security/Sensors, HVAC, Averages, and communication tasks.
- Added intervals, enablement, and dedicated callbacks.
- Added frontend cycle completion detection.

#### Communication scheduling
- Introduced `Task_Communication` for Bridge, MQTT, and Web API in the Beta phase.
- Added task intervals, enablement, and callbacks.
- Implemented an internal round-robin distributing execution of the three services over time.
- Reduced simultaneous pressure on Ethernet and socket resources.

#### Frontend engines
- Integrated HVAC into the frontend cycle.
- Integrated Security/Sensors updates only on changes.
- Integrated average calculation into the frontend cycle.
- Preserved separation between application tasks and communication services.

### Changed

#### Frontend cycle
- Made backend, Buffer update, frontend tasks, and cycle completion sequencing more explicit.
- Preserved frontend cycle completion/reset APIs.
- Separated communication execution policy from application logic.

#### Communication services
- Bridge, MQTT, and Web API retain independent states/lifecycles while sharing frontend progression.
- HTTP operations retain queues and request/response correlation.
- MQTT remains an integration layer for Home Assistant, Zigbee2MQTT, and other ecosystems.
- Reinforced non-blocking requirements for Modbus, MQTT, Web API, Bridge, and HMI.

#### Resource management
- Made Ethernet resource pressure from HMI, MQTT, Modbus TCP, Bridge, and Web API explicit.
- Added control objectives for timeouts, retries, connections, and socket saturation.
- Integrated resource management into runtime diagnostics.

### Performance
- Retained O(1) Buffer lookup and area change tracking.
- Retained O(1) moving averages in Weather.
- Reduced unnecessary frontend runs through intervals and enablement.
- Distributed communication work over time.

### Diagnostics
- Added checks for tasks, scheduler, communication, Buffer, devices, RTC, Security, HVAC, Power, Weather, and watchdog.
- Distinguished slow tasks, slow communication, timeouts, device errors, and resource pressure.

### Stability
- Reduced potentially blocking operations.
- Gated tasks requiring valid data on power-on cycle completion.
- Preserved master/slave separation in the Hot Standby model.
- Preserved the distinction between local functions and optional cloud integrations.

### Limitations
- Communication scheduling tuning; Ethernet socket optimization; detailed timing diagnostics; Web API profiles; Power auto-tuning; Hot Standby testing; concurrent Ethernet service testing; graphical configuration tools.

### Towards RC1
- Per-task timing diagnostics; Ethernet resource diagnostics; socket monitoring; timeout management; JSON editor; additional Web API profiles; diagnostic dashboard; Solar and DHW improvements; more heat pump support; RS485, Hot Standby, and Ethernet load tests.

## Conventions for future releases

Use applicable headings: `Added`, `Changed`, `Fixed`, `Deprecated`, `Removed`, `Security`, `Known issues`, and `Planned`.

Each entry should describe a verifiable change, avoid duplicating architecture docs, identify breaking changes and migrations, distinguish shipped/fixed/deprecated/planned work, avoid unconfirmed dates or versions, and preserve exact class/method/file identifiers in code formatting.

---

# Registro delle modifiche (Italiano)

Questo documento registra le modifiche significative di DomoManager. Le voci distinguono funzionalità introdotte, modifiche architetturali, correzioni, elementi deprecati, limitazioni note e attività pianificate.

> Il changelog descrive modifiche documentate nel progetto. La presenza di un componente non implica validazione su tutte le piattaforme. La collocazione sotto il tag segue l'indicazione che `v0.1.0-beta` è stato creato sull'ultimo commit; le attività pianificate restano obiettivi, non funzionalità rilasciate.

## [Unreleased]

Nessuna modifica successiva alla release è ancora registrata in questo documento.

## [0.1.0-beta]

Prima release Beta pubblica. Le voci seguenti erano precedentemente raccolte sotto `Unreleased` nel changelog fornito.

### Added

#### RuntimeStore e stato tipizzato

- introdotto `DMRuntimeStore` come storage complementare al Buffer numerico;
- aggiunto accesso O(1) tramite handle;
- aggiunto supporto per `BOOL`, `INT32`, `FLOAT`, `STRING32`, `STRING64`, `JSON128` e `JSON256`;
- aggiunti controllo accessi, metadati, revisioni, dirty tracking e memory guard;
- aggiunto supporto agli ID runtime nei modelli Introspection e Home Assistant.

#### Introspection e modello semantico

- introdotto `DomoIntrospection` per costruire il modello strutturale senza duplicare la configurazione;
- aggiunti origin, group, relation, riferimenti alla sorgente e flag `implementationOnly`;
- introdotto `DomoSemanticResolver` per assegnare kind, unità, device class, state class, accesso e visibilità;
- aggiunti gruppi logici per controller, device fisici, Security e Solar;
- aggiunta diagnostica per entity `UNKNOWN`, hidden e implementation-only.

#### Home Assistant (`DMHAOrchestrator`)

- aggiunta generazione MQTT Discovery dal modello semantico;
- aggiunto Device Registry per controller, dispositivi fisici, Security e Solar;
- aggiunti topic per aree Buffer e variabili RuntimeStore;
- aggiunti availability, subscription dei comandi, snapshot iniziale e aggiornamenti incrementali;
- aggiunta coda `PendingState`;
- aggiunto routing inbound verso Buffer, EventManager o RuntimeStore;
- aggiunto recovery completo dopo disconnessione.

#### Eventi e Physical I/O

- introdotto `PhysicalIOManager` per polling, active-level conversion e debounce non bloccante;
- aggiunte source dedicate per ingressi e consumer delle uscite;
- aggiunto retry implicito quando la push nella coda eventi non riesce;
- consolidato l'uso di `EventManager` per separare produzione e consumo degli eventi.

#### Networking e piattaforme

- aggiunto il backend comune `DMPlatform` per Opta ed ESP32-S3;
- aggiunti backend condivisi per Ethernet e Modbus;
- aggiunto supporto W5500 e TCA9554 sulla piattaforma ESP32-S3 prevista;
- introdotti `DMNetworkManager` e `SocketManager` per arbitraggio, pacing, ownership e lifecycle delle risorse di rete;
- aggiunto stato tecnico comune dei frontend tramite `FrontendStatus`.

#### Power, Weather, Solar e Web API

- aggiunto `PowerSupervisor` con validazione, isteresi, allarmi, segnali extra e snapshot;
- aggiunto engine Weather con medie mobili, giorno/notte, pioggia, raffiche e debounce degli eventi;
- aggiunto supporto Solar con trasporti UART/TCP, discovery, polling con pacing, CRC e snapshot;
- aggiunto motore Web API client/server non bloccante con code, correlazione delle risposte, autenticazione e parsing;
- aggiunti profili applicativi per controllo accessi e dispositivi Web API.

### Changed

#### Modello dello stato

- il Buffer è definito come fonte autorevole dello stato applicativo numerico condiviso;
- RuntimeStore è definito come fonte autorevole dello stato applicativo tipizzato;
- lo stato tecnico interno resta sotto l'ownership dei rispettivi engine;
- route, toggle e split sono attribuiti ai relativi manager logici e non allo storage Buffer.

#### Ciclo di esecuzione

- documentato `DMRuntime::loop()` come ciclo cooperativo e incrementale;
- separati polling I/O, avanzamento Modbus, elaborazione limitata degli eventi e task pesati;
- formalizzati `ipCycleCompleted`, `backendCycleDone` e `backend1StCycleDone`;
- limitato il lavoro per iterazione per preservare la progressione del runtime;
- aggiunte misurazione dei callback, media fixed-point e rilevazione degli spike.

#### Modbus

- aggiunta precedenza controllata per le scritture pendenti;
- mantenuti `ShouldQuery()`, pacing, cooldown e arbitraggio anche nei cicli di scrittura;
- aggiornato lo stato del protocollo attraverso `DMNetworkManager`;
- distinto ciclo avviato da ciclo realmente eseguito.

#### Security

- consolidate bitmask di stato, memoria, nuovi eventi e tacitazione;
- resi simmetrici i percorsi read/write tramite codec e helper condivisi;
- mantenuta nel dominio Security la definizione canonica dei bit;
- evitata la duplicazione delle mappe nel frontend Home Assistant.

#### MQTT

- introdotto un messaggio inbound normalizzato per mapping numerici, testuali, raw e comandi Home Assistant;
- aggiunti area, runtime handle, Runtime ID, tipo e origine del messaggio;
- chiarita la validità temporanea di topic e payload durante la callback sincrona.

#### Documentazione

- rifattorizzati filosofia, panoramica, architettura, dipendenze, diagrammi, flusso dati, ciclo di esecuzione e README;
- separati grafo fisico, grafo architetturale e dipendenze runtime;
- normalizzati heading, diagrammi, terminologia e ownership;
- sostituito il modello del Communication Scheduler universale con i lifecycle effettivi dei protocolli e degli orchestratori;
- documentato il round-robin reale di `Task_Communication` per Web API, Bridge e MQTT;
- allineati README italiano, README inglese e documentazione architetturale.

### Fixed

- corretta la rappresentazione architetturale del Buffer, evitando di attribuirgli tutto lo stato tecnico del sistema;
- corretta la rappresentazione uniforme del Task Engine, allineandola a task pesati, intervalli, callback e macchine a stati;
- corretta la rappresentazione delle comunicazioni: non esiste uno scheduler universale per tutti i protocolli, mentre Web API, Bridge e MQTT condividono il round-robin del Frontend;
- chiarito che un ciclo è completato solo dopo progressione reale;
- chiarita la necessità di ripristinare subscription, availability, discovery e snapshot dopo una disconnessione;
- chiarita la distinzione tra comando richiesto e stato realmente confermato;
- formalizzata l'ownership unica dell'inizializzazione hardware.

### Deprecated

- gestione diretta di comunicazioni complesse nel percorso applicativo quando è disponibile un engine o orchestratore dedicato;
- mappe Home Assistant parallele per bitmask o semantica già possedute dai domain engine;
- uso di ID `AREA_*` specifici dell'installazione nei moduli generici;
- uso di ricerche ripetute per Runtime ID nel percorso ordinario quando è disponibile un handle;
- assunzione che tutti i servizi di comunicazione condividano lo stesso scheduler timed round-robin; resta documentato il round-robin specifico del `Task_Communication` Frontend.

### Known issues

- l'inizializzazione platform deve rimanere in un solo componente proprietario, evitando chiamate duplicate;
- i getter Weather devono gestire esplicitamente il periodo precedente al primo campione valido;
- la configurazione Weather deve utilizzare reader e aree effettivamente dedicate;
- credenziali, codici e segreti di installazione non devono essere inclusi nella documentazione pubblica o nel repository distribuito;
- i confronti degli snapshot Solar devono applicare una politica coerente per i valori floating-point;
- le configurazioni con più servizi Ethernet simultanei richiedono verifica sulla piattaforma target;
- le API basate su `std::initializer_list` richiedono storage con durata compatibile;
- le definizioni Web API devono utilizzare valori validi per i rispettivi enum e tipi.

### Planned

- consolidamento dei test Opta ed ESP32-S3;
- test di carico per configurazioni Ethernet concorrenti;
- test del recovery MQTT e dello snapshot Home Assistant;
- test estesi Hot Standby, RS485, Web API e Solar;
- diagnostica più dettagliata di socket, code, tempi e backlog;
- verifica automatica delle dipendenze fisiche dagli `#include` reali;
- hardening della configurazione e gestione sicura dei secret;
- ulteriore copertura dei test per Buffer, RuntimeStore, EventManager e domain engine.

### Documentazione aggiuntiva della Beta

#### AEE, Bridge e adapter
- chiarito che AEE è una proiezione tipizzata di sorgenti locali selezionate e non il repository generale di MQTT o Web API;
- documentate le responsabilità distinte di `AEEManagement`, `AEERegistry`, `DMAEE`, `AEEProtocol` e Bridge;
- documentata la catena `BufferArea / GenericSensor / Function -> DMAEE -> AEERegistry -> Bridge`;
- documentato il trasporto UDP operativo per Bridge;
- distinto l'adapter HTTP operativo dal `MqttAdapter` ancora placeholder.

#### Orchestrazione delle comunicazioni Frontend
- documentato `Task_Communication` come task condiviso da Web API, Bridge e MQTT;
- documentato il round-robin interno che avanza un solo servizio per attivazione;
- mantenuti separati i lifecycle interni degli engine e i cicli indipendenti di Modbus e Solar.

## Cronologia della fase Beta

## [Beta - Architecture and Runtime Stabilization]

Questa fase consolida l'architettura runtime della Beta pubblica, con particolare attenzione a determinismo, non-blocking, diagnostica e uso delle risorse embedded.

### Added

#### Orchestrazione frontend

- introdotta una struttura centralizzata per definizione, configurazione ed esecuzione dei task frontend;
- aggiunti task per Security/Sensors, HVAC, Averages e comunicazioni;
- aggiunti intervalli, abilitazione e callback dedicate;
- aggiunto il rilevamento del completamento del ciclo frontend.

#### Scheduling delle comunicazioni

- introdotto `Task_Communication` per Bridge, MQTT e Web API nella fase Beta;
- aggiunti intervallo, abilitazione e callback del task;
- implementato un round-robin interno che distribuisce nel tempo l'esecuzione dei tre servizi;
- ridotta la concorrenza temporale sulle risorse Ethernet e socket.

#### Frontend engine

- integrato HVAC nel ciclo frontend;
- integrato il ciclo Security/Sensors con aggiornamenti solo in presenza di variazioni;
- integrato il calcolo delle medie nel ciclo frontend;
- mantenuta la separazione tra task applicativi e servizi di comunicazione.

### Changed

#### Ciclo frontend

- resa più esplicita la sequenza backend, aggiornamento Buffer, task frontend e completamento del ciclo;
- mantenute le API di completamento e reset del ciclo frontend;
- separata la politica di esecuzione delle comunicazioni dalla logica applicativa.

#### Servizi di comunicazione

- Bridge, MQTT e Web API mantengono stato e lifecycle indipendenti, pur condividendo il task di avanzamento Frontend;
- le operazioni HTTP mantengono code e correlazione request/response;
- MQTT rimane un livello di integrazione verso Home Assistant, Zigbee2MQTT e altri ecosistemi;
- rafforzato il requisito non-blocking per Modbus, MQTT, Web API, Bridge e HMI.

#### Resource management

- resa esplicita la pressione esercitata da HMI, MQTT, Modbus TCP, Bridge e Web API sulle risorse Ethernet;
- aggiunti obiettivi di controllo per timeout, retry, connessioni e saturazione dei socket;
- integrata la gestione delle risorse nella diagnostica runtime.

### Performance

- mantenuto lookup O(1) del Buffer;
- mantenuto change tracking delle aree;
- mantenute medie mobili O(1) nel dominio Weather;
- ridotte esecuzioni frontend non necessarie tramite intervalli e abilitazione;
- distribuite le comunicazioni nel tempo.

### Diagnostics

- aggiunti controlli per task, scheduler, comunicazioni, Buffer, dispositivi, RTC, Security, HVAC, Power, Weather e watchdog;
- distinta la diagnostica tra task lento, comunicazione lenta, timeout, errore dispositivo e pressione sulle risorse.

### Stability

- ridotte le operazioni potenzialmente bloccanti;
- subordinati i task dipendenti da dati validi al completamento del power-on cycle;
- mantenuta la separazione master/slave nel modello Hot Standby;
- mantenuta la distinzione tra funzioni locali e integrazioni cloud opzionali.

### Limitations

La fase rimane Beta. Le aree dichiarate per ulteriore lavoro comprendono:

- tuning dello scheduling delle comunicazioni;
- ottimizzazione delle socket Ethernet;
- diagnostica dettagliata dei tempi;
- profili Web API;
- auto-tuning Power;
- test Hot Standby;
- test con più servizi Ethernet simultanei;
- strumenti grafici di configurazione.

### Towards RC1

Gli obiettivi dichiarati verso RC1 comprendono:

- diagnostica dei tempi per task;
- diagnostica delle risorse Ethernet;
- monitoraggio socket;
- gestione dei timeout;
- editor JSON;
- ulteriori profili Web API;
- dashboard diagnostica;
- miglioramenti Solar e ACS;
- supporto a ulteriori pompe di calore;
- test RS485, Hot Standby ed Ethernet sotto carico.

## Convenzioni per le prossime release

Ogni nuova release dovrebbe utilizzare le sezioni pertinenti tra:

```text
Added
Changed
Fixed
Deprecated
Removed
Security
Known issues
Planned
```

Ogni voce dovrebbe:

- descrivere una modifica verificabile;
- evitare di duplicare il README o la documentazione architetturale;
- indicare breaking change o migrazioni necessarie;
- distinguere implementato, corretto, deprecato e pianificato;
- evitare date o versioni non confermate;
- mantenere nomi di classi, metodi e file in formato codice.
