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

// Lösung mit Ziffern anzeigen auf der matrix

bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;

    unsigned char buffer[17] = {0};
    buffer[0] = 0x00; // Adresse de départ pour le HT16K33

    // Convertir la distance en cm
    int dist_cm = dist / 10; // si dist est en mm
    if (dist_cm > 99) dist_cm = 99;
    if (dist_cm < 0)  dist_cm = 0;

    // Extraire les deux chiffres
    int tens = dist_cm / 10;
    int ones = dist_cm % 10;

    // Table des chiffres (8x8 police simplifiée)
    const uint8_t digits[10][4] = {
        {0x3E,0x22,0x22,0x3E}, // 0
        {0x00,0x00,0x00,0x3E}, // 1
        {0x3A,0x2A,0x2A,0x2E}, // 2
        {0x22,0x2A,0x2A,0x3E}, // 3
        {0x0E,0x08,0x08,0x3E}, // 4
        {0x2E,0x2A,0x2A,0x3A}, // 5
        {0x3E,0x2A,0x2A,0x3A}, // 6
        {0x02,0x02,0x02,0x3E}, // 7
        {0x3E,0x2A,0x2A,0x3E}, // 8
        {0x2E,0x2A,0x2A,0x3E}  // 9
    };

    // Effacer la matrice
    for (int i = 1; i < 17; i++) buffer[i] = 0x00;

    // Afficher le chiffre des dizaines (colonnes 0–3)
    for (int x = 0; x < 4; x++) {
        int idx = 1 + x * 2;
        buffer[idx] = digits[tens][x];
    }

    // Afficher le chiffre des unités (colonnes 4–7)
    for (int x = 0; x < 4; x++) {
        int idx = 1 + (x + 4) * 2;
        buffer[idx] = digits[ones][x];
    }

    // Envoyer à la matrice
    matrix_write(buffer, sizeof(buffer));
    return true;
}

// Lösung mit 5cm pro pixel
/*
bool matrix_distance(int dist)
{
    if (!matrix_ready())
        return false;


    unsigned char buffer[17] = {0};
    buffer[0] = 0x00;

    int pixels = dist / 50;
    if(pixels > 64){
        pixels = 64;
    }
    if(pixels < 0 ){
        pixels = 0;
    }
        
    for(int i= 0; i < pixels;i++){
        int xi = i % 8;
        int yi = i / 8;
        int idx = 1 + xi * 2;
        buffer[idx] |= (1 << yi);    
    }

    matrix_write(buffer, sizeof(buffer));

    return true;
}
*/

void matrix_init(void)
{

     // --- Initialisation TWI (obligatoire avant l'init de la matrice) ---
    PMC_PCER0 = (1u << 23);   // activer horloge TWI1
    PIOB_OER = PIOB_OER_P12 | PIOB_OER_P13;
    // optional: line 103 104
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
        0xEF, // dimming set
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

     if (state.sonic && value.sonic.new) {
        matrix_distance(value.sonic.distance -value.goal);
        //value.sonic.new=false;
    }
    else{
    unsigned char buffer[17] = {0};
    buffer[0] = 0x00;  // adresse de départ RAM du HT16K33

    // Modèle du chiffre "5"
    const uint8_t digit5[8] = {
        0xF0, 0x80, 0xF0,  0x10,  0x10,  0xF0,  0x00,  0x00   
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
