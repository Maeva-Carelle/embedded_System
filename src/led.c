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
 * FILE: led.c
 * CONTENTS: Source for Due Onboard LED control
 */

#include <led.h>

#include <stdbool.h>
#include <state.h>
#include <sam.h>

// BUILTIN-LED on Arduino Due Board on PIO Port B Bit 27
#define DUE_LED_BUILTIN 0x08000000
#define BUTTON_1 (1<<0)//auf PIOD0
#define BUTTON_2 (1<<1)
#define BUTTON_3 (1<<2)

// return state of LED
static bool led_get(void)
{
    // TODO
    return false;
}

// turn on/off LED
static void led_set(bool led_on)
{
    if(led_on){
    PIOB_SODR=DUE_LED_BUILTIN;//met le bit 27 a 1 cest a dire allumer
    }else{
        PIOB_CODR=DUE_LED_BUILTIN;
    }
    // TODO
}

// toogle LED
static void led_toggle(void)
{
    led_set(!led_get());
}

// LED is toggling after a number of calls
static void led_blinking(void)
{
    static unsigned int last_update = 0;
    if (value.clock.time - last_update >= 500)
    {
        led_toggle();
        last_update = value.clock.time;
    }
}
static uint8_t read_button(void)//liest die gedruckte taste aus 
{
    uint32_t eingabe=PIOD_PDSR;//liest aktuellen zustand
    uint32_t drucken=0;
    if(!(eingabe & BUTTON_1)){
        drucken=1;
        state.led=LED_STATE_OFF;
    }
    else if(!(eingabe & BUTTON_2)){
        drucken=2;
        state.led=LED_STATE_ON;
    }

    else if(!(eingabe & BUTTON_3)){
        drucken=3;
        state.led=LED_STATE_BLINKING;
    }

    return drucken;
}

// initial config for using LED
void led_init(void)
{
   //AUFGABE 1
  /* 
   PIOB_PER=DUE_LED_BUILTIN;
   PIOB_OER=DUE_LED_BUILTIN;
   PIOB_CODR=DUE_LED_BUILTIN;
   */
//aktiviert takt im PMC 
   //PMC_PCER0=(1<<12);//aktiviert PIOB
   PMC_PCER0=(1<<14);
   //PMC_PCER0=(PMC_PCER0_PID14);

   PIOB_PER=DUE_LED_BUILTIN;
   PIOB_OER=DUE_LED_BUILTIN;
   
   /*
   
   //konfiguration der led auf pb27
   PIOB_PER=lu<27;//pio steuerung für pb27 aktivieren 
   PIOB_OER=lu<27;//konfiguriert als ausgang
   PIOB_SODR=lu<27;//setzt pb27 auf hight 

   //konfiguation der tasten
   PIOD_PER=ob111;
   PIOD_ODR=ob111;//konfiguriret pb0-pb2 als eingänge
   int x=PIOD_PDSR;//liest den aktuellen status der eingänge
   int y=0;
*/
   
    // TODO
}

// loop for LED control - blinking when EDA code is running
void led_loop(void)
{
    uint8_t drucken=read_button();

    

    switch (state.led)
    {
    case LED_STATE_OFF:
        led_set(false);
        break;
    case LED_STATE_ON:
        led_set(true);
        break;
    case LED_STATE_BLINKING:
        led_blinking();
        break;
    case LED_STATE_INVALID:
        __builtin_unreachable();
    }
    value.led = led_get();
}