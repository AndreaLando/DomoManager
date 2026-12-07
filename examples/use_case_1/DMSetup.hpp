#pragma once

/* ============================================================================
   SVILUPPATORE
   ============================================================================

   Nome:            Andrea Lando
   Contatto:        mail@domo-manager.it
  
   Versione modulo: 1.0.0
   Ultima modifica: 2026‑03‑24
   Note:
                    • Nessuna

   ============================================================================ */


#include <ArduinoJson.h>
#include "DM.hpp"
#include "DMHVAC.hpp"
#include "DMWeather.hpp"
#include "DMWiredSensors.hpp"
#include "DMDiagnostic.hpp"
#include "DMBridge.hpp"
#include "DMWebApiDefs.hpp"
#include "DMPower.hpp"
#include "DMFrontendEngines.hpp"
#include "DMOnline.hpp"
#include "DMRuntimeStore.hpp"

#define LOG_LEVEL LogLevel::INFO
#include "DMLogger.hpp"

// ------------------------------------------------------------
// CONFIGURAZIONE DOMOMANAGER
// ------------------------------------------------------------

// ************ IO AREA IDs*******************************
// 0..9 RESERVED
DEFINE_AREA(AREA_PMETER_VOLTAGE, 10)
DEFINE_AREA(AREA_PMETER_CURRENT, 11)
DEFINE_AREA(AREA_PMETER_POWER, 12)
DEFINE_AREA(AREA_PMETER_FREQUENCY, 14)


DEFINE_AREA(AREA_CAMERA_WIN1_ALM, 16) 
DEFINE_AREA(AREA_CAMERA_WIN2_ALM, 300) /////////// Deve essere variato
DEFINE_AREA(AREA_CAMERA_WIN3_ALM, 18) 
DEFINE_AREA(AREA_CUCINA_SMOKE_ALM, 19) /////////// Deve essere variato



DEFINE_AREA(AREA_CAMERA_PIR_ALM, 23)
DEFINE_AREA(AREA_CAMERA_PIR_TAMPER, 24)
DEFINE_AREA(AREA_CAMERA_SMOKE_ALM, 29)

DEFINE_AREA(AREA_INGRESSO_DOOR_ALM, 53)
DEFINE_AREA(AREA_INGRESSO_SW3, 54)
DEFINE_AREA(AREA_INGRESSO_SW1, 55)
DEFINE_AREA(AREA_INGRESSO_SW2, 56)
DEFINE_AREA(AREA_INGRESSO_LIGHT_SCALE, 57)
DEFINE_AREA(AREA_INGRESSO_LIGHT_INGRESSO, 58)
DEFINE_AREA(AREA_PLAFONIERA_EXT, 59)
DEFINE_AREA(BOARD_2_IN,         60)
DEFINE_AREA(BOARD_2_OUT,        61)

DEFINE_AREA(AREA_CUCINA_PIR_ALM, 98)
DEFINE_AREA(AREA_CUCINA_PIR_TAMPER, 99)
DEFINE_AREA(AREA_CUCINA_DOOR_ALM, 100)

DEFINE_AREA(SENSORE_CAMERA_HUM, 118)
DEFINE_AREA(SENSORE_CAMERA_TEMP, 119)
DEFINE_AREA(SENSORE_CAMERA_CO, 120)

DEFINE_AREA(SENSORE_CUCINA_INDUZIONE, 122)
DEFINE_AREA(AREA_CUCINA_FLOOD_ALM, 125)
DEFINE_AREA(AREA_CUCINA_LUCE_1, 127)
DEFINE_AREA(AREA_CUCINA_BLUETOOTH, 128)
DEFINE_AREA(AREA_CUCINA_LUCE_2, 129)

DEFINE_AREA(AREA_ESTRATTORE_CUCINA, 135)
DEFINE_AREA(AREA_CUCINA_LED_FONDO, 138)

DEFINE_AREA(AREA_INGRESSO_EV_OPEN_DI, 147)

DEFINE_AREA(RELAY_LED_BAGNO, 151)
DEFINE_AREA(AREA_INGRESSO_EV_CLOSE, 152)
DEFINE_AREA(AREA_INGRESSO_EV_OPEN, 153)
DEFINE_AREA(AREA_ESTRATTORE_BAGNO, 154)
DEFINE_AREA(AREA_BAGNO_PIR_ALM, 155)
DEFINE_AREA(AREA_BAGNO_PIR_TAMPER, 156)
DEFINE_AREA(AREA_INGRESSO_PIR_ALM, 157)
DEFINE_AREA(AREA_INGRESSO_PIR_TAMPER, 158)

DEFINE_AREA(AREA_BAGNO_FLOOD_ALM, 167)
DEFINE_AREA(BAGNO_IN_P1, 168)
DEFINE_AREA(BAGNO_IN_P2, 169)
DEFINE_AREA(BAGNO_IN_P3, 170)

DEFINE_AREA(SENSORE_CUCINA_HUM, 188)
DEFINE_AREA(SENSORE_CUCINA_TEMP, 189)
DEFINE_AREA(SENSORE_CUCINA_LUX, 190)

DEFINE_AREA(BAGNO_OUT_LED01B, 191)
DEFINE_AREA(BAGNO_OUT_LED01W, 192)
DEFINE_AREA(BAGNO_OUT_LED01G, 193)
DEFINE_AREA(BAGNO_OUT_LED01R, 194)

DEFINE_AREA(BAGNO_OUT_LED02, 197)

DEFINE_AREA(SENSORE_BAGNO_HUM, 215)
DEFINE_AREA(SENSORE_BAGNO_TEMP, 216)
DEFINE_AREA(SENSORE_BAGNO_LUX, 217)

// VIRTUAL, end physical IO
DEFINE_AREA(AREA_CUCINA_PIR_CMD, 222)
DEFINE_AREA(AREA_CUCINA_DOOR_CMD, 223)
DEFINE_AREA(AREA_CUCINA_SMOKE_CMD, 224)
DEFINE_AREA(AREA_CUCINA_FLOOD_CMD, 225)
DEFINE_AREA(AREA_INGRESSO_PIR_CMD, 226)
DEFINE_AREA(AREA_INGRESSO_DOOR_CMD, 227)
DEFINE_AREA(AREA_CAMERA_SMOKE_CMD, 228)
DEFINE_AREA(AREA_CAMERA_PIR_CMD, 229)
DEFINE_AREA(AREA_CAMERA_WIN1_CMD, 230)
DEFINE_AREA(AREA_CAMERA_WIN2_CMD, 231)
DEFINE_AREA(AREA_CAMERA_WIN3_CMD, 232)
DEFINE_AREA(AREA_BAGNO_FLOOD_CMD, 233)
DEFINE_AREA(AREA_BAGNO_PIR_CMD, 234)

DEFINE_AREA(AREA_CUCINA_PIR_STATUS, 235)
DEFINE_AREA(AREA_CUCINA_DOOR_STATUS, 236)
DEFINE_AREA(AREA_CUCINA_SMOKE_STATUS, 237)
DEFINE_AREA(AREA_CUCINA_FLOOD_STATUS, 238)
DEFINE_AREA(AREA_INGRESSO_PIR_STATUS, 239)
DEFINE_AREA(AREA_INGRESSO_DOOR_STATUS, 240)
DEFINE_AREA(AREA_CAMERA_SMOKE_STATUS, 241)
DEFINE_AREA(AREA_CAMERA_PIR_STATUS, 242)
DEFINE_AREA(AREA_CAMERA_WIN1_STATUS, 243)
DEFINE_AREA(AREA_CAMERA_WIN2_STATUS, 244)
DEFINE_AREA(AREA_CAMERA_WIN3_STATUS, 245)
DEFINE_AREA(AREA_BAGNO_FLOOD_STATUS, 246)
DEFINE_AREA(AREA_BAGNO_PIR_STATUS, 247)

DEFINE_AREA(AREA_CUCINA_SECURITY_STATUS, 248)
DEFINE_AREA(AREA_CAMERA_SECURITY_STATUS, 249)
DEFINE_AREA(AREA_BAGNO_SECURITY_STATUS, 250)
DEFINE_AREA(AREA_INGRESSO_SECURITY_STATUS, 251)

DEFINE_AREA(AREA_CUCINA_SECURITY_CMD, 252)
DEFINE_AREA(AREA_CAMERA_SECURITY_CMD, 253)
DEFINE_AREA(AREA_BAGNO_SECURITY_CMD, 254)
DEFINE_AREA(AREA_INGRESSO_SECURITY_CMD, 255)

DEFINE_AREA(AREA_SECURITY_STATUS, 256)
DEFINE_AREA(AREA_SECURITY_STATUS2, 257)
DEFINE_AREA(AREA_SECURITY_EVT_AREA, 258)
DEFINE_AREA(AREA_SECURITY_CMD_AREA, 259)
DEFINE_AREA(AREA_SECURITY_BIT_AREA, 260)

DEFINE_AREA(AREA_BAGNO_ESTRATTORE_BIT, 261)
DEFINE_AREA(AREA_CUCINA_ESTRATTORE_BIT, 262)
DEFINE_AREA(AREA_MEAN_TEMPS, 263)
DEFINE_AREA(AREA_MEAN_HUMS, 264)

DEFINE_AREA(AREA_MQTT_HANDCONTROL, 265)
DEFINE_AREA(AREA_MQTT_HANDCONTROL_STATUS, 266)
DEFINE_AREA(AREA_MQTT_HANDCONTROL_CMD, 267)

// 268 free

DEFINE_AREA(AREA_SETPOINT_TEMP_GIORNO, 269)
DEFINE_AREA(AREA_SETPOINT_TEMP_NOTTE, 270)
DEFINE_AREA(AREA_SETPOINT_TEMP_BAGNO, 271)

