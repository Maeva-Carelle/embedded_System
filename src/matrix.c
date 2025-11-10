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
#define TWI_MATRIX 0
#define LAB_NUMBER 12 


static bool matrix_ready()
{

    return (TWI0_SR & TWI0_SR_TXRDY);
    // TODO
   // return false;
}

static bool matrix_write(const unsigned char *buf, unsigned int n)
{
    // TODO
    if (!buf || n == 0) return false;

    // attendre fin transaction précédente
        //TODO: STOPS HERE

    while (!(TWI0_SR & TWI0_SR_TXCOMP))
        ;

    // config écriture vers adresse 0x70
    TWI0_MMR = 
        TWI0_MMR_DADR(MATRIX_ADDR) |
        TWI0_MMR_MREAD; // write

    for (unsigned i = 0; i < n; i++) {

        // attendre que THR soit prêt

            //TODO: STOPS HERE

        while (!(TWI0_SR & TWI0_SR_TXRDY)) {
            if (TWI0_SR & TWI0_SR_NACK) return false;
        }

        TWI0_THR = TWI0_THR_TXDATA(buf[i]);  // envoyer octet

        if (i == n - 1)
            TWI0_CR = TWI0_CR_STOP;          // STOP sur dernier byte
    }

    // attendre STOP envoyé

    //TODO: STOPS HERE
    while (!(TWI0_SR & TWI0_SR_TXCOMP))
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
#if (ID_TWI0 < 32)
    PMC_PCER0 = (1u << 22);   // activer horloge TWI0
#else
    PMC->PMC_PCER1 = (1u << (ID_TWI0 - 32));
#endif

    // Add delay after reset
    TWI0_CR = TWI0_CR_SWRST;  // reset TWI
    for (volatile int i = 0; i < 1000; i++);  // Small delay after reset
    (void)TWI0_RHR;          // flush
    
    TWI0_CR = TWI0_CR_MSEN;   // mode maître
    TWI0_CR = TWI0_CR_SVDIS;  // désactiver mode esclave

    // régler fréquence I2C ≈ 100 kHz
    uint32_t mck = 84000000;
    uint32_t cldiv = (mck / (2 * 100000)) - 3;
    uint32_t ckdiv = 0;
    while (cldiv > 255) { cldiv >>= 1; ckdiv++; }

    TWI0_CWGR =
        TWI0_CWGR_CLDIV(cldiv) |
        TWI0_CWGR_CHDIV(cldiv) |
        TWI0_CWGR_CKDIV(ckdiv);

    unsigned char init_sequence[] = {
        0x21, // internal system clock enable
        0xA0, // row output pin set
        0xE0, // dimming set
        0x81, // blinking set
    };

    // Modified initialization loop with retries
    for (unsigned int i = 0; i < sizeof(init_sequence); i++) {
        int retries = 10;
        while (!matrix_write(init_sequence + i, 1) && retries-- > 0) {
            // Add small delay between retries
            for (volatile int j = 0; j < 1000; j++);
        }
        if (retries <= 0) {
            // Handle initialization error (e.g., set an error flag)
            break;
        }
    }

    // Initialize display with empty buffer
    for (int retries = 10; retries > 0; retries--) {
        if (matrix_write(buffer, sizeof(buffer))) {
            break;
        }
        for (volatile int j = 0; j < 1000; j++); // Delay between retries
    }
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
