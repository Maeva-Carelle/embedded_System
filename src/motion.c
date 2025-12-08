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


#define TOLERANCE 20
#define SPEED_MAX 100
#define SPEED_MIN -100

static float integral = 0.0f;
static struct Sample last_sample;

void motion_loop(void)
{
    // static struct Sample last_sample;
    if (value.sonic.new)
    {
        // TODO
        // last_sample = value.sonic;
        value.sonic.new = false;  // distance consommée

        float distance = value.sonic.distance; // en mm
        float error = value.goal - distance;

        float P = KP * error;

        float dt = (float) ((int)value.sonic.time - (int)last_sample.time);
        
        if(dt < 0){
            dt = 1;
        }

        integral += error * dt;
        float I = KI * integral;

        float d = (error - ((float)last_sample.distance - (float)value.goal)) / dt;
        float D  = KD * d;

        float control = P + I + D;




        // Si trop loin → avancer (positive)
        if (control > SPEED_MAX)
            control = SPEED_MAX;
        // Si trop proche → reculer (negative)
        else if (control < SPEED_MIN)
            control = -SPEED_MIN;
        // Si dans la zone → stop


        if(error < TOLERANCE && error > -TOLERANCE){
            control= 0;
        }

        last_sample = value.sonic;

        value.motion = control;

    }
}