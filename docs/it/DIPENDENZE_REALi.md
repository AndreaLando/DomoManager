# Dipendenze fisiche verificate dal repository

Questo elenco deriva dalle direttive `#include "..."` presenti nei file caricati. Non descrive l’ownership runtime né certifica la compilazione.

- Unità sorgente/sketch analizzate: **55**.
- Direttive locali risolte verso `lib/`: **158**.
- Direttive locali non risolte nell’archivio: **8** (possono essere librerie esterne o dipendenze dell’ambiente).

## Dipendenze dirette di alcuni moduli principali

### `DMRuntime.hpp`
Include locali: `DMAutomationBuilder.hpp`, `DMDeclares.h`, `DMHotStandby.hpp`, `DMLogger.hpp`, `DMModbus.hpp`, `DMNetwork.hpp`.

### `DMFrontendEngines.hpp`
Include locali: `DMAdapterUDP.hpp`, `DMDeclares.h`, `DMFrontendOrchestrators.hpp`, `DMIntrospection.hpp`, `DMIntrusion.hpp`, `DMLogger.hpp`, `DMMQTT.hpp`, `DMOnline.hpp`, `DMPlatformModbus.hpp`, `DMPlatformNetwork.hpp`, `DMSemanticResolver.hpp`.

### `DMFrontendOrchestrators.hpp`
Include locali: `DMDeclares.h`, `DMHomeAssistant.hpp`, `DMIntrospection.hpp`, `DMLogger.hpp`, `DMSolarInverter.hpp`.

### `DMHomeAssistant.hpp`
Include locali: `DMIntrospection.hpp`.

### `DMIntrospection.hpp`
Include locali: (nessuno).

### `DMSemanticResolver.hpp`
Include locali: `DMIntrospection.hpp`.

### `DMAEE.hpp`
Include locali: `DMAEECore.hpp`, `DMBaseClassCore.hpp`, `DMBuffers.hpp`, `DMLogger.hpp`.

### `DMBridge.hpp`
Include locali: `DMAEECore.hpp`, `DMLogger.hpp`, `DMTransport.hpp`.

### `DMNetwork.hpp`
Include locali: `DMBaseClassCore.hpp`, `DMLogger.hpp`.

### `DMModbus.hpp`
Include locali: `DMBaseClassUtils.hpp`, `DMLogger.hpp`, `DMNetwork.hpp`, `DMPLC.hpp`, `DMPlatformModbus.hpp`.

## Include non risolti localmente (esempi)

- `examples/onboarding_1/DMSetup.hpp` → `DMHVAC.h`
- `examples/onboarding_1/DMSetup.hpp` → `DMMQTTEngine.hpp`
- `examples/onboarding_1/DMSetup.hpp` → `DMWebApiDefs.hpp`
- `examples/onboarding_1/DomoManager.ino` → `DMUsb.hpp`
- `examples/use_case_1/DMSetup.hpp` → `DMWebApiDefs.hpp`
- `lib/DMInterpreter.hpp` → `DMMQTTEngine.hpp`
- `src/DMSetup.hpp` → `DMHVAC.h`
- `src/DMSetup.hpp` → `DMWebApiDefs.hpp`

## Interpretazione

La presenza di un include dimostra una dipendenza testuale diretta, non la proprietà dello storage o la sequenza di esecuzione. Le dipendenze runtime e architetturali devono rimanere documentate separatamente.
