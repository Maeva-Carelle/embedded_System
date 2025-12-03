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
    // static struct Sample last_sample;
    if (value.sonic.new)
    {
        // TODO
        // last_sample = value.sonic;
         value.sonic.new = false;  // distance consommée

        int distance = value.sonic.distance; // en mm
        int error = DIST_TARGET - distance;

        int command = 0;

        // Si trop loin → avancer (positive)
        if (error > TOLERANCE)
            command = SPEED_MAX;
        // Si trop proche → reculer (negative)
        else if (error < -TOLERANCE)
            command = -SPEED_MAX;
        // Si dans la zone → stop
        else
            command = 0;

        value.goal = command;  // commande moteur
    }
}
