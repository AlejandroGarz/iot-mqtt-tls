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

/*
 * Comprobacion de la firma del binario.
 *
 * La direccion de descarga va firmada, pero esa firma dice quien *entrega* el
 * archivo, no quien lo *construyo*. Si el almacenamiento se ve comprometido, la
 * direccion sigue siendo valida y el binario ya no es el que se publico. Lo que
 * cierra ese hueco es firmar el binario: la clave privada vive solo en el
 * flujo de trabajo, y el dispositivo lleva grabada la clave publica, que no
 * sirve para firmar nada.
 *
 * El resumen se va calculando con los mismos trozos que se graban en la
 * particion de reserva: el binario pesa casi un megabyte y en la memoria del
 * dispositivo no cabe entero, de modo que no hay un momento en el que se pueda
 * mirar completo.
 */

#ifndef LIBFIRMA_H
#define LIBFIRMA_H

#include <Arduino.h>

/// Cierto si este firmware se compilo con una clave publica, es decir si de
/// verdad puede comprobar firmas. Sin clave no hay comprobacion posible, y el
/// dispositivo tiene que decirlo en vez de dar por buena una firma que no mira.
bool firmaHayClave();

/// Arranca un resumen SHA-256 nuevo. Se llama antes del primer trozo.
void firmaIniciar();

/// Suma al resumen un trozo recien descargado.
void firmaAgregar(const uint8_t* datos, size_t cuantos);

/// Comprueba una firma suelta: el resumen SHA-256 de 32 bytes, la firma en
/// base64 y la clave publica en PEM. Es la parte que hace el trabajo, y esta
/// aparte para poder probarla en el propio chip con un vector conocido, sin
/// depender de una descarga ni de la clave configurada.
bool firmaComprobar(const uint8_t* resumenSha256, const char* firmaBase64,
                    const char* clavePem);

/// Cierra el resumen y comprueba la firma que venia en el aviso, en base64.
/// Devuelve cierto solo si la firma corresponde a ese resumen y a la clave
/// publica grabada en el firmware.
bool firmaValida(const char* firmaBase64);

/// El resumen ya cerrado, en hexadecimal, para dejarlo en el registro. Vale
/// despues de firmaValida() y sirve para comparar a mano con sha256sum.
String firmaResumenHex();

#endif /* LIBFIRMA_H */
