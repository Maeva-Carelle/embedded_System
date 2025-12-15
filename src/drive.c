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
     //uint32_t mck = 84000000 / 2;
   
    TC2_RC0 = MCK2/pmw;
    TC2_RA0 = MCK2/pmw /2;    // Set duty cycle to 0 initially

    // Enable the timer clock and start the counter
    TC2_CCR0 = TC2_CCR2_CLKEN | TC2_CCR2_SWTRG;

    PIOC_PER = PIOC_PER_P25;
    PIOC_OER = PIOC_PER_P25;
    PIOC_CODR = PIOC_PER_P25;

}
void drive_loop()
{
     if (state.motion != MOTION_STATE_ON)
    {
        PIOC_PER = PIOC_PER_P25;
        PIOC_CODR = PIOC_CODR_P23 | PIOC_CODR_P24;

    }
    else{

        PIOC_PDR = PIOC_PDR_P25;
    }

    float cmd= value.motion;
 if (cmd> 0)
    {
        PIOC_CODR = PIOC_CODR_P23;
        PIOC_SODR = PIOC_SODR_P24;
    }
    else if (cmd< 0)
    {
        PIOC_SODR = PIOC_SODR_P23;
        PIOC_CODR = PIOC_CODR_P24;
        cmd = -cmd;  // vitesse positive après inversion direction
    }
    else
    {
        PIOC_CODR = PIOC_CODR_P23 | PIOC_CODR_P24;
        TC2_RA0 = 0;
        //value.motion = 0;
        return;
    }

    // 2)  PWM (vitesse réelle)
    float duty = (cmd/ 100.0f) * (float)TC2_RC0;
    TC2_RA0 = (unsigned int)duty;
/*
    double motion = 100. * TC2_RA0 / TC2_RC0;
    if (!(PIOC_ODSR & PIOC_PDSR_P23) && (PIOC_ODSR & PIOC_PDSR_P24))
    {
        value.motion = motion;
    }
    else if ((PIOC_ODSR & PIOC_ODSR_P23) && !(PIOC_ODSR & PIOC_PDSR_P24))
    {
        value.motion = -motion;
    }
    else
    {
        value.motion = 0;
    }
*/
}
