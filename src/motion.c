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

#define TARGET_DISTANCE_CM 15  // 15cm target distance
#define MIN_DISTANCE_CM 10     // 10cm minimum distance (stop)
#define SPEED_MAX 60           // Maximum speed (0-100)

void motion_loop(void)
{
    // static struct Sample last_sample;
    if (value.sonic.new)
    {
        // TODO
        // last_sample = value.sonic;
        value.sonic.new = false;  // distance consommée

        int distance_mm = value.sonic.distance;
        float distance_cm = distance_mm / 10.0f;  // Convert mm to cm
        
        int command = 0;
        
        if (distance_cm > TARGET_DISTANCE_CM) {
            // Far away - full speed
            command = SPEED_MAX;
        } 
        else if (distance_cm > MIN_DISTANCE_CM) {
            // In deceleration zone - scale speed based on distance
            float range = TARGET_DISTANCE_CM - MIN_DISTANCE_CM;
            float position_in_range = (distance_cm - MIN_DISTANCE_CM) / range;
            command = (int)(SPEED_MAX * position_in_range);
            
            // Ensure minimum speed to keep moving
            if (command < 20) command = 20;
        }
        // else (distance_cm <= MIN_DISTANCE_CM) - command remains 0

        value.goal = command;  // commande moteur
    }
}
