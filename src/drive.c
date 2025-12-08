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
 * FILE: drive.h
 * CONTENTS: implementation for all functions for PWM motor drive
 */

#include <drive.h>

#include <constants.h>
#include <state.h>
#include <sam.h>

void drive_init()
{
    // Enable clock for PIOC
    PMC_PCER1 = (1 << 13);


    // Configure IN1 (PIOC23) and IN2 (PIOC24) as outputs ---
    PIOC_OER = PIOC_OER_P23 | PIOC_OER_P24; // Set P23 and P24 as outputs
    PIOC_SODR = PIOC_SODR_P23 | PIOC_SODR_P24; // Set both pins high initially (brake)


    //  Configure ENA (PIOC25) for PWM output ---
    // Disable PIO control for pin 25 and select Peripheral B (TIOA8)
    PIOC_PDR = PIOC_PDR_P25;
    PIOC_ABSR |= PIOC_ABSR_P25;

    // Enable clock for Timer Counter 2 (TC2)
    PMC_PCER1 = (1 << (33 % 32));

    // Configure TC2 Channel 2 for waveform mode (PWM)
     TC2_CCR0 = TC2_CCR0_CLKDIS;
    TC2_CMR0 = TC2_CMR2_TCCLKS_TIMER_CLOCK1| TC2_CMR2_WAVE | TC2_CMR2_WAVSEL_UP_RC | TC2_CMR2_ACPA_CLEAR | TC2_CMR2_ACPC_SET;

    // Set PWM frequency (e.g., to ~1kHz from 84MHz master clock with 2 prescaler)
    uint32_t pmw = 100; // 100hz
     uint32_t mck = 84000000 / 2;
   
    TC2_RC0 = MCK2/pmw;
    TC2_RA0 = MCK2/pmw/2;    // Set duty cycle to 0 initially

    // Enable the timer clock and start the counter
    TC2_CCR0 = TC2_CCR2_CLKEN | TC2_CCR2_SWTRG;

    PIOC_PER = PIOC_PER_P25;
    PIOC_OER = PIOC_PER_P25;
    PIOC_CODR = PIOC_PER_P25;

}
void drive_loop()
{
    if (state.motion == MOTION_STATE_ON)
    {
 
     PIOC_PDR = PIOC_PDR_P25;

    }
    else
    {
       PIOC_PER = PIOC_PER_P25;
        PIOC_CODR = PIOC_CODR_P23 | PIOC_CODR_P24;  // IN1 = 0, IN2 = 0
    }

     /* 2) Direction + vitesse depuis value.goal (-100..100) */
    {
        int speed = value.motion;             // consigne en %
        if (speed > 100)  speed = 100;
        if (speed < -100) speed = -100;

        // Direction: avant (IN1=0, IN2=1) / arrière (IN1=1, IN2=0) / stop (0,0)
        if (speed > 0) {
            PIOC_CODR = PIOC_CODR_P23;
            PIOC_SODR = PIOC_SODR_P24;
        } else if (speed < 0) {
            PIOC_SODR = PIOC_SODR_P23;
            PIOC_CODR = PIOC_CODR_P24;
        } else {
            PIOC_CODR = PIOC_CODR_P23 | PIOC_CODR_P24;
        }

        // Duty cycle: |speed| % de RC
        {
            unsigned int rc = TC2_RC0 ? TC2_RC0 : 1;   // éviter div/0
            unsigned int duty = (unsigned int)(( (speed < 0 ? -speed : speed) * rc) / 100u);
            TC2_RA0 = duty;
        }
    }
    // TODO

    if (!(PIOC_ODSR & PIOC_PDSR_P23) && (PIOC_ODSR & PIOC_PDSR_P24))
    {
        value.motion =  100. * TC2_RA0 / TC2_RC0;
    }
    else if ((PIOC_ODSR & PIOC_ODSR_P23) && !(PIOC_ODSR & PIOC_PDSR_P24))
    {
        value.motion = -100. * TC2_RA0 / TC2_RC0;
    }
    else
    {
        value.motion = 0;
    }
}