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
 * FILE: motion.c
 * CONTENTS: implementation for all functions of motion module
 */

#include <constants.h>
#include <motion.h>
#include <state.h>
#include <sam.h>
#include <math.h>

#define MIN_SPEED 0.1
#define MAX_SPEED 1.0

void set_speed(float speed)
{  
    
        PIOC_PER = PIOC_PER_P25;
        bool forward = speed > 0;
        bool stop = speed == 0;

        if (stop)
        {   
            PIOC->CODR = PIOC_CODR_P23 | PIOC_CODR_P24;
            return;
        }

        if (forward)
        {
            PIOC->CODR = PIOC_CODR_P23;
            PIOC->SODR = PIOC_SODR_P24;
        }
        else
        {
            PIOC->SODR = PIOC_SODR_P23;
            PIOC->CODR = PIOC_CODR_P24;
            speed = speed * (-1.0f);
        }
        TC2_RA0 = TC2_RC0 * speed;

    if (state.motion == MOTION_STATE_ON)
    {
        PIOC_PDR = PIOC_PDR_P25;
    }
    
}

static struct Sample last_sample;

void motion_loop(void)
{
    
    if (value.sonic.new)
    {
        float p = (float) ((int)value.sonic.distance - (int)value.goal);
        float dt = (float) ((int)value.sonic.time - (int)last_sample.time);
        float d = (p - ((float)last_sample.distance - (float)value.goal)) / dt;
        value.debug.i = dt;

        value.debug.p = p;
        value.debug.d = d;

        float speed = 0;

        float control = KP * p + KD * d;
        value.debug.pid = control;

        if (control > MAX_SPEED)
            control = MAX_SPEED;
        if (control < -MAX_SPEED)
            control = -MAX_SPEED;
        if ((control < 0 ? -control : control) < MIN_SPEED)
        {
            speed = 0;
        }
        else
        {
            speed = control;
        }
        value.debug.i = speed;
        //speed = -speed;
        value.sonic.new = false;
        last_sample = value.sonic;
        set_speed(speed);
    }
}