# Aggiornamento documentazione GitHub

Questa revisione mantiene il taglio descrittivo dei documenti e aggiorna i punti legati alle implementazioni più recenti.

## Correzioni principali

- descritto il round-robin del `Task_Communication` del Frontend per Web API, Bridge e MQTT;
- separato il task di comunicazione Frontend dai lifecycle di Modbus, Solar e altri sottosistemi;
- chiarito che AEE è una proiezione tipizzata e non il repository obbligatorio di MQTT o Web API;
- documentata la catena `Buffer/GenericSensor/Function -> DMAEE -> AEERegistry -> Bridge`;
- chiariti ownership e ruoli di AEEManagement, AEERegistry, DMAEE, AEEProtocol e Bridge;
- documentato che DeviceMessageEngine consegna le risposte a callback applicative;
- precisato il ruolo di Introspection e Semantic Resolver nelle proiezioni Home Assistant;
- distinti gli adapter operativi dai placeholder;
- corrette le estensioni dei file sorgente verificati nel diagramma delle dipendenze;
- reso condizionale il ruolo di DMNetworkManager per i protocolli che vi sono effettivamente integrati.

## Criterio editoriale

Il testo evita di trasformare la documentazione GitHub in una reference API. Le classi vengono nominate quando servono a spiegare ownership, flussi o confini; i dettagli minuti delle firme restano nel codice e nella documentazione tecnica di livello inferiore.