DEFINE_AREA(AREA_INVERTER_PV_VOLTAGE, 272)
DEFINE_AREA(AREA_INVERTER_PV_CURRENT, 273)
DEFINE_AREA(AREA_INVERTER_PV_POWER, 274)
DEFINE_AREA(AREA_INVERTER_BATTERY_VOLTAGE, 275)
DEFINE_AREA(AREA_INVERTER_BATTERY_SOC, 276)
DEFINE_AREA(AREA_INVERTER_TEMP, 277)
DEFINE_AREA(AREA_INVERTER_STATUS, 278)
DEFINE_AREA(AREA_INVERTER_FRONTEND_STATUS, 279)

DEFINE_AREA(AREA_POWER_LOAD_SHED_STATUS, 280)   //Bit controllo carichi
DEFINE_AREA(AREA_REOLINK_INGRESSO_ALARM, 281)   //Bit allarmi telecamera Reolink 


// ************ PHISICAL DEVICES *******************************
IPAddress WaveShareP1_Addr=IPAddress(192, 168, 12, 203);
IPAddress WaveSharePT_Addr=IPAddress(192, 168, 12, 204);
IPAddress WaveShareCantina_Addr=IPAddress(192, 168, 12, 206);

// ============================================================================
// DEVICES CONFIGURATION
//
// Costruisce la configurazione durante setup(), evitando la costruzione
// globale anticipata dei vector e degli Arduino String.
// ============================================================================
static void ConfigureDevices(DomoManagerConfig& cfg)
{
    cfg.devices.list = {
        // --- P1 ---
        { "Lettore consumi", WaveShareP1_Addr, 1, "LE_01MQ",
          { 10, 11, 12, 13, 14 }, 3, Low,
          "Camera da letto", "Quadro P1" },

        { "Scheda 4DI+2DO", WaveShareP1_Addr, 8, "MA01_AXCX4020",
          { 15, AREA_CAMERA_WIN1_ALM, 17, AREA_CAMERA_WIN2_ALM, 19, 20 },
          3, High, "Camera da letto", "Fondo P1" },

        { "Scheda 32DI", WaveShareP1_Addr, 4, "N4DIH32",
          { 21, 22, AREA_CAMERA_PIR_ALM, AREA_CAMERA_PIR_TAMPER,
            25, 26, 27, 28, AREA_CAMERA_SMOKE_ALM, 30, 31, 32,
            33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44,
            45, 46, 47, 48, 49, 50, 51, 52 },
          3, High, "Camera da letto", "Parete P1" },

        /*
        { "Scheda 4DI+4DO", WaveShareP1_Addr, 2, "MA01_XACX0440",
          { AREA_INGRESSO_DOOR_ALM, AREA_INGRESSO_SW3,
            AREA_INGRESSO_SW1, AREA_INGRESSO_SW2,
            AREA_INGRESSO_LIGHT_SCALE, AREA_INGRESSO_LIGHT_INGRESSO,
            AREA_PLAFONIERA_EXT, 60 },
          3, High, "Ingresso", "Scala" },
        */

        { "Scheda 4DI+4DO", WaveShareP1_Addr, 2, "DOMO_4DI4DO01",
          { BOARD_2_IN, BOARD_2_OUT },
          3, High, "Ingresso", "Scala" },

        /*
        { "Scheda 4DI+4DO - Quadro P1", WaveShareP1_Addr, 3, "MA01_XACX0440",
          { 62, 63, 64, 65, 66, 67, 68, 69 },
          3, High },
        */

        { "Scheda 4DI+4DO", WaveShareP1_Addr, 5, "MA01_XACX0440",
          { 70, 71, 72, 73, 74, 75, 76, 77 },
          3, Medium, "Camera da letto", "Parete P1" },

        { "Scheda 32DI", WaveShareP1_Addr, 6, "N4DIH32",
          { 78, 79, 80, 81, 82, 83, 84, 85,
            86, 87, 88, 89, 90, 91, 92, 93,
            94, 95, 96, 97, AREA_CUCINA_PIR_ALM,
            AREA_CUCINA_PIR_TAMPER, AREA_CUCINA_DOOR_ALM,
            101, 102, 103, 104, 105, 106, 107, 108, 109 },
          3, High, "Camera da letto", "Fondo P1" },

        { "Scheda 8DO", WaveShareP1_Addr, 7, "MA01_AXCX0080",
          { 110, 111, 112, 113, 114, 115, 116, 117 },
          3, Low, "Camera da letto", "Fondo P1" },

        { "Sensore CO/Temp/Hum", WaveShareP1_Addr, 10, "CWT_THCO_2K",
          { SENSORE_CAMERA_HUM, SENSORE_CAMERA_TEMP, SENSORE_CAMERA_CO },
          3, Low, "Camera da letto", "P1" },

        // --- PT ---
        { "Sensore Corrente", WaveSharePT_Addr, 1, "CTR4A01",
          { SENSORE_CUCINA_INDUZIONE },
          3, Low, "Cucina", "Quadro cucina PT" },

        { "Scheda 4DI+4DO", WaveSharePT_Addr, 3, "MA01_XACX0440",
          { 123, 124, AREA_CUCINA_FLOOD_ALM, 126,
            AREA_CUCINA_LUCE_1, AREA_CUCINA_BLUETOOTH,
            AREA_CUCINA_LUCE_2, 130 },
          3, High, "Cucina", "Quadro cucina PT" },

        { "Scheda 4DI+4DO", WaveSharePT_Addr, 4, "MA01_XACX0440",
          { 131, 132, 133, 134, AREA_ESTRATTORE_CUCINA,
            136, 137, AREA_CUCINA_LED_FONDO },
          3, Low, "Cucina", "Parete cucina PT" },

        { "Scheda 4DI+4DO", WaveSharePT_Addr, 5, "MA01_XACX0440",
          { 139, 140, 141, 142, 143, 144, 145, 146 },
          3, Low, "Ingresso", "Corridoio PT" },

        { "Scheda 4AI+4DO", WaveSharePT_Addr, 6, "MA01_XACX0440",
          { AREA_INGRESSO_EV_OPEN_DI, 148, 149, 150,
            RELAY_LED_BAGNO, AREA_INGRESSO_EV_CLOSE,
            AREA_INGRESSO_EV_OPEN, AREA_ESTRATTORE_BAGNO },
          3, Low, "Ingresso", "Corridoio PT" },

        { "Scheda 32DI", WaveSharePT_Addr, 7, "N4DIH32",
          { AREA_BAGNO_PIR_ALM, AREA_BAGNO_PIR_TAMPER,
            AREA_INGRESSO_PIR_ALM, AREA_INGRESSO_PIR_TAMPER,
            159, 160, 161, 162, 163, 164, 165, 166,
            AREA_BAGNO_FLOOD_ALM, BAGNO_IN_P1, BAGNO_IN_P2,
            BAGNO_IN_P3, 171, 172, 173, 174, 175, 176, 177,
            178, 179, 180, 181, 182, 183, 184, 185, 186 },
          3, High, "Ingresso", "Corridoio PT" },

        { "Sensore Light/Temp/Hum", WaveSharePT_Addr, 10, "CWT_THCO_2K",
          { SENSORE_CUCINA_HUM, SENSORE_CUCINA_TEMP, SENSORE_CUCINA_LUX },
          3, Low, "Cucina", "" },

        { "Gestore LED", WaveSharePT_Addr, 8, "RESI_LED",
          { 191, 192, 193, 194, 195, 196,
            197, 198, 199, 200, 201, 202 },
          3, Low, "Bagno", "" },

        { "Sensore Light/Temp/Hum", WaveSharePT_Addr, 11, "CWT_SLTH_6W_S_C",
          { SENSORE_BAGNO_HUM, SENSORE_BAGNO_TEMP, SENSORE_BAGNO_LUX },
          3, Low, "Bagno", "" }
    };
}


static const DomoManagerConfig::LocalIO mainLocalIOConfig = {
    40, // pollingMs

    {
        // Ingressi: pin, area, invert, debounceMs
        { DMPlatform::I1, 62, 10 },
        { DMPlatform::I2, 63, 10 },
        { DMPlatform::I3, 64, 10 },
        { DMPlatform::I4, 65, 10 }
    },
    {
        // Uscite: pin, area
        { DMPlatform::DO4, 66 },
        { DMPlatform::DO5, 67 },
        { DMPlatform::DO6, 68 },
        { DMPlatform::DO7, 69 }
        
    }
};

