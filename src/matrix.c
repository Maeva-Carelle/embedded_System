/*
 * Copyright (c) 2025 Hochschule Darmstadt
 *
 * This software is provided exclusively for the practical part of the
 * course 'Embedded Systems' at 'Darmstadt University of Applied Sciences
 * (Hochschule Darmstadt, h_da)'.
 *
 * Any use, distribution, or modification outside this context is prohibited
 * without explicit permission.
 *
 * AUTHORS: David Heiß, Manfred Pester, Jens-Peter Akelbein
 * FILE: matrix.c
 * CONTENTS: implementation for all functions driving I2C LED matrix
 */

#include "matrix.h"

#include <cm3.h>
#include <sam.h>
#include <state.h>
#include <stdbool.h>

static unsigned char buffer[] = {[0 ... 16] = 0};

#define MATRIX_ADDR 0x70
#define TWI_MATRIX TWI1
#define LAB_NUMBER 12 


static bool matrix_ready()
{

    return (TWI_MATRIX->TWI_SR & TWI_SR_TXRDY);
    // TODO
   // return false;
}

static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    // TODO
    if (!buf || n == 0) return false;

    // attendre fin transaction précédente
    while (!(TWI_MATRIX->TWI_SR & TWI_SR_TXCOMP))
        ;

    // config écriture vers adresse 0x70
    TWI_MATRIX->TWI_MMR = 
        TWI_MMR_DADR(MATRIX_ADDR) |
        TWI_MMR_MREAD(0); // write

    for (unsigned i = 0; i < n; i++) {

        // attendre que THR soit prêt
        while (!(TWI_MATRIX->TWI_SR & TWI_SR_TXRDY)) {
            if (TWI_MATRIX->TWI_SR & TWI_SR_NACK) return false;
        }

        TWI_MATRIX->TWI_THR = TWI_THR_TXDATA(buf[i]);  // envoyer octet

        if (i == n - 1)
            TWI_MATRIX->TWI_CR = TWI_CR_STOP;          // STOP sur dernier byte
    }

    // attendre STOP envoyé
    while (!(TWI_MATRIX->TWI_SR & TWI_SR_TXCOMP))
        ;

    return true;
}

static bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;

    /*
     * Beispiel
     * Nur jeder zweiter Eintrag wird auf der Matrix angezeigt.
     * Der Kontroller ist für zwei Matrizen ausgelegt.
     */
   /* for (unsigned int i = 0; i < 8; i++)
    {
        buffer[1 + i * 2] |= 1 << i;
    }
*/

// clear écran
    buffer[0] = 0x00;
    for (int i = 1; i < sizeof(buffer); i++)
        buffer[i] = 0;

    // convertir dist en niveau 0..8
    int level = dist / 5;      // 1 niveau tous les 5 cm
    if (level > 8) level = 8;
    if (level < 0) level = 0;

    // allumer colonnes 0..level
    for (int x = 0; x < level; x++) {
        for (int y = 0; y < 8; y++) {
            int idx = 1 + y * 2;
            buffer[idx] |= (1 << x);
        }
    }
    // TODO

    matrix_write(buffer, sizeof(buffer));
    return true;
}

void matrix_init(void)
{

     // --- Initialisation TWI (obligatoire avant l'init de la matrice) ---
#if (ID_TWI1 < 32)
    PMC->PMC_PCER0 = (1u << ID_TWI1);   // activer horloge TWI1
#else
    PMC->PMC_PCER1 = (1u << (ID_TWI1 - 32));
#endif

    TWI_MATRIX->TWI_CR = TWI_CR_SWRST;  // reset TWI
    (void)TWI_MATRIX->TWI_RHR;          // flush
    TWI_MATRIX->TWI_CR = TWI_CR_MSEN;   // mode maître
    TWI_MATRIX->TWI_CR = TWI_CR_SVDIS;  // désactiver mode esclave

    // régler fréquence I2C ≈ 100 kHz
    uint32_t mck = SystemCoreClock;
    uint32_t cldiv = (mck / (2 * 100000)) - 3;
    uint32_t ckdiv = 0;
    while (cldiv > 255) { cldiv >>= 1; ckdiv++; }

    TWI_MATRIX->TWI_CWGR =
        TWI_CWGR_CLDIV(cldiv) |
        TWI_CWGR_CHDIV(cldiv) |
        TWI_CWGR_CKDIV(ckdiv);

    // TODO

    unsigned char init_sequence[] = {
        0x21, // internal system clock enable
        0xA0, // row output pin set
        0xE0, // dimming set
        0x81, // blinking set
    };

    for (unsigned int i = 0; i < sizeof(init_sequence); i++)
        while (!matrix_write(init_sequence + i, 1));

    while (!matrix_write(buffer, sizeof(buffer)));
}

void matrix_loop(void)
{
    //AUFGABE 3

    /*
     // vider l'écran
    buffer[0] = 0x00;
    for (int i = 1; i < sizeof(buffer); i++)
        buffer[i] = 0;

    // choisir une colonne selon ton numéro
    int col = LAB_NUMBER % 8;

    // allumer toute la colonne "col"
    for (int y = 0; y < 8; y++) {
        int idx = 1 + y * 2;   // adresse HT16K33
        buffer[idx] |= (1 << col);
    }

    // envoyer à la matrice
    matrix_write(buffer, sizeof(buffer));
   // matrix_distance(value.sonic.distance - value.goal);

   */


   if (state.sonic) {
        matrix_distance(value.sonic.distance - value.goal);
    } else {
        // fallback: afficher numéro PC
        buffer[0] = 0x00;
        for (int i = 1; i < sizeof(buffer); i++)
            buffer[i] = 0;

        int col = LAB_NUMBER % 8;

        for (int y = 0; y < 8; y++) {
            int idx = 1 + y * 2;
            buffer[idx] |= (1 << col);
        }

        matrix_write(buffer, sizeof(buffer));
    }
}
