/*
 * Storage utilities for persisting credentials in NVS
 */

#ifndef LIBSTORAGE_H
#define LIBSTORAGE_H

#include <Arduino.h>

// Wi‑Fi credentials
bool saveWiFiCredentials(const String &ssid, const String &password);
bool loadWiFiCredentials(String &outSsid, String &outPassword);
bool clearWiFiCredentials();
bool hasWiFiCredentials();

// Firmware version
bool saveFirmwareVersion(const String &version);
bool loadFirmwareVersion(String &outVersion);
String getFirmwareVersion(); // Retorna la versión guardada o la constante por defecto

// El estado de una actualizacion que todavia no se dio por buena. Ver el
// comentario de libstorage.cpp: una version grabada no es una version
// instalada hasta que el dispositivo vuelve y demuestra que funciona.
bool saveVersionPendiente(const String &version);
String loadVersionPendiente();
bool clearVersionPendiente();
bool saveVersionRechazada(const String &version);
String loadVersionRechazada();

// Prueba de reversion pedida desde el aviso, de un solo uso.
bool guardarPruebaDeReversion();
bool tomarPruebaDeReversion();

#endif /* LIBSTORAGE_H */