// ************ MODBUS RTU IO AREAS *******************************
static const DomoManagerBufferEngine::AreasConfig mainAreasConfig = {
{
    // --- PARTE 1 ---
    // Lettura consumi ID=1
    { AREA_PMETER_VOLTAGE, 0, "Lettura tensione", {false}, {50,200} },
    { AREA_PMETER_CURRENT, 0, "Lettura corrente", {false}, {50,100} },
    { AREA_PMETER_POWER,   0, "Lettura consumo W.", {false}, {600,800} },

    { 13, 0, "Lettura consumo 4", {false}, {-1,-1} },
    { AREA_PMETER_FREQUENCY, 0, "Lettura frequenza Hz.", {false}, {10,20} },

    // **** 4 DI EbYTE ID=8 
    { 15, 0, "", {false}, {-1,-1} },
    { AREA_CAMERA_WIN1_ALM, 0, "Vasistas dx. chiuso", {true}, {-1,-1} },
    { 17, 0, "", {false}, {-1,-1} },
    { AREA_CAMERA_WIN2_ALM, 0, "Vasistas sx. chiuso", {true}, {-1,-1} },

    // 2 DO EbYTE ID=8
    { 19, 0, "Luce letto 1", {false}, {-1,-1} },
    { 20, 0, "Luce letto 2", {false}, {-1,-1} },

    // **** 32 DI EbYTE ID=4 (da 21 a 52)
    { AREA_CAMERA_PIR_ALM,    0, "PIR Camera Allarme, NEGATO", {true}, {-1,-1} },
    { AREA_CAMERA_PIR_TAMPER, 0, "Tamper PIR Camera, NEGATO",  {true}, {-1,-1} },
    { AREA_CAMERA_SMOKE_ALM,  0, "Sensore fumo Camera, NEGATO",{true}, {-1,-1} },

    { 30, 0, "", {false}, {-1,-1} },
    // ============================================================
    // ========================   SCALE   ==========================
    // ============================================================

    // **** 4 DI EbYTE ID=2
    { AREA_INGRESSO_DOOR_ALM, 0, "Sensore porta ingresso, NEGATO", {true}, {-1,-1} },
    { AREA_INGRESSO_SW3, AREA_INGRESSO_LIGHT_SCALE, "Pulsante scala 3", {false}, {-1,-1} },   // forwardArea = 57
    { AREA_INGRESSO_SW1, 0,  "Pulsante scala 1", {false}, {-1,-1} },   // -------A
    { AREA_INGRESSO_SW2, 0, "Pulsante scala 2 (Luce PT)", {false}, {-1,-1} }, // forwardArea = 59

    // 4 DO EbYTE
    { AREA_INGRESSO_LIGHT_SCALE, 0, "Luce scale", {false}, {-1,-1} },
    { AREA_INGRESSO_LIGHT_INGRESSO, 0, "Luce ingresso", {false}, {-1,-1} },
    { AREA_PLAFONIERA_EXT, 0, "Luce Ext.", {false}, {-1,-1} },
    { BOARD_2_IN,  0, "4DI input word",  {false}, {-1,-1} },
    { BOARD_2_OUT, 0, "4DO output word", {false}, {-1,-1} },

    // ============================================================
    // =======================   QUADRO P1   =======================
    // ============================================================

    // **** 4 DI EbYTE ID=3
    { 62, 0,  "Pulsante chiusura scuri", {false}, {-1,-1} },
    { 63, 75, "Pulsante trave 2",        {false}, {-1,-1} },  // forwardArea = 75
    { 64, 76, "Pulsante trave 1",        {false}, {-1,-1} },  // forwardArea = 76
    { 65, 0,  "Pulsante apertura scuri", {false}, {-1,-1} },

    // 4 DO EbYTE
    { 66, 0, "Buzzer",          {false}, {-1,-1} },
    { 67, 0, "Open/close scuro",{false}, {-1,-1} },
    { 68, 0, "On/off scuro",    {false}, {-1,-1} },
    { 69, 0, "",                {false}, {-1,-1} },
    // ============================================================
    // =======================   PARETE P1   =======================
    // ============================================================

    // **** 4 DI EbYTE ID=5
    { 70, 0, "", {false}, {-1,-1} },
    { 71, 0, "", {false}, {-1,-1} },
    { 72, 0, "", {false}, {-1,-1} },
    { 73, 0, "", {false}, {-1,-1} },

    // 4 DO EbYTE ID=5
    { 74, 0, "Led binario", {false}, {-1,-1} },
    { 75, 0, "Led trave 2", {false}, {-1,-1} },
    { 76, 0, "Led trave 1", {false}, {-1,-1} },
    { 77, 0, "", {false}, {-1,-1} },
    // ============================================================
    // ===================   PULSANTI LETTO / VASISTAS   ==========
    // ============================================================

    // **** 32 DI EbYTE ID=6 - Pulsanti Letto e sensori
    { 78, 0, "Pulsante Apertura serranda vasistas sx.", {false}, {-1,-1} },
    { 79, 0, "Pulsante Chiusura serranda vasistas sx.", {false}, {-1,-1} },
    { 80, 0, "Pulsante Apertura vasistas sx.", {false}, {-1,-1} },
    { 81, 0, "Pulsante Chiusura vasistas sx.", {false}, {-1,-1} },

    { 82, 0,  "Pulsante Letto sx. 1", {false}, {-1,-1} },   // -------A
    { 83, 19, "Pulsante Letto sx. 2", {false}, {-1,-1} },     // forwardArea = 19

    { 86, 0, "Pulsante Apertura serranda vasistas dx.", {false}, {-1,-1} },
    { 87, 0, "Pulsante Chiusura serranda vasistas dx.", {false}, {-1,-1} },
    { 88, 0, "Pulsante Apertura vasistas dx.", {false}, {-1,-1} },
    { 89, 0, "Pulsante Chiusura vasistas dx.", {false}, {-1,-1} },

    { 90, 74, "Pulsante Letto dx. 1", {false}, {-1,-1} },     // forwardArea = 74
    { 91, 20, "Pulsante Letto dx. 2", {false}, {-1,-1} },     // forwardArea = 20

    { 96, 0, "", {false}, {-1,-1} },
    { 97, 0, "", {false}, {-1,-1} },
    // ============================================================
    // ==========================   CUCINA   =======================
    // ============================================================

    { AREA_CUCINA_PIR_ALM,    0, "PIR Cucina Allarme, NEGATO", {true}, {-1,-1} },
    { AREA_CUCINA_PIR_TAMPER, 0, "Tamper PIR Cucina, NEGATO",  {true}, {-1,-1} },
    { AREA_CUCINA_DOOR_ALM,   0, "Sensore porta ingresso Cucina, NEGATO", {true}, {-1,-1} },
    { 106, 0, "Pulsante cucina fondo 1", {false}, {-1,-1} },
    { 107, 0, "Pulsante cucina fondo 2", {false}, {-1,-1} },
    { 109, 0, "Pulsante cucina fondo 3", {false}, {-1,-1} },

    // **** 8 DO EbYTE ID=7 - Vasistas e scuri
    { 110, 0, "Inv. vasistas sx.", {false}, {-1,-1} },
    { 111, 0, "Ali. vasistas sx.", {false}, {-1,-1} },
    { 112, 0, "Inv. vasistas dx.", {false}, {-1,-1} },
    { 113, 0, "Ali. vasistas dx.", {false}, {-1,-1} },
    { 114, 0, "", {false}, {-1,-1} },
    { 115, 0, "", {false}, {-1,-1} },
    { 116, 0, "", {false}, {-1,-1} },
    { 117, 0, "X", {false}, {-1,-1} },
    // ============================================================
    // =====================   SENSORI CAMERA   ====================
    // ============================================================

    { SENSORE_CAMERA_CO,   0, "Co",          {false}, {-1,-1} },
    { SENSORE_CAMERA_TEMP, 0, "Temperatura", {false}, {-1,-1} },
    { SENSORE_CAMERA_HUM,  0, "Umidita",     {false}, {-1,-1} },
    // ============================================================
    // =======================   CUCINA PT   =======================
    // ============================================================

    { SENSORE_CUCINA_INDUZIONE, 0, "Sensore corrente Induzione", {false}, {-1,-1} },

    // **** 4 DI EbYTE
    { 123, AREA_CUCINA_LUCE_1, "Pulsante Cucina 1", {false}, {-1,-1} },   // forwardArea = 127
    { 124, AREA_CUCINA_LUCE_2, "Pulsante Cucina 2", {false}, {-1,-1} },   // forwardArea = 129

    { AREA_CUCINA_FLOOD_ALM, 0, "Allagamento Cucina", {false}, {-1,-1} },
    { 126, 0, "", {false}, {-1,-1} },

    // **** 4 DO EbYTE
    { AREA_CUCINA_LUCE_1, 0, "Luce cucina 1", {false}, {-1,-1} },
    { AREA_CUCINA_BLUETOOTH, 0, "On/off Bluetooth cucina",     {false}, {-1,-1} },
    { 129, 0, "Luce cucina 2", {false}, {-1,-1} },
    { 130, 0, "", {false}, {-1,-1} },

    // **** 4 DI EbYTE ID=4 Parete Cucina
    { 131, 0, "Valvola calorifero bagno NC", {false}, {-1,-1} },
    { 132, 0, "Valvola calorifero bagno NO", {false}, {-1,-1} },
    { 133, 0, "", {false}, {-1,-1} },
    { 134, 0, "", {false}, {-1,-1} },

    // **** 4 DO EbYTE ID=4
    { AREA_ESTRATTORE_CUCINA, 0, "Estrattore", {false}, {-1,-1} },
    { 136, 0, "Valvola calorifero bagno ON",  {false}, {-1,-1} },
    { 137, 0, "Valvola calorifero bagno OFF", {false}, {-1,-1} },
    { AREA_CUCINA_LED_FONDO, 0, "Led Fondo", {false}, {-1,-1} },

    // **** 4 AI EbYTE ID=5 Corridoio PT
    { 139, 0, "Pressione rete H2O", {false}, {-1,-1} },
    { 140, 0, "", {false}, {-1,-1} },
    { 141, 0, "", {false}, {-1,-1} },
    { 142, 0, "", {false}, {-1,-1} },

    // **** 4 DO
    { 143, 0, "Luci parete scale cantina", {false}, {-1,-1} },
    { 144, 0, "", {false}, {-1,-1} },
    { 145, 0, "", {false}, {-1,-1} },
    { 146, 0, "", {false}, {-1,-1} },

    // **** 4 DI EbYTE ID=6
    { AREA_INGRESSO_EV_OPEN_DI, 0, "Valvola acqua casa APERTA", {false}, {-1,-1} },
    { 148, 0, "", {false}, {-1,-1} },
    { 149, 0, "", {false}, {-1,-1} },
    { 150, 0, "", {false}, {-1,-1} },

    // **** 4 DO
    { RELAY_LED_BAGNO,      0, "Alimentatore LED bagno", {false}, {-1,-1} },
    { AREA_INGRESSO_EV_CLOSE, 0, "Valvola acqua casa Alim (ON-Chiusa)", {false}, {-1,-1} },
    { AREA_INGRESSO_EV_OPEN,  0, "Valvola acqua casa Aperta",          {false}, {-1,-1} },
    { AREA_ESTRATTORE_BAGNO,  0, "Estrattore bagno",                   {false}, {-1,-1} },
    // ============================================================
    // ==========================   BAGNO   ========================
    // ============================================================

    // **** 32 DI EbYTE ID=7
    { AREA_BAGNO_PIR_ALM,    0, "PIR Bagno Allarme, NEGATO", {true}, {-1,-1} },
    { AREA_BAGNO_PIR_TAMPER, 0, "Tamper PIR Bagno, NEGATO",  {true}, {-1,-1} },
    { AREA_INGRESSO_PIR_ALM, 0, "PIR Ingresso Allarme, NEGATO", {true}, {-1,-1} },
    { AREA_INGRESSO_PIR_TAMPER, 0, "Tamper PIR Ingresso, NEGATO", {true}, {-1,-1} },

    { 166, 0, "Pulsante bagno", {false}, {-1,-1} },

    { AREA_BAGNO_FLOOD_ALM, 0, "Sensore allagamento bagno", {false}, {-1,-1} },

    { BAGNO_IN_P1, 0, "Int. Luce bagno",     {false}, {-1,-1} },
    { BAGNO_IN_P2, 0, "Int. Luce scale", {false}, {-1,-1} },
    { BAGNO_IN_P3, AREA_INGRESSO_LIGHT_INGRESSO, "Int. Luce ingresso",      {false}, {-1,-1} },

    // Sensori Cucina
    { SENSORE_CUCINA_HUM,  0, "Umidita",     {false}, {-1,-1} },
    { SENSORE_CUCINA_TEMP, 0, "Temperatura", {false}, {-1,-1} },
    { SENSORE_CUCINA_LUX,  0, "Luminosita",  {false}, {-1,-1} },

    // RESI LED ID=8
    { BAGNO_OUT_LED01B, 0, "Bagno LED B",    {false}, {-1,-1} },
    { BAGNO_OUT_LED01W, 0, "Bagno LED W",    {false}, {-1,-1} },
    { BAGNO_OUT_LED01G, 0, "Bagno LED G",    {false}, {-1,-1} },
    { BAGNO_OUT_LED01R, 0, "Bagno LED R",    {false}, {-1,-1} },
    { BAGNO_OUT_LED02,  0, "Bagno LED Specchio", {false}, {-1,-1} },

    // Sensori bagno ID=11
    { SENSORE_BAGNO_LUX, 0, "Lux",         {false}, {-1,-1} },
    { SENSORE_BAGNO_TEMP,0, "Temperatura", {false}, {-1,-1} },
    { SENSORE_BAGNO_HUM, 0, "Umidita",     {false}, {-1,-1} },

    // ============================================================
    // ======================   AREE VIRTUALI   ====================
    // ============================================================

    { AREA_MEAN_TEMPS, 0, "Media Temperature", {false}, {-1,-1} },
    { AREA_MEAN_HUMS, 0, "Media Umidita", {false}, {-1,-1} },

    { AREA_CUCINA_ESTRATTORE_BIT, 0, "Estrattore Cucina Stato", {false}, {-1,-1} },
    { AREA_BAGNO_ESTRATTORE_BIT,  0, "Estrattore Bagno Stato", {false}, {-1,-1} },
    
    { AREA_SETPOINT_TEMP_GIORNO,       0, "Setpoint temperatura zona Giorno", {false}, {-1,-1} },
    { AREA_SETPOINT_TEMP_NOTTE,       0, "Setpoint temperatura zona Notte", {false}, {-1,-1} },
    { AREA_SETPOINT_TEMP_BAGNO,       0, "Setpoint temperatura Bagno", {false}, {-1,-1} },

    // ============================================================
    // SECURITY SENSOR STATUS
    // ============================================================

    { AREA_CUCINA_PIR_STATUS,     0, "Security PIR Cucina",        {false}, {-1, -1} },
    { AREA_CUCINA_DOOR_STATUS,    0, "Security Porta Cucina",      {false}, {-1, -1} },
    { AREA_CUCINA_SMOKE_STATUS,   0, "Security Fumo Cucina",       {false}, {-1, -1} },
    { AREA_CUCINA_FLOOD_STATUS,   0, "Security Allagamento Cucina",{false}, {-1, -1} },

    { AREA_INGRESSO_PIR_STATUS,   0, "Security PIR Ingresso",      {false}, {-1, -1} },
    { AREA_INGRESSO_DOOR_STATUS,  0, "Security Porta Ingresso",    {false}, {-1, -1} },

    { AREA_CAMERA_SMOKE_STATUS,   0, "Security Fumo Camera",       {false}, {-1, -1} },
    { AREA_CAMERA_PIR_STATUS,     0, "Security PIR Camera",        {false}, {-1, -1} },
    { AREA_CAMERA_WIN1_STATUS,    0, "Security Finestra Camera",   {false}, {-1, -1} },
    { AREA_CAMERA_WIN2_STATUS,    0, "Security Vasistas Dx Camera",{false}, {-1, -1} },
    { AREA_CAMERA_WIN3_STATUS,    0, "Security Vasistas Sx Camera",{false}, {-1, -1} },

    { AREA_BAGNO_FLOOD_STATUS,    0, "Security Allagamento Bagno", {false}, {-1, -1} },
    { AREA_BAGNO_PIR_STATUS,      0, "Security PIR Bagno",         {false}, {-1, -1} },

    // ============================================================
    // SECURITY ZONE STATUS
    // ============================================================

    { AREA_CUCINA_SECURITY_STATUS,  0, "Security zona Cucina",  {false}, {-1, -1} },
    { AREA_CAMERA_SECURITY_STATUS,  0, "Security zona Camera",  {false}, {-1, -1} },
    { AREA_BAGNO_SECURITY_STATUS,   0, "Security zona Bagno",   {false}, {-1, -1} },
    { AREA_INGRESSO_SECURITY_STATUS,0, "Security zona Ingresso",{false}, {-1, -1} },

    // ============================================================
    // SECURITY SENSOR COMMANDS
    // ============================================================

    { AREA_CUCINA_PIR_CMD,       0, "Comando PIR Cucina",         {false}, {-1, -1} },
    { AREA_CUCINA_DOOR_CMD,      0, "Comando Porta Cucina",       {false}, {-1, -1} },
    { AREA_CUCINA_SMOKE_CMD,     0, "Comando Fumo Cucina",        {false}, {-1, -1} },
    { AREA_CUCINA_FLOOD_CMD,     0, "Comando Allagamento Cucina", {false}, {-1, -1} },

    { AREA_INGRESSO_PIR_CMD,     0, "Comando PIR Ingresso",       {false}, {-1, -1} },
    { AREA_INGRESSO_DOOR_CMD,    0, "Comando Porta Ingresso",     {false}, {-1, -1} },

    { AREA_CAMERA_SMOKE_CMD,     0, "Comando Fumo Camera",        {false}, {-1, -1} },
    { AREA_CAMERA_PIR_CMD,       0, "Comando PIR Camera",         {false}, {-1, -1} },
    { AREA_CAMERA_WIN1_CMD,      0, "Comando Finestra Camera",    {false}, {-1, -1} },
    { AREA_CAMERA_WIN2_CMD,      0, "Comando Vasistas Dx Camera", {false}, {-1, -1} },
    { AREA_CAMERA_WIN3_CMD,      0, "Comando Vasistas Sx Camera", {false}, {-1, -1} },

    { AREA_BAGNO_FLOOD_CMD,      0, "Comando Allagamento Bagno",  {false}, {-1, -1} },
    { AREA_BAGNO_PIR_CMD,        0, "Comando PIR Bagno",          {false}, {-1, -1} },

    // ============================================================
    // SECURITY ZONE COMMANDS
    // ============================================================

    { AREA_CUCINA_SECURITY_CMD,  0, "Comando zona Cucina",  {false}, {-1, -1} },
    { AREA_CAMERA_SECURITY_CMD,  0, "Comando zona Camera",  {false}, {-1, -1} },
    { AREA_BAGNO_SECURITY_CMD,   0, "Comando zona Bagno",   {false}, {-1, -1} },
    { AREA_INGRESSO_SECURITY_CMD,0, "Comando zona Ingresso",{false}, {-1, -1} },

    // ============================================================
    // SECURITY PANEL
    // ============================================================

    { AREA_SECURITY_STATUS,      0, "Stato antifurto",         {false}, {-1, -1} },
    { AREA_SECURITY_STATUS2,     0, "Stato antifurto 2",       {false}, {-1, -1} },
    { AREA_SECURITY_EVT_AREA,    0, "Evento antifurto",        {false}, {-1, -1} },
    { AREA_SECURITY_CMD_AREA,    0, "Comando pannello antifurto",{false}, {-1, -1} },
    { AREA_SECURITY_BIT_AREA,    0, "Comando bit antifurto",   {false}, {-1, -1} },

    // ============================================================
    // SECURITY MQTT REMOTE
    // ============================================================
    /*
    { AREA_MQTT_HANDCONTROL,        0, "Telecomando antifurto",        {false}, {-1, -1} }, 
    { AREA_MQTT_HANDCONTROL_STATUS, 0, "Stato telecomando antifurto",  {false}, {-1, -1} },
    { AREA_MQTT_HANDCONTROL_CMD,    0, "Comando telecomando antifurto",{false}, {-1, -1} },*/

    // ============================================================
    // INVERTER SOLARE
    // ============================================================

    { AREA_INVERTER_PV_VOLTAGE,       0, "Tensione fotovoltaico",          {false}, {-1, -1} },
    { AREA_INVERTER_PV_CURRENT,       0, "Corrente fotovoltaico",          {false}, {-1, -1} },
    { AREA_INVERTER_PV_POWER,         0, "Potenza fotovoltaico",           {false}, {-1, -1} },
    { AREA_INVERTER_BATTERY_VOLTAGE,  0, "Tensione batteria inverter",     {false}, {-1, -1} },
    { AREA_INVERTER_BATTERY_SOC,      0, "Percentuale batteria inverter",  {false}, {-1, -1} },
    { AREA_INVERTER_TEMP,             0, "Temperatura inverter",           {false}, {-1, -1} },
    { AREA_INVERTER_STATUS,           0, "Stato inverter",                 {false}, {-1, -1} },
    { AREA_INVERTER_FRONTEND_STATUS,  0, "Stato comunicazione inverter",   {false}, {-1, -1} },
    
    { AREA_POWER_LOAD_SHED_STATUS,     0, "Stato distacco carichi",         {false}, {-1, -1} },
    { AREA_REOLINK_INGRESSO_ALARM,     0, "Allarme telecamera ingresso",    {false}, {-1, -1} }
}};

