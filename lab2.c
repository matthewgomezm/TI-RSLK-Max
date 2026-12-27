// Matthew Gomez Morales
// Lab 2
// EEL 4742L, Spring 2026
// Based on the Texas Instruments MSP432 GPIO example

/* --COPYRIGHT--,BSD
 * Copyright (c) 2017, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 * --/COPYRIGHT--*/

/* DriverLib Includes */
#include <ti/devices/msp432p4xx/driverlib/driverlib.h>

/* Standard Includes */
#include <stdint.h>
#include <stdbool.h>

void myTimeDelay (uint32_t);

int main(void)
{
    volatile uint32_t ii;
    uint8_t PBS1;
    uint8_t PBS2;

    /* Halting the Watchdog */
    MAP_WDT_A_holdTimer();

    /* Configuring P1.0 as output */
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0);
    // setting red led 2 as output
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN0);

    // setting output low on both leds
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);


    // setting both pushbuttons as inputs with PU resistors
    MAP_GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P1, GPIO_PIN1); // pbs 1
    MAP_GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P1, GPIO_PIN4); // pbs 2



    while (1)
    {
        // read in the current value of the pin for each
        PBS1 = MAP_GPIO_getInputPinValue(GPIO_PORT_P1, GPIO_PIN1);
        PBS2 = MAP_GPIO_getInputPinValue(GPIO_PORT_P1, GPIO_PIN4);

        // if the pin reads low, toggle
        if(PBS1 == GPIO_INPUT_PIN_LOW)
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
        else
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);

        if(PBS2 == GPIO_INPUT_PIN_LOW)
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN0);
        else
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);

        myTimeDelay(1500000); // replaced software loop with systick hardware timer
    }
}

// systick function
// the timer decrements each clock cycle
// when it reaches 0, BIT 16 will be 1 and the poll will indicate the delay is over

void myTimeDelay (uint32_t delay)
{
    const uint32_t COUNTFLAG = BIT(16);
    MAP_SysTick_setPeriod(delay); // sets counter value
    MAP_SysTick_enableModule(); // turns on the counter
    // polls countflag until it is one
    while((SysTick->CTRL & COUNTFLAG) == 0);
    MAP_SysTick_disableModule(); // turns off counter and returns
}


