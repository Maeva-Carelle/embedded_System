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

#define DIST_TARGET 150
#define TOLERANCE 20
#define SPEED_MAX 60

void motion_loop(void)
{
    if (value.sonic.new)
    {
        value.sonic.new = false;  // Mark as processed
        
        // Ensure distance is within reasonable bounds (0-1000mm)
        int distance = value.sonic.distance;
        if (distance > 1000) distance = 1000;
        if (distance < 0) distance = 0;
        
        // Calculate error from target distance
        int error = distance - DIST_TARGET;
        
        // Calculate proportional control with deadband
        int command = 0;
        
        // Only apply control if outside tolerance
        if (abs(error) > TOLERANCE) {
            // Calculate proportional gain (scaled to use full speed at max error)
            // Max error is when distance is 0 or 1000mm (whichever is further from target)
            int max_error = (DIST_TARGET > 500) ? DIST_TARGET : (1000 - DIST_TARGET);
            float kp = (float)SPEED_MAX / max_error;
            
            // Calculate proportional control
            command = (int)(-kp * error); // Negative sign because if distance > target, we want negative speed
            
            // Apply speed limits
            if (command > SPEED_MAX) command = SPEED_MAX;
            if (command < -SPEED_MAX) command = -SPEED_MAX;
            
            // Add minimum speed threshold to overcome friction
            if (command > 0 && command < 20) command = 20;
            if (command < 0 && command > -20) command = -20;
        }
        
        // Update goal with bounds checking
        if (command > 100) command = 100;
        if (command < -100) command = -100;
        value.goal = command;
    }
}