// ************ ROUTES, SPLITS and TOGGLES *******************************
static const DomoManagerRouteEngine::RoutesConfig mainRoutesConfig = {
    {
        {
            "Bagno - Interruttore luce",
            BAGNO_IN_P1,
            {
                // Caso: value == 1
                {
                    1,
                    {
                        { RELAY_LED_BAGNO, 1 },
                        { BAGNO_OUT_LED01R, 0 },
                        { BAGNO_OUT_LED01G, 0 },
                        { BAGNO_OUT_LED01B, 0 },
                        { BAGNO_OUT_LED01W, 4095 },
                        { BAGNO_OUT_LED02, 4095 }
                    }
                },

                // Caso: value == 0
                {
                    0,
                    {
                        { RELAY_LED_BAGNO, 0 },
                        { BAGNO_OUT_LED01R, 0 },
                        { BAGNO_OUT_LED01G, 0 },
                        { BAGNO_OUT_LED01B, 0 },
                        { BAGNO_OUT_LED01W, 0 },
                        { BAGNO_OUT_LED02, 0 }
                    }
                }
            }
        }
    }
};

// Fronte 1 -> 0 dell'input: azzera tutti gli output associati.
static const FallingEdgeResetEngine::ResetConfig mainFallingEdgeResetConfig = {
    { GenericSensor::Config::Type::BUFFER, AREA_CUCINA_LUCE_1, 1.0f },
    {
        { { GenericSensor::Config::Type::BUFFER, AREA_CUCINA_LED_FONDO, 1.0f } }
    }
};
static const FallingEdgeResetEngine::ResetConfig mainFallingEdgeResetConfig2 = {
    { GenericSensor::Config::Type::BUFFER, AREA_CUCINA_LUCE_2, 1.0f },
    {
        { { GenericSensor::Config::Type::BUFFER, AREA_CUCINA_LED_FONDO, 1.0f } }
    }
};

