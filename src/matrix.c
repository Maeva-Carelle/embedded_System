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
#define TWI_MATRIX 1
#define LAB_NUMBER 5
#


// transfer status, returns whether is matrix ready for new transfer
bool matrix_ready(){
    return TWI1_SR & TWI1_SR_TXCOMP;
}


// transfer content consisting of n characters to matrix using DMA
static bool matrix_write(const unsigned char *content, unsigned int n)
{
    if (!matrix_ready() || !content || n == 0)
        return false;

    // Adresse esclave (pas de lecture)
    TWI1_MMR = TWI1_MMR_DADR(MATRIX_ADDR) | TWI1_MMR_IADRSZ_NONE;

    // Charger le buffer dans le DMA (PDC)
    TWI1_TPR = (uint32_t)content; // pointeur de départ
    TWI1_TCR = n;                 // nombre d’octets

    // Lancer la transmission (START + STOP)
    TWI1_CR = TWI1_CR_START | TWI1_CR_STOP;

    // Activer le canal TX du PDC
    //TWI1_PTCR = PERIPH_PTCR_TXTEN;
    // Attendre la fin complète de la transmission
    while (!(TWI1_SR & TWI1_SR_TXCOMP))
        ;

    // Désactiver le canal TX après transfert
    //TWI1_PTCR = PERIPH_PTCR_TXTDIS;

    return true;
}

static bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;

    // Clear the buffer
    memset(buffer, 0, sizeof(buffer));
    buffer[0] = 0x00;  // Start address for display RAM

    // Convert distance to a level (0-8)
    int level = (dist + 2) / 5;  // Each level represents ~5cm
    if (level < 0) level = 0;
    if (level > 8) level = 8;

    // Fill the buffer based on the distance level
    for (int x = 0; x < level; x++) {
        for (int y = 0; y < 8; y++) {
            // Each column is represented by two bytes (for two displays)
            // We'll use the first display (even indices)
            int idx = 1 + y * 2;
            buffer[idx] |= (1 << x);  // Set the bit for this column
        }
    }

    return matrix_write(buffer, sizeof(buffer));
}


void matrix_init(void)
{

     // --- Initialisation TWI (obligatoire avant l'init de la matrice) ---
    PMC_PCER0 = (1u << 23);   // activer horloge TWI1
    PIOB_OER = PIOB_OER_P12 | PIOB_OER_P13;
    PIOB_SODR = PIOB_OER_P13;
    PIOB_CODR = PIOB_OER_P12;
    PIOB_PER = PIOB_OER_P12 | PIOB_OER_P13;


    // disable DMA and reset TWI
    TWI1_PTCR = TWI1_PTCR_RXTDIS | TWI1_PTCR_TXTDIS;
    TWI1_CR = TWI1_CR_SWRST;

    // configure waveform, enable I2C master mode
    TWI1_CWGR = TWI1_CWGR_CKDIV(5) |
    TWI1_CWGR_CHDIV(13) | TWI1_CWGR_CLDIV(13);
    TWI1_MMR = TWI1_MMR_IADRSZ_NONE | TWI1_MMR_DADR(0x70);
    TWI1_CR = TWI1_CR_MSEN;

    
        // enable DMA and interrupt
    TWI1_TPR = 0;
    TWI1_TCR = 0;
    TWI1_PTCR = TWI1_PTCR_RXTEN | TWI1_PTCR_TXTEN;
    NVIC->ISER[0] |= 1 << TWI1_ID; 


    // turn on TWI1 (port multiplexing)
    PIOB_ABSR &= ~(PIOB_ABSR_P12 | PIOB_ABSR_P13);
    PIOB_PDR = PIOB_PDR_P12 | PIOB_PDR_P13;


    unsigned char init_sequence[] = {
        0x21, // internal system clock enable
        0xA0, // row output pin set
        0xE0, // dimming set
        0x81 // blinking set
    };

    for (unsigned int i = 0; i < sizeof(init_sequence); i++)
        while (!matrix_write(init_sequence + i, 1));

    while (!matrix_write(buffer, sizeof(buffer)));

    
    
    unsigned char clear[17] = {0};
    clear[0] = 0x00;
    for (int i = 1; i < 17; i++)
        clear[i] = 0x00;
    matrix_write(clear, sizeof(clear));
}

void matrix_loop(void)
{

     if (state.sonic) {
        matrix_distance(value.sonic.distance - value.goal);
    }
    else{
    unsigned char buffer[17] = {0};
    buffer[0] = 0x00;  // adresse de départ RAM du HT16K33

    // Modèle du chiffre "5"
    const uint8_t digit5[8] = {
        0xFF, 0x80, 0xFE,  0x01,  0x01,  0xFE,  0x00,  0x00   
    };

    // Copier le motif dans le buffer de la matrice
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 8; x++) {
            if (digit5[y] & (1 << (7 - x))) {
                int idx = 1 + x * 2;        // chaque colonne devient une "ligne mémoire"
                buffer[idx] |= (1 << y); // orientation vers le haut
            }
        }
    }
    // Envoyer à la matrice via DMA

        matrix_write(buffer, sizeof(buffer));

    }

}
