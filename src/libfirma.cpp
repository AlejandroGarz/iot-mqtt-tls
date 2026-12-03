/*
 * The MIT License
 *
 * Copyright 2026 Alvaro Salazar <alvaro@denkitronik.com>.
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

#include <libfirma.h>

// mbedtls viene dentro del nucleo: es la misma biblioteca que sostiene el TLS
// del broker, de modo que esto no agrega ninguna dependencia nueva.
#include <mbedtls/md.h>
#include <mbedtls/pk.h>
#include <mbedtls/base64.h>

// La clave publica con la que se comprueba la firma del binario.
//
// No viene ninguna por omision, y eso es a proposito. Una clave publica de
// relleno en el repositorio seria peor que no tener ninguna: el firmware
// exigiria firmas que solo quien tenga la privada de ese par podria producir,
// y nadie la tiene. Mientras no se configure una clave, este firmware no
// comprueba firmas y lo dice en el registro en cada arranque.
//
// Se configura con OTA_PUBLIC_KEY, en el .env o en los secrets, y el guion de
// compilacion escribe con ella una cabecera generada. El mismo rodeo que con
// ROOT_CA, y por el mismo motivo: un PEM tiene saltos de linea y no cabe en un
// "#define".
//
// La clave publica no es un secreto: sirve para comprobar firmas, no para
// hacerlas. La privada es la que vive en un secret del repositorio y no sale
// del flujo de trabajo que firma.
#ifdef CLAVE_OTA_DESDE_ENTORNO
#include "clave_ota_env.h"
static const char* clavePublica = CLAVE_OTA_ENV;
#else
static const char* clavePublica = NULL;
#endif

bool firmaHayClave() {
    return clavePublica != NULL;
}

static mbedtls_md_context_t resumen;
static bool resumenAbierto = false;
static uint8_t digest[32] = { 0 };
static bool digestListo = false;

void firmaIniciar() {
    if (resumenAbierto) {
        mbedtls_md_free(&resumen);
        resumenAbierto = false;
    }
    digestListo = false;
    mbedtls_md_init(&resumen);
    // Se usa la interfaz generica (mbedtls_md_*) y no la especifica de SHA-256
    // porque los nombres de la especifica cambiaron entre mbedtls 2 y 3; esta
    // es igual en las dos.
    const mbedtls_md_info_t* tipo = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
    if (mbedtls_md_setup(&resumen, tipo, 0) != 0) return;
    if (mbedtls_md_starts(&resumen) != 0) return;
    resumenAbierto = true;
}

void firmaAgregar(const uint8_t* datos, size_t cuantos) {
    if (!resumenAbierto || datos == NULL || cuantos == 0) return;
    mbedtls_md_update(&resumen, datos, cuantos);
}

String firmaResumenHex() {
    if (!digestListo) return String("");
    char texto[65];
    for (int i = 0; i < 32; i++) {
        sprintf(texto + i * 2, "%02x", digest[i]);
    }
    texto[64] = '\0';
    return String(texto);
}

bool firmaComprobar(const uint8_t* resumenSha256, const char* firmaBase64,
                    const char* clavePem) {
    if (resumenSha256 == NULL || clavePem == NULL) {
        Serial.println("Firma: falta el resumen o la clave publica");
        return false;
    }
    if (firmaBase64 == NULL || firmaBase64[0] == '\0') {
        Serial.println("Firma: no hay firma que comprobar");
        return false;
    }

    // Una firma ECDSA sobre la curva P-256 mide 70, 71 o 72 bytes en DER, de
    // modo que 96 bytes de holgura sobran y a la vez acotan lo que se acepta.
    uint8_t firma[96] = { 0 };
    size_t largoFirma = 0;
    int decodificada = mbedtls_base64_decode(firma, sizeof(firma), &largoFirma,
                                             (const unsigned char*)firmaBase64,
                                             strlen(firmaBase64));
    if (decodificada != 0) {
        Serial.printf("Firma: el base64 no se pudo decodificar (-0x%04x)\n",
                      -decodificada);
        return false;
    }

    mbedtls_pk_context clave;
    mbedtls_pk_init(&clave);
    // La longitud incluye el cero final: asi lo pide mbedtls para un PEM.
    int leida = mbedtls_pk_parse_public_key(&clave,
                                            (const unsigned char*)clavePem,
                                            strlen(clavePem) + 1);
    if (leida != 0) {
        Serial.printf("Firma: la clave publica no se pudo leer (-0x%04x)\n", -leida);
        mbedtls_pk_free(&clave);
        return false;
    }

    int comprobada = mbedtls_pk_verify(&clave, MBEDTLS_MD_SHA256,
                                       resumenSha256, 32,
                                       firma, largoFirma);
    mbedtls_pk_free(&clave);

    if (comprobada != 0) {
        Serial.printf("Firma: NO corresponde (-0x%04x)\n", -comprobada);
        return false;
    }
    return true;
}

bool firmaValida(const char* firmaBase64) {
    if (!resumenAbierto) {
        Serial.println("Firma: no se calculo el resumen del binario");
        return false;
    }

    int cerrado = mbedtls_md_finish(&resumen, digest);
    mbedtls_md_free(&resumen);
    resumenAbierto = false;
    if (cerrado != 0) {
        Serial.println("Firma: no se pudo cerrar el resumen");
        return false;
    }
    digestListo = true;

    if (clavePublica == NULL) {
        Serial.println("Firma: este firmware no lleva clave publica");
        return false;
    }

    if (!firmaComprobar(digest, firmaBase64, clavePublica)) {
        return false;
    }

    Serial.println("Firma: correcta");
    return true;
}
