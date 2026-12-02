/*
 * Copyright (C) 2026 Manuel - EA7JRS
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Entradas de datos del plotter. Fase 1: simulador y puerto serie (RS485 de la placa) con NMEA 0183 / AIS.
 * Lo siguiente (NMEA 2000 por CAN, TCP y UDP por WiFi) entra por aqui mismo.
 */
#pragma once
#include <Arduino.h>

#include "ais.h"
#include "aistargets.h"
#include "deviation.h"
#include "navtex.h"
#include "dsc.h"
#include "nmea.h"
#include "store.h"

namespace links {

struct Status {
    bool simulator = true;
    uint32_t serialBaud = 38400;
    uint32_t serialLines = 0;           // lineas recibidas por el puerto serie
    uint32_t serialLastMs = 0;          // millis() de la ultima
    uint32_t aisMessages = 0;
    bool can = false;                   // NMEA 2000 por el CAN de la placa
    uint32_t canFrames = 0;             // tramas CAN recibidas
    uint32_t canMessages = 0;           // mensajes NMEA 2000 reconocidos
    uint32_t canLastMs = 0;
    int canAddress = -1;                 // direccion reclamada en el bus cuando el piloto sale por NMEA 2000 (-1 = no)
    uint32_t tcpLines = 0, udpLines = 0;   // lineas NMEA recibidas por la red
    uint32_t netLastMs = 0;
    char wxPlace[32] = "";              // ultima observacion de internet: lugar y cuando (0 = ninguna)
    uint32_t wxMs = 0;
    uint32_t skValues = 0;              // Signal K: valores aplicados a la tabla
    char skKey[48] = "";                // ultimo aviso de Signal K (notifications.*): clave, estado y mensaje
    char skState[12] = "";
    char skMessage[96] = "";
    uint32_t skSeq = 0;                 // cambia con cada aviso recibido
    uint32_t bleLines = 0;              // lineas NMEA recibidas por BLE
    uint32_t bleNavSent = 0;            // tandas de rumbo y velocidad mandadas al instrumento de viento
    uint32_t pilotSent = 0;             // tramas enviadas al piloto
    bool hasDeclination = false;        // declinacion del WMM en la posicion del barco (grados, + este)
    double declination = 0;
};

void begin(plotter::DataStore* store);
void loop();                            // llamar a menudo
void setSimulator(bool on);
// Datos de ruta para el piloto: via 1 = RS485, 2 = servidor TCP, 3 = BLE (pasarela). Devuelve false si esa via no esta disponible.
bool sendPilot(const char* sentence, int len, int via);
// Piloto por NMEA 2000 (via 4): reclama direccion en el bus (true) o la suelta (false)
void pilotN2kEnable(bool on);
bool pilotN2kReady();                   // ya tiene direccion y puede emitir
// Emite 129283 (XTE) y 129284 (datos de navegacion) para un piloto del bus. Angulos en grados, distancias en millas,
// posicion del destino en grados, velocidad de acercamiento en nudos. Devuelve false si aun no hay direccion.
bool sendPilotN2k(double xteNm, double bearingDeg, double legBearingDeg, double distanceNm, double destLat, double destLon,
                  uint32_t origWp, uint32_t destWp, double closingKn, bool arrived, bool rhumb);
void applyBle();                        // enlace BLE con la pasarela segun los ajustes
void applyNetwork();                    // WiFi, TCP y UDP segun los ajustes guardados
void setCan(bool on);                   // NMEA 2000 (250 kbit/s, solo escucha); quita el USB nativo de los pines 19 / 20
void injectCanFrame(uint32_t canId, const uint8_t* data, int len);   // pruebas
void setSerialBaud(uint32_t baud);      // 4800 (NMEA clasico) o 38400 (AIS)
const Status& status();
const plotter::NmeaStats& serialStats();
// Blancos AIS (del puerto serie y del simulador), con distancia y CPA respecto al barco: se recalculan cada segundo
plotter::AisTargets& targets();
// Tablilla de desvios del compas (Carta > Astro > Ct). Con settings.devOn se aplica al rumbo magnetico (HDM / HDG)
plotter::DeviationCard& deviationCard();
void saveDeviationCard();               // la guarda en los ajustes
// Mensajes NAVTEX que llegan en sentencias NRX (receptor NAVTEX de a bordo o la app APRS LoRa+ por su servidor NMEA)
plotter::NavtexLog& navtex();
// Alarma 003 del receptor NAVTEX (sentencia ALR): active = el receptor la tiene sin reconocer; ageMs = cuanto hace de la ultima ALR
struct NavtexAlarm { bool seen = false; bool active = false; uint32_t ageMs = 0; uint32_t revision = 0; };
NavtexAlarm navtexAlarm();
bool navtexAck();                       // reconoce la alarma en el receptor (ACN si habla gestion de alertas, si no ACK); false si no hay por donde
// Filtros del receptor NAVTEX (NRM): lo que contesto a la ultima consulta, por frecuencia (0 = 490, 1 = 518, 2 = 4209,5 kHz)
struct NavtexFilters { plotter::NavtexMask m[3]; bool have[3] = {false, false, false}; uint32_t revision[3] = {}; bool link = false; };
NavtexFilters navtexFilters();
bool navtexAskFilters();                // $IICRQ,NRM al receptor; false si no hay enlace TCP NMEA
bool navtexSetFilter(const plotter::NavtexMask& m);   // $IINRM,1,...; el receptor contesta con lo que queda
// Llamadas LSD / DSC (sentencia DSC de una emisora con LSD o de la app APRS LoRa+)
plotter::DscLog& dsc();
void injectLine(const char* line);      // pruebas: una sentencia como si llegara por la red
}