static const DomoManagerBitSplitEngine::BitSplitConfig mainInputBitsplitConfig = {
    { GenericSensor::Config::Type::BUFFER, BOARD_2_IN, 1.0f },
    false, // WORD -> bit
    {
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_DOOR_ALM, 1.0f }, 0, false },
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_SW3,      1.0f }, 1, false },
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_SW1,      1.0f }, 2, false },
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_SW2,      1.0f }, 3, false }
    }
};

static const DomoManagerBitSplitEngine::BitSplitConfig mainOutputBitsplitConfig = {
    { GenericSensor::Config::Type::BUFFER, BOARD_2_OUT, 1.0f },
    true, // bit -> WORD
    {
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_LIGHT_SCALE,    1.0f }, 0, false },
        { { GenericSensor::Config::Type::BUFFER, AREA_INGRESSO_LIGHT_INGRESSO, 1.0f }, 1, false },
        { { GenericSensor::Config::Type::BUFFER, AREA_PLAFONIERA_EXT,           1.0f }, 2, false }
    }
};


static const DomoManagerSplitEngine::SplitsConfig mainSplitsConfig = {
    {
        { 78, {114,115}, 30000 },
        { 79, {114},     30000 },
        { 80, {113},     30000 },
        { 81, {113,112}, 30000 },

        { 86, {116,117}, 30000 },
        { 87, {116},     30000 },
        { 88, {111},     30000 },
        { 89, {110,111}, 30000 }
    }
};

static const DomoManagerToggleEngine::TogglesConfig mainTogglesConfig = {
    {
        { AREA_INGRESSO_SW3, { BAGNO_IN_P2 } },
        { 90, { 82, AREA_INGRESSO_SW1 } },

        { 63, {} },
        { 64, {} },
        { 91, {} },
        { AREA_INGRESSO_SW2, {} },
        { 123, {} },
        { 124, {} },

        { BAGNO_IN_P1, {} },
        { BAGNO_IN_P3, {} }
    }
};

// ************ WATCHDOG *******************************
static Watchdog::Params wdConfig = {
    .activity_block_ms = 4000,
    .activity_avg_ms   = 140,
    .max_spikes        = 8,
    .spikes_window_s   = 45,
    .rate_limit_min_interval = 50,
    .rate_limit_allowed_factor = 2,
    .update_slow_ms = 130,
    .update_avg_ms  = 90,
    .spikeThresholdFactor_fp = 8 * 256
};

// ************ AUTOMATIONS *******************************
static const char* AUTOMATION_JSON = R"json(
{
  "scenes": [
    {
      "name": "CappaOn",
      "actions": [
        { "area": "AREA_ESTRATTORE_CUCINA", "value": 1 }
      ]
    },
    {
      "name": "CappaOff",
      "actions": [
        { "area": "AREA_ESTRATTORE_CUCINA", "value": 0 }
      ]
    },
    {
      "name": "BagnoUmido",
      "actions": [
        { "area": "AREA_ESTRATTORE_BAGNO", "value": 1 }
      ]
    },
    {
      "name": "BagnoNormale",
      "actions": [
        { "area": "AREA_ESTRATTORE_BAGNO", "value": 0 }
      ]
    },
    {
        "name": "LightsOff",
        "actions": [
            { "area": "AREA_PLAFONIERA_EXT", "value": 0 },
            { "area": "RELAY_LED_BAGNO", "value": 0 }
        ]
    }

  ],

  "rules": [
    {
      "name": "RegolaBagnoUmido",
      "type": "trend",
      "intervalMs": 20000,
      "trend": {
        "area": "SENSORE_BAGNO_HUM",
        "scale": 10,
        "threshold": 65,
        "trend": "rising",
        "tofMinutes": 5
      },
      "sceneTrue": "BagnoUmido",
      "sceneFalse": "BagnoNormale"
    },

    {
        "name": "RegolaCappa",
        "type": "composite",
        "intervalMs": 20000,

        "composite": {
            "logic": "OR",

            "inputs": [
            {
                "type": "debounce",
                "name": "corrente",
                "area": "SENSORE_CUCINA_INDUZIONE",
                "threshold": 1,
                "debounceMs": 10000,
                "tofMinutes": 10
            },
            {
                "type": "trend",
                "name": "umidita",
                "area": "SENSORE_CUCINA_HUM",
                "scale": 10,
                "threshold": 65,
                "trend": "rising",
                "tofMinutes": 5
            },
            {
                "type": "bitmask",
                "name": "manuale",
                "area": "AREA_CUCINA_ESTRATTORE_BIT",
                "bitIndex": 2
            }
            ],

            "output": {
            "area": "AREA_CUCINA_ESTRATTORE_BIT",
            "bitIndex": 0
            }
    },

    "sceneTrue": "CappaOn",
    "sceneFalse": "CappaOff"
    },

    {
        "name": "AutoOff",
        "type": "composite",
        "intervalMs": 300000,

        "composite": {
            "logic": "AND",

            "inputs": [
            { "type": "simple", "area": "AREA_CUCINA_PIR_ALM" },
            { "type": "simple", "area": "AREA_CAMERA_PIR_ALM" },
            { "type": "simple", "area": "AREA_CAMERA_WIN1_ALM" },
            { "type": "simple", "area": "AREA_CAMERA_WIN2_ALM" },
            { "type": "simple", "area": "AREA_CAMERA_WIN3_ALM" },
            { "type": "simple", "area": "AREA_INGRESSO_DOOR_ALM" },
            { "type": "simple", "area": "AREA_CUCINA_DOOR_ALM" }
            ],

            "output": {
            "area": "AREA_PLAFONIERA_EXT",
            "bitIndex": 0
            }
        },

        "sceneTrue": "LightsOff",
        "sceneFalse": "NoAction"
    }

  ],

  "sequences": []
}
)json";

