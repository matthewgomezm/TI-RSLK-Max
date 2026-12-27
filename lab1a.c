// Lab 1A Code
// Matthew Gomez Morales
// 1/20/26
// EEL 4742 - T 6:30pm - 9:15pm

#include "ti/devices/msp432p4xx/inc/msp.h"
#include <stdint.h>

int main(void) {
    WDT_A->CTL = WDT_A_CTL_PW |
                 WDT_A_CTL_HOLD;

    P1->DIR |= BIT0;  //set P1.0 as output
    P2->DIR |= BIT0;  //set P2.0 as output

    while (1)
    {
        P1->OUT ^= BIT0;     //toggle P1.0
        P2->OUT ^= BIT0;    //toggle P2.0
        __delay_cycles(1500000);
    }
}
