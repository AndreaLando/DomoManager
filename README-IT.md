**Language:** [English](README.md) | Italiano

# DomoManager

**Embedded Automation Framework**  
*Deterministic. Non-blocking. Local-first. Embedded-first.*

DomoManager è un framework embedded per realizzare sistemi di automazione domestica e applicazioni di controllo locale con un'architettura ispirata ai sistemi industriali.

Coordina dispositivi, stato applicativo, eventi, automazioni, domini funzionali e integrazioni esterne. Il suo obiettivo non è sostituire l'interfaccia di supervisione di Home Assistant: DomoManager governa il runtime locale, mentre Home Assistant può essere utilizzato come livello di supervisione e interazione.

> **DomoManager porta nella domotica la disciplina dei sistemi industriali: stato coerente, progressione controllata, ownership esplicita e funzionamento locale.**

[Website](https://www.domo-manager.it) · [Documentazione](https://www.domo-manager.it/biblioteca-documenti/) · [Community Facebook](https://www.facebook.com/groups/1310697874371245/) · [Contatto](mailto:mail@domo-manager.it)

---

## Perché DomoManager

Un progetto di automazione embedded deve fare più che leggere ingressi e comandare uscite. Deve coordinare il ciclo di vita dei dispositivi, mantenere uno stato condiviso coerente, gestire le comunicazioni senza bloccare il loop e recuperare in modo controllato dagli errori.

DomoManager è progettato attorno a questi principi:

- **Deterministic** — ogni componente dichiara responsabilità, prerequisiti, tempi, risorse e condizioni di recovery.
- **Non-blocking** — i protocolli e i servizi avanzano per passi limitati, senza monopolizzare il ciclo applicativo.
- **Local-first** — le funzioni essenziali risiedono nel sistema locale e non dipendono da cloud o Internet.
- **Embedded-first** — CPU, RAM, socket, bus e tempo di ciclo sono risorse da gestire esplicitamente.
- **Explicit ownership** — ogni risorsa e ogni inizializzazione hanno un owner identificabile.
- **Single source of truth** — mapping, scaling, bitmask e regole read/write appartengono al dominio proprietario, non vengono duplicati nei frontend.

## Cosa offre

| Area | Responsabilità |
|---|---|
| Runtime e stato | Buffer numerico, `DMRuntimeStore`, eventi, scheduler e callback |
| Dispositivi e I/O | Device Manager, profili hardware e `PhysicalIOManager` |
| Protocolli | Modbus TCP/RTU, MQTT, Web API e trasporti dedicati |
| Automazioni | Scene, soglie, trend, condizioni, regole composite e sequenze |
| Domini | Security, HVAC, Power, Weather, Access Control e Solar |
| Semantica | Introspection, entity model e Semantic Resolver |
| Supervisione | Home Assistant MQTT Discovery e routing dei comandi |
| Networking | Registrazione protocolli, arbitraggio, pacing e ownership dei socket |
| Affidabilità | Diagnostica, watchdog, stato frontend e meccanismi di recovery |

La presenza di un modulo nel codice non implica che sia abilitato in ogni configurazione o che ogni combinazione hardware sia già certificata. Consultare lo stato del progetto e verificare la piattaforma target prima dell'utilizzo.

## Architettura in breve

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
 SEMANTIC MODEL   MQTT / WEB API / BRIDGE
                         |
                         v
                 DMNetworkManager
                         |
                         v
                   SocketManager
```

Il progetto separa sei responsabilità: acquisizione e attuazione; stato applicativo; eventi e coordinamento; logica dei domini; modello strutturale e semantico; protocolli, frontend e risorse di rete.

## Componenti principali

### Stato applicativo

- **Buffer** — fonte autorevole dello stato numerico condiviso delle aree; gestisce valori, timestamp, change tracking, aree virtuali e diagnostica.
- **`DMRuntimeStore`** — stato tipizzato per dati che non si adattano al modello `area -> long`; include BOOL, INT32, FLOAT, stringhe e JSON a capacità fissa, accesso tramite handle, metadati, revisioni e dirty tracking.
- **Stato tecnico locale** — timer, debounce, code, connessioni, retry e macchine a stati rimangono nel componente che ne possiede il ciclo di vita.

### Runtime ed eventi

`EventManager` separa la produzione degli eventi dal loro consumo e limita il lavoro elaborato in ogni iterazione. `DMRuntime` coordina I/O fisici, ciclo Modbus, eventi, automazioni, scheduler, callback, diagnostica e watchdog.

Il runtime combina task pesati, rotazione, intervalli temporali, prerequisiti di ciclo, pacing e macchine a stati: non è un unico scheduler uniforme che esegue integralmente ogni sottosistema a ogni iterazione.

### Backend e protocolli

- **Device Manager** — dispositivi programmabili, profili, canali, associazioni con le aree e diagnostica.
- **Modbus** — TCP e RTU, selezione IP, round-robin, scritture pendenti, pacing, timeout, retry, cooldown e connessioni persistenti.
- **Physical I/O** — inizializzazione, polling, polarità, debounce non bloccante, eventi e comando uscite.
- **Web API** — client/server HTTP, richieste accodate, correlazione, timeout, autenticazione, parsing e webhook.
- **MQTT** — client e motore di mapping per la pubblicazione e la ricezione dei comandi.
- **Solar** — trasporti UART/TCP, discovery, polling, parsing, CRC, snapshot e diagnostica.

### Domain engine

- **Security** — sensori cablati, canali RT/H24/MASK/LEN, zone, armamento, allarmi, tamper, bypass, partizioni e diagnostica.
- **HVAC** — zone, setpoint, generatori, circuiti, pompe, fan coil, ACS, protezioni e servizi dell'impianto.
- **Power** — supervisione elettrica, soglie, isteresi, fault e gestione dei carichi.
- **Weather** — misure, medie mobili, transizioni, raffiche, eventi e allarmi con debounce.
- **Access Control** — lettori, normalizzazione codici, autorizzazioni, relay e callback.
- **Automation Engine** — scene, soglie, trend, bitmask, condizioni temporali e multiple, regole composite, sequenze e configurazione JSON.

### Introspection e Home Assistant

`DomoIntrospection` costruisce una vista strutturale delle entity. `DomoSemanticResolver` arricchisce il modello con tipo, unità, device class, state class, accesso e visibilità.

L'integrazione Home Assistant è organizzata in tre livelli:

1. `DMHomeAssistant` — discovery MQTT, topic, payload, availability e Device Registry;
2. `DMHAOrchestrator` — lifecycle della connessione, subscription, discovery, snapshot, aggiornamenti incrementali e recovery;
3. `HAMQTTTransport` — adattamento al client MQTT, senza trasferire al layer Home Assistant la proprietà del client.

Il comando esterno passa attraverso validazione e owner del dominio: non deve raggiungere direttamente un attuatore aggirando il modello applicativo.

### Networking e risorse

I motori di protocollo registrano le proprie esigenze in `DMNetworkManager`; `SocketManager` gestisce owner, tipo di socket, slot e lifecycle. Pacing e arbitraggio sono responsabilità esplicite: non esiste un Communication Scheduler universale che sostituisce la logica dei singoli protocolli.

### Bridge e AEE

AEE definisce una proiezione tipizzata di sorgenti locali selezionate. Il Bridge trasferisce schema e modifiche AEE verso un peer. Nella versione descritta dal sorgente analizzato, il trasporto Bridge verificato è UDP; l'adapter HTTP implementa il modello richiesta/risposta, mentre l'adapter MQTT generico è ancora un placeholder e non coincide con i client MQTT dedicati.

## Piattaforme e hardware

Il layer `DMPlatform` separa le specificità hardware dalla logica dei domini. Nel codice sono presenti percorsi per:

- Arduino Opta / core mbed;
- ESP32-S3;
- Ethernet e W5500;
- GPIO, LED diagnostici, RTC e risorse di rete;
- interfacce Modbus comuni.

La compatibilità va verificata per la precisa combinazione di scheda, core Arduino, librerie e periferiche. La presenza di un identificativo di scheda nel codice non equivale da sola a una certificazione di funzionamento.

## Avvio e modalità d'uso attuale

**Nota sul packaging:** il sorgente fornito è organizzato come firmware applicativo con header del framework e uno sketch `DomoManager.ino`. Non è ancora presentato in questo pacchetto come libreria Arduino installabile tramite Library Manager o come pacchetto PlatformIO pronto all'uso: non sono inclusi un `library.properties`, un `platformio.ini`, una matrice versionata delle dipendenze o una suite di test automatica.

Per orientarsi nel codice:

1. aprire `DomoManager.ino` come entry point dell'applicazione;
2. controllare la selezione della scheda e le astrazioni in `DMPlatform.hpp` e `DMPlatformNetwork.hpp`;
3. rivedere la configurazione applicativa in `DMSetup.hpp` e nella funzione `ConfigureFrontend()` dello sketch;
4. adattare IP, MAC, aree, dispositivi, pin e servizi alla propria installazione;
5. installare le dipendenze richieste dalla piattaforma e verificare la compilazione con le versioni effettivamente utilizzate.

Il pacchetto sorgente non specifica una combinazione completa e bloccata di versioni del core e delle librerie: per questo non viene dichiarata qui una procedura di installazione universale né una compilazione garantita.

## Struttura dei file

Il progetto attuale mantiene i moduli C++ header-only e lo sketch applicativo nella stessa cartella sorgente. I principali file da conoscere sono:

| File | Ruolo |
|---|---|
| `DM.hpp` | Facciata e modello centrale di DomoManager |
| `DMBuffers.hpp` | Stato numerico condiviso |
| `DMRuntimeStore.hpp` | Stato tipizzato tramite handle |
| `DMRuntime.hpp` | Coordinamento runtime ed eventi |
| `DMPLC.hpp` | Dispositivi e profili PLC |
| `DMModbus.hpp` | Motore Modbus |
| `DMNetwork.hpp` | Gestione rete e socket |
| `DMAutomation.hpp` / `DMAutomationBuilder.hpp` | Motore e configurazione automazioni |
| `DMFrontendEngines.hpp` | Engine applicativi e frontend |
| `DMFrontendOrchestrators.hpp` | Orchestrazione dei frontend |
| `DMHomeAssistant.hpp` | Modello Home Assistant |
| `DMIntrospection.hpp` / `DMSemanticResolver.hpp` | Modello strutturale e semantico |
| `DMSetup.hpp` | Definizioni e configurazione dell'applicazione dimostrativa |
| `DomoManager.ino` | Entry point dello sketch applicativo |

## Documentazione e supporto

- [Sito ufficiale](https://www.domo-manager.it)
- [Documentazione pubblica](https://www.domo-manager.it/biblioteca-documenti/)
- [Gruppo Facebook](https://www.facebook.com/groups/1310697874371245/)
- [Pagina Facebook](https://www.facebook.com/people/DOMO-Manager/61573260488406)
- Email: [mail@domo-manager.it](mailto:mail@domo-manager.it)

## Contribuire

Prima di proporre un nuovo modulo o una modifica, descrivere:

- responsabilità e owner;
- dipendenze e stato condiviso coinvolto;
- eventi prodotti e consumati;
- criterio di progressione, timeout e retry;
- risorse utilizzate e relativo lifecycle;
- recovery e diagnostica;
- piattaforme e configurazioni effettivamente verificate.

Ogni contributo dovrebbe preservare ownership unica, lavoro limitato per iterazione, validazione degli indici e delle scale, gestione dello stato non inizializzato e assenza di mapping specifici dell'impianto nei moduli generici.

## Stato del progetto

DomoManager è in evoluzione. Architettura, firmware, documentazione e distribuzione devono avanzare insieme. Prima di considerare stabile una funzione occorre verificarne il comportamento sulla piattaforma target, il recovery, l'uso delle risorse, la diagnostica e l'assenza di regressioni.

**Prima di riutilizzare o distribuire il codice:** verificare la licenza applicabile. Nel pacchetto sorgente analizzato non è presente un file `LICENSE`; i termini di riutilizzo e distribuzione devono quindi essere chiariti nel repository.

---

**DOMOMANAGER** · **THE OPERATING SYSTEM FOR THE HOME**  
*State. Events. Ownership. Progression.*