// ============================================================================
// DOMOMANAGER CONFIGURATION LOADER
//
// La configurazione non viene costruita come oggetto globale.
//
// DomoManagerConfig contiene std::vector e Arduino String. La costruzione e
// la copia durante do_global_ctors avvenivano prima dell'ingresso nel runtime
// Arduino e causavano, su ESP32-S3, corruzione dell'heap e stack smashing.
//
// Chiamare ConfigureDomoManager() esclusivamente da setup(), passando una
// configurazione costruita a runtime.
// ============================================================================
inline void ConfigureDomoManager(
    DomoManagerConfig& cfg)
{
    // --- HMI ---
    cfg.hmi.enabled = true;
    cfg.hmi.port = 502;
    cfg.hmi.pollingMs = 250;
    cfg.hmi.maxClients = 1;

    // --- Watchdog ---
    cfg.watchdog = wdConfig;

    // --- Devices ---
    ConfigureDevices(cfg);

    // --- Engines ---
    cfg.routes  = mainRoutesConfig;
    cfg.areas   = mainAreasConfig;
    cfg.toggles = mainTogglesConfig;
    cfg.splits  = mainSplitsConfig;
    cfg.bitSplits.list = {
        mainInputBitsplitConfig,
        mainOutputBitsplitConfig
    };
    cfg.fallingEdgeResets.list = {
        mainFallingEdgeResetConfig,
        mainFallingEdgeResetConfig2
    };


    // --- Automation JSON ---
    cfg.automation.json = AUTOMATION_JSON;

    // --- Local I/O ---
    cfg.localIO = mainLocalIOConfig;
}

// ------------------------------------------------------------
// CONFIGURAZIONE FRONTEND
// ------------------------------------------------------------
namespace RuntimeHandles
{
    inline DMRuntimeStore::Handle
        room1Card =
            DMRuntimeStore::INVALID_HANDLE;
}

static bool RegisterRuntimeTags(
    DomoManager& manager)
{
    auto& rs =
        manager.getRuntimeStore();

    DMRuntimeStore::Metadata m {};

    m.id         = "access.room01.card_code";
    m.name       = "Room 01 card code";
    m.access     = DMRuntimeStore::Access::READ_WRITE;
    m.persistent = true;
    m.publish    = true;
    m.sensitive  = false;

    RuntimeHandles::room1Card =
        rs.defineString32(
            m,
            "0085903398"
        );

    return
        RuntimeHandles::room1Card !=
        DMRuntimeStore::INVALID_HANDLE;
}



// ************ WIRED SENSORS DEFINITION *******************************
//
// The array below defines wired sensors used by the SecuritySensorEngine.
// Each entry contains:
//   - a location label (e.g., "Cucina", "Camera")
//   - a list of SensorChannel descriptors (timing/type)
//   - a list of reader lambdas that return boolean alarm/tamper states
//   - a SensorCategory (PIR, DOOR, FLOOD, SMOKE, WINDOW)
//
// Readers access the central Buffer via SecuritySensorEngine::getBuffer()

static WiredSensorsManager::WiredSensorConfig WIRED_SENSOR_CONFIG[] = {

    // CUCINA
    { "PIR Cucina", "Cucina",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT),
        SensorChannel(-1, INITIAL_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_CUCINA_PIR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }),
        WiredSensorsManager::MakeReader(AREA_CUCINA_PIR_TAMPER,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::PIR, AREA_CUCINA_PIR_CMD, AREA_CUCINA_PIR_STATUS },

    { "Porta Cucina", "Cucina",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT) },
      { WiredSensorsManager::MakeReader(AREA_CUCINA_DOOR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::DOOR, AREA_CUCINA_DOOR_CMD, AREA_CUCINA_DOOR_STATUS },

    { "Allagamento Cucina", "Cucina",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_CUCINA_FLOOD_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::FLOOD, AREA_CUCINA_FLOOD_CMD, AREA_CUCINA_FLOOD_STATUS },

    { "Fumo Cucina", "Cucina",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_CUCINA_SMOKE_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::SMOKE, AREA_CUCINA_SMOKE_CMD, AREA_CUCINA_SMOKE_STATUS },


    // CAMERA
    { "PIR Camera", "Camera",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT),
        SensorChannel(-1, INITIAL_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_CAMERA_PIR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }),
        WiredSensorsManager::MakeReader(AREA_CAMERA_PIR_TAMPER,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::PIR, AREA_CAMERA_PIR_CMD, AREA_CAMERA_PIR_STATUS },

    { "Finestra Camera", "Camera",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT) },
      { WiredSensorsManager::MakeReader(AREA_CAMERA_WIN1_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::WINDOW, AREA_CAMERA_WIN1_CMD, AREA_CAMERA_WIN1_STATUS },

    { "Vasistas Dx. Camera", "Camera",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT) },
      { WiredSensorsManager::MakeReader(AREA_CAMERA_WIN2_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::WINDOW, AREA_CAMERA_WIN2_CMD, AREA_CAMERA_WIN2_STATUS },

    { "Vasistas Sx. Camera", "Camera",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT) },
      { WiredSensorsManager::MakeReader(AREA_CAMERA_WIN3_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::WINDOW, AREA_CAMERA_WIN3_CMD, AREA_CAMERA_WIN3_STATUS },

    { "Fumo Camera", "Camera",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_CAMERA_SMOKE_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::SMOKE, AREA_CAMERA_SMOKE_CMD, AREA_CAMERA_SMOKE_STATUS },


    // BAGNO
    { "Allagamento Bagno", "Bagno",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_BAGNO_FLOOD_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::FLOOD, AREA_BAGNO_FLOOD_CMD, AREA_BAGNO_FLOOD_STATUS },

    { "PIR Bagno", "Bagno",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT),
        SensorChannel(-1, INITIAL_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_BAGNO_PIR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }),
        WiredSensorsManager::MakeReader(AREA_BAGNO_PIR_TAMPER,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::PIR, AREA_BAGNO_PIR_CMD, AREA_BAGNO_PIR_STATUS },


    // INGRESSO
    { "Porta Ingresso", "Ingresso",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT) },
      { WiredSensorsManager::MakeReader(AREA_INGRESSO_DOOR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::DOOR, AREA_INGRESSO_DOOR_CMD, AREA_INGRESSO_DOOR_STATUS },

    { "PIR Ingresso", "Ingresso",
      { SensorChannel(-1, RT_DELAY, SensorChannelType::RT),
        SensorChannel(-1, INITIAL_DELAY, SensorChannelType::H24) },
      { WiredSensorsManager::MakeReader(AREA_INGRESSO_PIR_ALM,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }),
        WiredSensorsManager::MakeReader(AREA_INGRESSO_PIR_TAMPER,
          [](int area){ return DomoManager::instance->getBuffer().getValueFast(area) != 0; }) },
      SensorCategory::PIR, AREA_INGRESSO_PIR_CMD, AREA_INGRESSO_PIR_STATUS },

    //Sensore virtuale, pulsante di SOS di un telecomando MQTT
    {
    "SOS_Remote",
    nullptr,                 // nessuna zona
    { SensorChannel( -1, RT_DELAY, SensorChannelType::H24) },
    { WiredSensorsManager::MakeReader(AREA_MQTT_HANDCONTROL,
            [](int area) { return DomoManager::instance->getBuffer().getValueFast(area) ==6; }) },
    SensorCategory::PANIC, AREA_MQTT_HANDCONTROL_CMD, AREA_MQTT_HANDCONTROL_STATUS }
};

static const FrontendConfig::SecurityZoneConfig SECURITY_ZONE_CONFIG[] =
{
    { "Cucina",   AREA_CUCINA_SECURITY_STATUS, AREA_CUCINA_SECURITY_CMD },
    { "Camera",   AREA_CAMERA_SECURITY_STATUS, AREA_CAMERA_SECURITY_CMD },
    { "Bagno",    AREA_BAGNO_SECURITY_STATUS, AREA_BAGNO_SECURITY_CMD },
    { "Ingresso", AREA_INGRESSO_SECURITY_STATUS, AREA_INGRESSO_SECURITY_CMD }
};

// ============================================================================
// MQTT - CONFIGURAZIONE COMPLETA
// ============================================================================

// ============================================================================
// DEVICE - SMHUB / ZIGBEE2MQTT
// ============================================================================
static constexpr FrontendConfig::MQTT::EnumValue
    EGLO99099_Actions[] =
{
    { "on",                           1 },
    { "off",                          2 },

    { "red",                          3 },
    { "red_long",                     4 },

    { "refresh",                      5 },
    { "refresh_long",                 6 },

    { "refresh_colored",              7 },
    { "refresh_colored_long",         8 },

    { "blue",                         9 },
    { "blue_long",                   10 },

    { "green",                       11 },
    { "green_long",                  12 },

    { "brightness_step_up",           13 },
    { "brightness_step_down",         14 },
    { "brightness_move_to_level",     15 },

    { "color_temperature_step_up",    16 },
    { "color_temperature_step_down",  17 },
    { "color_temperature_move",       18 },

    { "recall_1",                     19 },
    { "recall_1_long",                20 },

    { "recall_2",                     21 },
    { "recall_2_long",                22 }
};

static constexpr FrontendConfig::MQTT::EnumValue
    IRB4_SystemModes[] =
{
    { "off",      0 },
    { "heat",     1 },
    { "cool",     2 },
    { "auto",     3 },
    { "dry",      4 },
    { "fan_only", 5 }
};

static constexpr FrontendConfig::MQTT::EnumValue
    IRB4_FanModes[] =
{
    { "off",    0 },
    { "low",    1 },
    { "medium", 2 },
    { "high",   3 },
    { "auto",   4 }
};

static constexpr FrontendConfig::MQTT::EnumValue
    IRB4_LouverPositions[] =
{
    { "fully_open",          0 },
    { "fully_closed",        1 },
    { "half_open",           2 },
    { "quarter_open",        3 },
    { "three_quarters_open", 4 }
};

// ============================================================================
// TINT 404049D
// ============================================================================

