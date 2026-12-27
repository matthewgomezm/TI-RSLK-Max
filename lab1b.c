// Lab 1B Code
// Matthew Gomez Morales
// 1/20/26
// EEL 4742 - T 6:30pm - 9:15pm

#include "ti/devices/msp432p4xx/inc/msp.h"
#include <stdint.h>

int main(void) {
    WDT_A->CTL = WDT_A_CTL_PW |
                 WDT_A_CTL_HOLD;

    P1->DIR |= BIT0; //sets LED1 as output
    P1->OUT &= ~BIT0; //turns off LED1 because OUT and ~ make bit 0 an output driving 0v

    P2->DIR |= (BIT0 | BIT1 | BIT2); //set all 3 channels as outputs in port 2


    while (1)
    {
        P2->OUT &= ~(BIT0 | BIT1 | BIT2);
        P2->OUT |= BIT0;
        __delay_cycles(750000); //for 2Hz: 3Mhz * 0.25 = 750,000

        P2->OUT &= ~(BIT0 | BIT1 | BIT2);
        P2->OUT |= BIT1;
        __delay_cycles(750000);

        P2->OUT &= ~(BIT0 | BIT1 | BIT2);
        P2->OUT |= BIT2;
        __delay_cycles(750000);
    }
}
