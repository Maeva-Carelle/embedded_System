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
 * FILE: sonic.h
 * CONTENTS: declaration of sonic driver using ultrasonic sensor HC-SR04
 */

#include <sonic.h>

#include <constants.h>
#include <sam.h>
#include <state.h>
#include <matrix.h>

// Measurements restarted with this frequency of trigger pulse
#define TRIGGER_FREQUENCY 10

// Sonic speed is about 343 m/s at 20 degrees Celsius
#define SONIC_SPEED 343

static inline void trigger_enable(void)
{
    PIOC_PDR = PIOC_PDR_P29;
}

static inline void trigger_disable(void)
{
    PIOC_PER = PIOC_PER_P29;
}

static void trigger_init(void)
{
    // Configure TIOB7 as output (Trigger)
    PMC_PCER1= (1u<<(34-32));     // Enable clock for TC2
    PIOC_PDR = PIOC_PDR_P29;        // Disable PIO control → Peripheral
    PIOC_ABSR |= PIOC_ABSR_P29;     // Select peripheral B → TIOB7

     // Configuration du canal TC0 Channel 2 (TIOA8/TIOB7)
    TC2_CCR1= TC2_CCR1_CLKDIS;    // Désactiver le compteur
    //TC2_IDR1= 0xFFFFFFFF;       // Désactiver toutes les interruptions
    TC2_CMR1 = TC2_CMR1_TCCLKS_TIMER_CLOCK1   // Horloge = MCK/2
             | TC2_CMR1_WAVE                  // Mode onde
             | TC2_CMR1_WAVSEL_UP_RC          // Compte jusqu’à RC
             | TC2_CMR1_EEVT_XC0
             | TC2_CMR1_BSWTRG_SET
             | TC2_CMR1_BCPB_CLEAR | TC2_CMR1_BCPC_SET; // TIOB se met à 1 sur RA et revient à 0 sur RC

    // Calcul de la fréquence et de la largeur d'impulsion (10 µs)
    TC2_RC1= (84000000 / 2 / TRIGGER_FREQUENCY);
    TC2_RB1 = (TC2_RC1 / 100000);  // 10 µs (ajuste si besoin selon ton horloge)

    TC2_CCR1 = TC2_CCR1_CLKEN | TC2_CCR1_SWTRG; // Activer et démarrer
    // TODO
}

static void echo_init(void)
{
    uint32_t status = TC2_SR2;  // Lire le Status Register (efface le flag)
    
    PMC_PCER1= (1u<<( 35-32));  // Enable clock for TC8
    PIOC_PDR = PIOC_PDR_P22;            // Disable PIO → Peripheral
    PIOC_ABSR &= ~PIOC_ABSR_P22;        // Peripheral A → TIOA8

    // Mettre le TC en mode capture
    TC2_CCR2 = TC2_CCR2_CLKDIS;
    TC2_IDR2 = 0xFFFFFFFF;
    TC2_CMR2 = TC2_CMR2_TCCLKS_TIMER_CLOCK1   // Horloge = MCK/2
             | TC2_CMR2_ABETRG                // Utilise TIOA comme trigger
             | TC2_CMR2_LDRA_RISING           // Capture RA sur front montant
             | TC2_CMR2_LDRB_FALLING
             | TC2_CMR2_CPCTRG;  // Capture RB sur front descendant

             


             //Aufgabe 3 mit interrupt

             // Activer interruption sur RB (quand front descendant capturé)
    TC2_IER2 = TC2_IER0_LDRBS;

    //  Activer l’interruption NVIC correspondante
    NVIC->ISER[1] = (1 << (35 - 32));  // « Interrupt Set-enable Register »

    TC2_CCR2 = TC2_CCR2_CLKEN | TC2_CCR2_SWTRG; // Démarre la capture
    // TODO
   
}




void sonic_init(void)
{
    trigger_init();
    echo_init();
}

static void trigger_loop(void)
{
    if (state.sonic == SONIC_STATE_OFF)
        trigger_disable();
    else
        trigger_enable();
}

// für Aufgabe 2 
static void echo_loop(void)
{
     
    uint32_t status = TC2_SR2;

    if (status & TC2_SR2_LDRBS) { // both RA & RB captured
        uint32_t ra = TC2_RA2;
        uint32_t rb = TC2_RB2;
        uint32_t ticks = (rb > ra) ? (rb - ra) : (TC2_RC2 - ra + rb);

        float period = 1.0f / (84000000 / 2.0f); // TIMER_CLOCK1
        float time_s = ticks * period;
        float distance_m = (SONIC_SPEED * time_s) / 2.0f;

        value.sonic.distance = (unsigned int) (distance_m *1000); // save in global state
        value.sonic.new = true;
           
    }
   // TODO
}

// für Aufgabe 3
void TC8_Handler(void)
{
    uint32_t status = TC2_SR2;  // Lire le Status Register (efface le flag)
    
    if (status & TC2_SR2_LDRBS) {
        uint32_t ra = TC2_RA2;
        uint32_t rb = TC2_RB2;
        uint32_t ticks = (rb > ra) ? (rb - ra) : (TC2_RC2 - ra + rb);

        float period = 1.0f / (84000000 / 2.0f); // TIMER_CLOCK1 = MCK/2
        float time_s = ticks * period;
        float distance_m = (SONIC_SPEED * time_s) / 2.0f;

        value.sonic.distance = (unsigned int) (distance_m*1000); // save in global state
        value.sonic.new = true;

    }
}


void sonic_loop(void)
{
    trigger_loop();
    //version polling
    //echo_loop();//pas besoin pour le aufgabe 3

 if (state.sonic == SONIC_STATE_ON)
    {
        // convertir la distance en cm (state.sonic_distance est en m)
        //int dist_cm = (int)(value.sonic.distance *1000);

        // afficher sur la matrice
        matrix_distance(value.sonic.distance);
        
    }
    else
    {
        // si OFF → éteindre la matrice
        matrix_loop();
    }
}