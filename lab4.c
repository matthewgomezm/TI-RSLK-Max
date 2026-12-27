// Ashley Dennis + Matthew Gomez Morales
// Lab 4
// 2/10/2026


/* DriverLib Includes */
#include <ti/devices/msp432p4xx/driverlib/driverlib.h>

/* Standard Includes */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>


// Defines
#define BumperInputPins GPIO_PIN0|GPIO_PIN2|GPIO_PIN3|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7
#define BumperLEDs GPIO_PIN0|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7

#define PERIOD 60000
#define DUTY 100 //Range 0 to 100
#define CLOCKDIVIDER TIMER_A_CLOCKSOURCE_DIVIDER_48

#define LEFTCHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_4
#define RIGHTCHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_3

typedef enum MOTORSTATE {OFF, ON, LEFT, RIGHT, SPIN, LEFT_REVERSE} MOTORSTATE;
typedef enum LEDMODE {LED_NONE, LED_BMP5, LED_BMP4, LED_BMP3, LED_BMP2, LED_BMP1, LED_BMP0} LEDMODE;
uint8_t lastLedMode = 255;

Timer_A_PWMConfig timerPWMConfig;

// Function Prototypes
void config432IO();
void configRobotIO();
void readBumperSwitches();
void configPWMTimer(uint16_t clockPeriod, uint16_t clockDivider, uint16_t duty, uint16_t channel);


MOTORSTATE motorState = OFF;
LEDMODE ledMode = LED_NONE;


int main(void)
{
    /* Stop Watchdog  */
    MAP_WDT_A_holdTimer();

    config432IO();
    configRobotIO();

    // Configure Left Motor Signals
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);

    // Configure Right Motor Signals
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P8, BumperLEDs); // setting bumper LEDs as outputs
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P8, BumperLEDs); // setting bumper LEDs as low

    configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, LEFTCHANNEL);
    configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, RIGHTCHANNEL);
    Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    while(1)
    {
        readBumperSwitches();

        switch(motorState)
        {
            case SPIN:
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);   // SleepL ON
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);   // SleepR ON
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);    // DIR_L LOW
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN5);   // DIR_R HIGH
                break;
            case LEFT_REVERSE:
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);   // SleepL ON
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);    // DIR_L LOW
                break;

            case LEFT:
                // LEFT motor ON, RIGHT motor OFF
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);   // DIR_R LOW
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);   // DIR_L forward
                break;

            case RIGHT:
                // RIGHT motor ON, LEFT motor OFF
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);  // SleepR ON
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);   // SleepL OFF
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN5);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);
                break;

            case ON:
                // BOTH motors ON
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
                MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);
                break;
            case OFF:
            default:
                // BOTH motors OFF
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);
                MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);
                break;
        }


        // reset LEDs when switching modes
        if(ledMode != lastLedMode)
        {
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
            lastLedMode = ledMode;
        }

        // LED patterns
        if(ledMode == LED_BMP5)
        {
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
        }
        else if(ledMode == LED_BMP4)
        {
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
        }
        else if(ledMode == LED_BMP3)
        {
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN2);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
        }
        else if(ledMode == LED_BMP2)
        {
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN2);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
        }
        else if(ledMode == LED_BMP1)
        {
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
        }
        //BMP0
        else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN0) == GPIO_INPUT_PIN_LOW){
            MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);

            motorState = RIGHT;
        }
        else
        {
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
        }

        __delay_cycles(1500000);
    }
}


void config432IO(){
    // Configure Output LEDs
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0); //LED1
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0); //Turn off LED1

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2); //LED2
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
}
void configRobotIO(){

    MAP_GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, BumperInputPins);

    // Enable
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN0); //Turn off EnableR

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN2); //Turn off EnableL

    // Direction
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN4);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4); //Turn off DirectionL

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN5);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5); //Turn off DirectionR

    // Sleep
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN6);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6); //Turn off SleepR

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN7);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7); //Turn off SleepL

    // PWM
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN6, GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN6); //Turn off PWMR

    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN7, GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN7); //Turn off PWML


}
void readBumperSwitches(){

    // if 5 and 0 are both pressed
    if((MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN7) == GPIO_INPUT_PIN_LOW) &&
           (MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN0) == GPIO_INPUT_PIN_LOW))
        {
            motorState = LEFT_REVERSE;
            ledMode = LED_BMP5;
        }

    //BMP5
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN7) == GPIO_INPUT_PIN_LOW){
        motorState = LEFT;
        ledMode = LED_BMP5;
    }

    //BMP4
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN6) == GPIO_INPUT_PIN_LOW){
        ledMode = LED_BMP4;
        motorState = OFF;
    }

    //BMP3
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN5) == GPIO_INPUT_PIN_LOW){
        ledMode = LED_BMP3;
        motorState = OFF;
        }

    //BMP2
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN3) == GPIO_INPUT_PIN_LOW){
        ledMode = LED_BMP2;
        motorState = SPIN;
        }

    //BMP1
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN2) == GPIO_INPUT_PIN_LOW){
        ledMode = LED_BMP1;
        motorState = OFF;
        }
    //BMP0
    else if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN0) == GPIO_INPUT_PIN_LOW){
        ledMode = LED_BMP0;
        motorState = RIGHT;

    }
    //default
        else{
        ledMode = LED_NONE;
        motorState = OFF;
        }
}

//
// Configure PWM Timer
//
void configPWMTimer(uint16_t clockPeriod, uint16_t clockDivider, uint16_t duty, uint16_t channel)
{
    const uint32_t TIMER = TIMER_A0_BASE;
    uint16_t dutyCycle = duty*clockPeriod/100;
    timerPWMConfig.clockSource = TIMER_A_CLOCKSOURCE_SMCLK;
    timerPWMConfig.clockSourceDivider = clockDivider;
    timerPWMConfig.timerPeriod = clockPeriod;
    timerPWMConfig.compareOutputMode = TIMER_A_OUTPUTMODE_TOGGLE_SET;
    timerPWMConfig.compareRegister = channel;
    timerPWMConfig.dutyCycle = dutyCycle;
    MAP_Timer_A_generatePWM(TIMER, &timerPWMConfig);
    MAP_Timer_A_stopTimer(TIMER);
}