static constexpr FrontendConfig::MQTT::EnumValue
    TINT404049D_Actions[] =
{
    { "on",                       1 },
    { "off",                      2 },

    { "brightness_step_up",       3 },
    { "brightness_step_down",     4 },

    { "brightness_move_up",       5 },
    { "brightness_move_down",     6 },

    { "brightness_stop",          7 },

    { "color_temperature_move",   8 },
    { "color_move",               9 },

    { "scene_1",                 10 },
    { "scene_2",                 11 },
    { "scene_3",                 12 },
    { "scene_4",                 13 },
    { "scene_5",                 14 },
    { "scene_6",                 15 },
    { "scene_7",                 16 },
    { "scene_8",                 17 },
    { "scene_9",                 18 },
    { "scene_10",                19 }
};

// ============================================================================
// TUYA TS0215A REMOTE
// ============================================================================

static constexpr FrontendConfig::MQTT::EnumValue
    TS0215A_RemoteActions[] =
{
    { "disarm",            1 },
    { "arm_day_zones",     2 },
    { "arm_night_zones",   3 },
    { "arm_all_zones",     4 },
    { "exit_delay",        5 },
    { "emergency",         6 }
};

static const FrontendConfig::MQTT::Device
    MQTT_SMHub_Devices[] =
{
    /*
     * ============================================================
     * 4DI4DO - Pergola
     * ============================================================
     */

    {
        "4DI4DOPergola",
        "Comando Pergola",

        {
            {
                "state_l1",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::BOOL,
                AREA_CUCINA_LUCE_1,
                1.0f
            },

            {
                "state_l2",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::BOOL,
                AREA_CUCINA_BLUETOOTH,
                1.0f
            },

            {
                "state_l3",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::BOOL,
                302,
                1.0f
            },

            {
                "state_l4",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::BOOL,
                303,
                1.0f
            }
        }
    },


    /*
     * ============================================================
     * EGLO 99099 - Telecomando
     * ============================================================
     */

    {
        "Telecomando",
        "Telecomando EGLO 99099",

        {
            {
                "action",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                500,
                1.0f,
                EGLO99099_Actions
            },

            {
                "action_group",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                501,
                1.0f
            },

            {
                "action_level",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                502,
                1.0f
            },

            {
                "action_color_temperature",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                503,
                1.0f
            }
        }
    },


    /*
     * ============================================================
     * NodOn IRB-4-1-00 - IR Blaster
     * ============================================================
     */

    {
        "CmdScaldabagno",
        "IR Blaster",

        {
            /*
             * ----------------------------------------------------
             * Temperatura ambiente
             * ----------------------------------------------------
             */

            {
                "local_temperature",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::FLOAT,
                505,
                0.1f
            },


            /*
             * ----------------------------------------------------
             * Setpoint raffrescamento
             * ----------------------------------------------------
             */

            {
                "occupied_cooling_setpoint",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::FLOAT,
                506,
                1.0f
            },


            /*
             * ----------------------------------------------------
             * Setpoint riscaldamento
             * ----------------------------------------------------
             */

            {
                "occupied_heating_setpoint",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::FLOAT,
                507,
                1.0f
            },


            /*
             * ----------------------------------------------------
             * Modalità climatizzazione
             * ----------------------------------------------------
             */

            {
                "system_mode",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                508,
                1.0f,
                IRB4_SystemModes
            },


            /*
             * ----------------------------------------------------
             * Velocità ventola
             * ----------------------------------------------------
             */

            {
                "fan_mode",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                509,
                1.0f,
                IRB4_FanModes
            },


            /*
             * ----------------------------------------------------
             * Posizione aletta
             * ----------------------------------------------------
             */

            {
                "ac_louver_position",
                FrontendConfig::MQTT::Mapping::Direction::READ_WRITE,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                510,
                1.0f,
                IRB4_LouverPositions
            },


            /*
             * ----------------------------------------------------
             * Umidità
             * ----------------------------------------------------
             */

            {
                "humidity",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::FLOAT,
                511,
                0.1f
            }
        }
    },

    // ============================================================================
    // TINT 404049D
    // ============================================================================
    {
        "Telecomando01",
        "Telecomando Tint 404049D",

        {
            {
                "action",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                -1, //Non scrivono nessuna area, passano dalla callback OnMQTTCommand()
                1.0f,
                TINT404049D_Actions
            },

            {
                "action_group",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                -1, //Non scrivono nessuna area, passano dalla callback OnMQTTCommand()
                1.0f
            },

            {
                "linkquality",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                -1, //Non scrivono nessuna area, passano dalla callback OnMQTTCommand()
                1.0f
            }
        }
    },

    // ============================================================================
    // TUYA TS0215A SECURITY REMOTE
    // ============================================================================

    {
        "TelecomandoAntiF",
        "Tuya TS0215A Security Remote",

        {
            {
                "action",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::ENUM,
                AREA_MQTT_HANDCONTROL, 
                1.0f,
                TS0215A_RemoteActions
            },

            {
                "battery",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                -1, // gestito da OnMQTTCommand()
                1.0f
            },

            {
                "linkquality",
                FrontendConfig::MQTT::Mapping::Direction::READ,
                FrontendConfig::MQTT::Mapping::DataType::INT,
                -1, // gestito da OnMQTTCommand()
                1.0f
            }
        }
    }
};



// ============================================================================
// CLIENT MQTT
// ============================================================================
//
// Client 0:
//     SMHub / Zigbee2MQTT
//
// Client 1:
//     Home Assistant MQTT Discovery
//
// Il client Home Assistant non possiede Device/Mapping statici.
//
// Le entity vengono generate automaticamente da:
//
//     DomoIntrospection
//         -> DomoSemanticResolver
//         -> DMHADiscovery
//
// ============================================================================

IPAddress Mosquito_Addr=IPAddress(192, 168, 12, 212); //101

static const FrontendConfig::MQTT::Client MQTT_CLIENTS[] =
{
    // ========================================================================
    // CLIENT 0
    // SMHUB / ZIGBEE2MQTT
    // ========================================================================

    {
        true,

        Mosquito_Addr,

        1883,

        FrontendConfig::MQTT::Client::Backend::ZIGBEE2MQTT,

        "SMHub",

        "opta_domotica",

        MQTT_SMHub_Devices,

        sizeof(MQTT_SMHub_Devices) /
            sizeof(MQTT_SMHub_Devices[0])
    },


    // ========================================================================
    // CLIENT 1
    // HOME ASSISTANT AUTO DISCOVERY
    // ========================================================================
    //
    // Nessuna tabella MQTT_HA_Devices.
    //
    // Il client serve esclusivamente per:
    //
    //   - pubblicare MQTT Discovery
    //   - pubblicare gli stati delle entity
    //   - ricevere i command topic Home Assistant
    //   - pubblicare availability
    //
    // ========================================================================

    {
        true,

        Mosquito_Addr,

        1883,

        FrontendConfig::MQTT::Client::Backend::HOME_ASSISTANT,

        "DomoManager",  //Il nome che appare come prefisso su tutti gli item

        "domomanager",

        nullptr,

        0
    }
};



// ------------------------------------------------------------
// GENERIC SENSOR CONFIGURATION
// These configs tell GenericSensor where to read values from.
// Type::BUFFER means read from Buffer area.
// ------------------------------------------------------------
static GenericSensor::Config tempSensorCfg  = { GenericSensor::Config::Type::BUFFER, AREA_PMETER_CURRENT };
static GenericSensor::Config windSensorCfg  = { GenericSensor::Config::Type::BUFFER, AREA_PMETER_CURRENT };
static GenericSensor::Config rainSensorCfg  = { GenericSensor::Config::Type::BUFFER, AREA_PMETER_CURRENT };
static GenericSensor::Config lightSensorCfg = { GenericSensor::Config::Type::BUFFER, AREA_PMETER_CURRENT };

// ======================================================
// WEATHER CONFIG
// - weatherCommon contains function hooks and scaling/thresholds
// - weatherConfig contains runtime thresholds and debounce settings
// - weatherParams is the FrontendConfig::Weather instance used at startup
// ======================================================

// Common readers use GenericSensor::read with the DomoManager buffer.

static WeatherStation::CommonConfig weatherCommon = {
    .readTemp  = [](){ return GenericSensor::read(tempSensorCfg,  DomoManager::instance->getBuffer()); },
    .readWind  = [](){ return GenericSensor::read(windSensorCfg,  DomoManager::instance->getBuffer()); },
    .readRain  = [](){ return GenericSensor::read(rainSensorCfg,  DomoManager::instance->getBuffer()); },
    .readLight = [](){ return GenericSensor::read(lightSensorCfg, DomoManager::instance->getBuffer()); },

    .tempFactor  = 100.0f,
    .windFactor  = 6.0f,
    .rainFactor  = 20.0f,
    .lightFactor = 100.0f,

    .lowTempThreshold  = 5.0f,
    .highTempThreshold = 40.0f,
    .highWindThreshold = 200.0f,
    .highRainThreshold = 300.0f,

    .windGustDelta = 3.0f,
    .alarmDebounce = 3
};

static WeatherStation::Config weatherConfig = {
    .common = weatherCommon,

    .lightDayThreshold   = 300.0f,
    .lightNightThreshold = 200.0f,

    .rainStartThreshold = 40.0f,
    .rainStopThreshold  = 20.0f,
    .rainStartDebounce  = 3,
    .rainStopDebounce   = 3,

    .gustDebounce = 2
};

static FrontendConfig::Weather WEATHER_PARAMS = {
    .enabled=false,
    .intervalMs=5000,
    .config = weatherConfig,
    .autoCloseWindows = true
};

