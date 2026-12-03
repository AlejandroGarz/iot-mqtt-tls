/*
 * The MIT License
 *
 * Copyright 2024 Alvaro Salazar <alvaro@denkitronik.com>.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#ifndef LIBOTA_H
#define LIBOTA_H

#include <Arduino.h>
// Por WiFiClient, que se usa al leer el flujo de la descarga. Antes llegaba de
// rebote con HTTPClient.h; en los nucleos nuevos hay que pedirlo.
#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>

// Constantes para OTA
// El aviso de firmware nuevo se dirige a un modelo de placa, no a un dispositivo:
// un solo mensaje llega a toda la flota que comparte binario. El modelo se puede
// fijar desde el .env con OTA_MODEL; si no se define, se usa el de esta serie.
#ifndef OTA_MODEL
#define OTA_MODEL "esp32-s3"
#endif
#define OTA_TOPIC "flota/" OTA_MODEL "/ota"  // Tópico donde se anuncia el firmware nuevo
#define OTA_BUFFER_SIZE 4096                 // Tamaño del buffer para descargar firmware

// Tiempo maximo sin recibir un solo byte antes de dar la descarga por perdida.
// Sin un tope, un enlace que se corta a media descarga deja la tarea girando
// para siempre con la particion a medio escribir.
#define OTA_ESPERA_MAXIMA_MS 15000UL

// En cuantas tandas se reparte la flota. Cada dispositivo cae siempre en la
// misma, porque sale del ultimo byte de su direccion MAC: no hace falta
// configurar nada en la placa ni llevar una lista en ningun sitio.
#define OTA_TANDAS 10

// Plazo para que un arranque en prueba se confirme solo si no logro demostrar
// que el dispositivo hace su trabajo. Una reversion equivocada cuesta mas que
// una confirmacion generosa: lo que se quiere atajar es un binario que no
// arranca, y ese no llega ni a contar el plazo.
#define OTA_PLAZO_DE_CONFIRMACION_MS 120000UL

// Estructura para pasar datos a la tarea OTA
struct OTAData {
    char* url;
    char* version;
    char* firma;
};

// Funciones para OTA
void setupOTA(PubSubClient & client);                            // Configuración inicial de OTA
void checkOTAUpdate(const char* payload);   // Verifica si hay actualizaciones disponibles
void performOTAUpdateTask(void* parameter); // Función que ejecuta la OTA (en otro hilo)
void subscribeToOTATopic(PubSubClient & client);                 // Suscribe al tópico de OTA
void startOTATask(const char* url, const char* version, const char* firma); // Lanza la tarea OTA en otro núcleo

// La tanda que le toca a esta placa, de 0 a OTA_TANDAS-1, sacada de su MAC.
int otaTandaDelDispositivo();

// Mira, al arrancar, si este arranque esta en periodo de prueba, y si la
// version anterior volvio sin confirmarse. Va en setup().
void otaRevisarArranque();

// Confirma el arranque cuando el dispositivo ya demostro que hace su trabajo,
// o lo reversa si el aviso pidio probar la reversion. Va en loop().
void otaConfirmarArranque(bool trabajoHecho);
#endif /* LIBOTA_H */
