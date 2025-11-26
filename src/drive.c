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
    PMC_PCER0 = PMC_PCER0_PIOC;

    // --- Configure ENA (PIOC25) for PWM output ---
    // Disable PIO control for pin 25 and select Peripheral B (TIOA8)
    PIOC_PDR = PIOC_PDR_P25;
    PIOC_ABSR |= PIOC_ABSR_P25;

    // Enable clock for Timer Counter 2 (TC2)
    PMC_PCER0 = PMC_PCER0_TC8;

    // Configure TC2 Channel 2 for waveform mode (PWM)
    TC2_CMR2 = TC_CMR_WAVE | TC_CMR_WAVSEL_UP_RC | TC_CMR_ACPA_SET | TC_CMR_ACPC_CLEAR;

    // Set PWM frequency (e.g., to ~1kHz from 84MHz master clock with /32 prescaler)
    // F_pwm = F_mck / (prescaler * RC)
    // 1000 = 84,000,000 / (32 * RC) => RC = 2625
    TC2_CMR2 |= TC_CMR_TCCLKS_TIMER_CLOCK3; // MCLK/32
    TC2_RC2 = 2625; // Set period
    TC2_RA2 = 0;    // Set duty cycle to 0 initially

    // Enable the timer clock and start the counter
    TC2_CCR2 = TC_CCR_CLKEN | TC_CCR_SWTRG;

    // --- Configure IN1 (PIOC23) and IN2 (PIOC24) as outputs ---
    PIOC_OER = PIOC_OER_P23 | PIOC_OER_P24; // Set P23 and P24 as outputs
    PIOC_SODR = PIOC_SODR_P23 | PIOC_SODR_P24; // Set both pins high initially (brake)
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
