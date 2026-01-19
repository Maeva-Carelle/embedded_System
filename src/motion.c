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



#define TOLERANCE 20
#define SPEED_MAX 100
#define SPEED_MIN -100

static float integral = 0.0f;
static struct Sample last_sample = {0,0,false};


void motion_loop(void)
{
    if (!value.sonic.new)
        return;

    value.sonic.new = false;

    float distance = value.sonic.distance;   // mm
    float setpoint = value.goal;             // mm
    float error = distance - setpoint;

    float dt = (float)((int)value.sonic.time - (int)last_sample.time);
    if (dt <= 0) dt = 1;

    // --- PID ---
    float P = KP * error;

    integral += error * dt;
    float I = KI * integral;

float prev_error= (float)last_sample.distance - setpoint;


    //float derivative = (error - (last_sample.distance - value.goal)) / dt;
    float D = KD * (error-prev_error) / dt;

    float control = P + I + D;
    if (control > SPEED_MAX) control = SPEED_MAX;
    if (control < SPEED_MIN) control = SPEED_MIN;

    if (error < TOLERANCE && error > -TOLERANCE)
        control = 0;

    value.motion = control;
    last_sample = value.sonic;
}