// ======================================================
// POWER CONFIG (moved out of main logic)
// - powerParams contains power management settings and load definitions
// ======================================================
static FrontendConfig::Power POWER_PARAMS = {
    .enabled=true,
    .reporting=false,
    .intervalMs=15000,
    .limitSoft = 2800.0f,
    .limitHard = 3500.0f,

    .autoTune = true,
    .tuneIntervalMs = 2 * 60 * 1000UL,

    .loadShedStatusArea =
            AREA_POWER_LOAD_SHED_STATUS,

    // Carichi
    .loads = {
        { "Volano termico", 4, 2500.0f, 5, 5 },
        { "Stufa bagno", 3, 2500.0f, 5, 5 },
        { "Boiler acqua calda", 2, 1200.0f, 5, 5 },
        { "Piastra induzione", 1, 2000.0f, 30, 30, 
        {
            LoadPowerSensorConfig::MeasureType::AMPERE,
            {
                GenericSensor::Config::Type::BUFFER,
                SENSORE_CUCINA_INDUZIONE
            },

            0.01f,  // 783 diventa 7,83 A
            230.0f, // tensione
            0.95f,  // fattore di potenza
            0.05f   // ON sopra 0,05 A
        } },
        { "Forno", 0, 1800.0f, 30, 30 }
    },

    .loadCount = 5,
};

// ------------------------------------------------------------
// HVAC ZONES
// Each zone: name, default setpoint, enabled flag, sensor area
// ------------------------------------------------------------
static FrontendConfig::HVAC::Zone HVAC_ZONES[] = {
    { "Giorno", AREA_SETPOINT_TEMP_GIORNO, SENSORE_CUCINA_TEMP, SENSORE_CUCINA_HUM, 1  },
    { "Notte", AREA_SETPOINT_TEMP_NOTTE, SENSORE_CAMERA_TEMP, SENSORE_CAMERA_HUM, 1  },
    { "Bagno", AREA_SETPOINT_TEMP_BAGNO, SENSORE_BAGNO_TEMP, SENSORE_BAGNO_HUM, 1  }
};

// ======================================================
// HEAT PUMP STATIC CONFIGURATION (pdcParams)
// - hysteresis, defrost thresholds, timing limits
// ======================================================
static const HeatPumpController::Config HEAT_PUMP_PARAMS = {
    .hysteresis              = 0.5f,
    .fanHysteresis           = 0.3f,

    .diffLow                 = 0.5f,
    .diffMed                 = 1.5f,

    .defrostThreshold        = 3.0f,
    .defrostDurationMs       = 300000,

    .maxOnTimeMs             = 7200000,
    .minSwitchDelayMs        = 120000,
    .minOffTimeMs            = 180000,

    .minOutdoorTemp          = -7.0f,
    .maxOutdoorTemp          = 45.0f,

    .windowOpenTimeoutMs     = 15000,

    .postCirculationMs       = 60000,
    .minCirculationCycleMs   = 5000
};

// ======================================================
// AVERAGES (MEDIE)
// - groups of sensors used to compute aggregated values
// ======================================================

// Temperature sensors group (each sensor has a scale factor)
static const FrontendConfig::Averages::Sensore sensoriTemp[] = {
    { SENSORE_CAMERA_TEMP,  0.1f },
    { SENSORE_BAGNO_TEMP,   0.1f },
    { SENSORE_CUCINA_TEMP,  0.1f }
};

// Humidity sensors group
static const FrontendConfig::Averages::Sensore sensoriHum[] = {
    { SENSORE_CAMERA_HUM,  0.1f },
    { SENSORE_BAGNO_HUM,   0.1f },
    { SENSORE_CUCINA_HUM,  0.1f }
};

// Groups definition: name, outScale, output area, sensors array, sensor count
static const FrontendConfig::Averages::Gruppo MEAN_GROUPS[] = {
    {
        "Temperature",        // nome gruppo
        10.0f,                // outScale (scrittura *10)
        AREA_MEAN_TEMPS,      // area di output
        sensoriTemp,          // array sensori
        sizeof(sensoriTemp) / sizeof(sensoriTemp[0])
    },
    {
        "Umidita",
        10.0f,
        AREA_MEAN_HUMS,
        sensoriHum,
        sizeof(sensoriHum) / sizeof(sensoriHum[0])
    }
};

// ======================================================
// AEE VARIABLE DEFINITIONS (Bridge group)
// - maps buffer areas and functions to AEE variables exposed to frontend
// ======================================================
static const AEEVarDef AEE_VARS[] = {

    // ============================================================
    // SECURITY (buffer → bool)
    // ============================================================
    { "allarmeIntrusione", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_SECURITY_STATUS, 0,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    { "allarmeAllagamento", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_SECURITY_STATUS, 2,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    { "allarmeFumo", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_SECURITY_STATUS, 3,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    { "porteAperte", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_SECURITY_STATUS, 5,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    { "finestreAperte", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_SECURITY_STATUS, 4,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    { "systemStatus", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        DeviceManager::AREA_SYSTEM_ERRORS, -1,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    // ============================================================
    // PRESENZA (modulo → frontend)
    // ============================================================
    { "arrivoCasa", AEEDirection::ModuleToFrontend,
        AEEVarSourceType::None,
        -1, -1,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::INT },

    { "proximity", AEEDirection::ModuleToFrontend,
        AEEVarSourceType::None,
        -1, -1,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::BOOL },

    // ============================================================
    // HVAC (funzioni)
    // ============================================================
    { "temperaturaMediaInterna", AEEDirection::FrontendToModule,
        AEEVarSourceType::Function,
        -1, -1,
        {},
        [](){ return DomoManager::instance->getAverages().groupAverage("Temperature"); },
        nullptr,
        nullptr,
        AEEVarType::FLOAT,
        0.3f   // 🔥 minDelta = 0.3°C
    },

    { "umiditaMedia", AEEDirection::FrontendToModule,
        AEEVarSourceType::Function,
        -1, -1,
        {},
        [](){ return DomoManager::instance->getAverages().groupAverage("Umidita"); },
        nullptr,
        nullptr,
        AEEVarType::FLOAT, 
        0.5f   // 🔥 minDelta = 0.3°C
    },

    // ============================================================
    // POWER (buffer)
    // ============================================================
    { "gridPower", AEEDirection::FrontendToModule,
        AEEVarSourceType::BufferArea,
        AREA_PMETER_POWER, -1,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::FLOAT,
        50.0f,   // 🔥 minDelta = 50 W
        0.01f    //Scala la variabile 2 decimale
    },

    // ============================================================
    // TIME (modulo → frontend)
    // ============================================================
    { "epoch", AEEDirection::ModuleToFrontend,
        AEEVarSourceType::None,
        -1, -1,
        {},
        nullptr, nullptr, nullptr,
        AEEVarType::INT, 0.0f }
        
};

// ============================================================================
// ACCESS READERS
//
// Configurazione fisica dei lettori.
//
// Le definizioni dei protocolli sono statiche e immutabili.
// Le istanze FanvilWebAPI e X3WebAPI verranno invece create
// dal DomoManagerFrontendEngine.
//
// validCardCode:
//   carta valida esclusivamente sul singolo lettore.
//
// Il codice comune viene configurato tramite:
//
//   AccessControlService::Config::commonCardCode
// ============================================================================

static const AccessReader
ACCESS_READERS[] =
{
    {
        .name =
            "FanvilIngresso",

        .def =
            &FanvilWebAPI::ReaderDefinition(),

        /*
        * Per il primo test lascia nullptr.
        * Successivamente potrai configurare il MAC.
        */
        .readerAddress =
            nullptr,

        /*
         * Codice fisso.
         */
        .readCardCode =
            []() -> String
            {
                return
                    "2953393440";
            },

        .enabled =
            true,

        .doorIndex =
            1,

        .area = AREA_CUCINA_LUCE_1,

        .authorizedMessageKey = "RELAY_OPEN"
    },

    {
        .name =
            "X3Ingresso",

        .def =
            &AxessTMCWebAPI::ReaderDefinition(),
        
        .readerAddress = "00:04:24:D2:CA:13:BF:AA",

        .readCardCode =
            []() -> String
            {
                if (!DomoManager::instance)
                    return "";

                return String(
                    DomoManager::instance
                        ->getRuntimeStore()
                        .getString(
                            RuntimeHandles::room1Card,
                            ""
                        )
                );
            },

        .enabled =
            true,

        .doorIndex =
            1,

        .area = AREA_CUCINA_LUCE_1,
        .authorizedMessageKey = nullptr
    }
};


// ============================================================================
// POLLING DEVICES
//
// Utilizzati solamente quando:
//
//   c.webApi.client.enabled == true
//
// Il polling HTTP resta indipendente dal controllo accessi.
//
// I profili sono statici e immutabili, quindi possono essere
// referenziati da questo array globale.
// ============================================================================

static const WebApiDevice
WEB_API_DEVICES[] =
{
    {
        "FanvilIngresso",
        &FanvilWebAPI::Profile(),
        "192.168.12.216",
        80,

       /*
         * Intervallo zero:
         * nessuna richiesta automatica.
         */
        0,

        /*
         * Nessun messaggio di polling.
         */
        nullptr,

        true,

        /*
        * HTTP credentials.
        */
        {
            "admin",
            "admin"
        }
    },

    // ========================================================================
    // DOMOMANAGER ONLINE
    //
    // intervalMs = 0:
    //   nessun polling automatico.
    //
    // pollMessageKey = nullptr:
    //   le richieste vengono avviate esplicitamente dal gestore
    //   della configurazione.
    // ========================================================================
    {
        "DomoManagerOnline",
        &DomoManagerOnlineClient::Profile(),
        "config.domo-manager.it",
        80,
        0,
        nullptr,
        true
    },

    {
        "ReolinkIngresso",
        &ReolinkWebAPI::Profile(),
        "192.168.12.215",
        8080,
        /*
        * Interrogazione AI ogni secondo.
        */
        1000UL,

        ReolinkWebAPI::
            MESSAGE_AI_STATE,
        true,
        {
            "admin",
            "admin123"
        }
    }
};

