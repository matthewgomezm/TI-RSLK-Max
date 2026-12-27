// Matt Gomez & Ashley Dennis
// lab 9
// 4/1/26

/* Standard Includes */
#include <ti/devices/msp432p4xx/driverlib/driverlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include "HALUART432.h"

// defines
#define BumperInputPins GPIO_PIN0|GPIO_PIN2|GPIO_PIN3|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7
#define PERIOD 500
#define DUTY 50
#define CLOCKDIVIDER TIMER_A_CLOCKSOURCE_DIVIDER_48
#define RIGHTCHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_3

// enums
typedef enum {motorOFF, motorForward} motorStates;
typedef enum {RED, YELLOW, GREEN, CYAN, BLUE, WHITE, DARK} RGB;

// global vars
Timer_A_PWMConfig timerPWMConfig;

volatile uint16_t firstCapture = 0;
volatile uint16_t capturePeriod = 0;
volatile uint16_t rightWheelRPM = 0;
volatile bool firstEdgeSeen = false;

motorStates rightMotorState;

// func prototypes
void config432IO(void);
void configRobotIO(void);
void configPWMTimer(uint16_t clockPeriod, uint16_t clockDivider, uint16_t duty, uint16_t channel);
void powerUpMode(void);
void RGBCheck(RGB state);
void motorMotion(void);
void TimerA3Capture_Init(void);
void printRPM(uint16_t rpm);

int main(void)
{
    MAP_WDT_A_holdTimer();

    config432IO();
    configRobotIO();
    UART_init();
    TimerA3Capture_Init();
    __enable_irq();

    // right wheel setup
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN0); // enable line
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5); // clockwise direction
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6); // low = motor off

    rightMotorState = motorOFF;

    powerUpMode();

    configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, RIGHTCHANNEL);
    Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    while(1)
    {
        // led1 toggles in test mode
        MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);

        // bmp0 high = not pressed
        if(MAP_GPIO_getInputPinValue(GPIO_PORT_P4, GPIO_PIN0) == GPIO_INPUT_PIN_LOW)
        {
            // bmp0 low = pressed
            RGBCheck(RED);
            rightMotorState = motorForward;
        }
        else
        {

            RGBCheck(DARK);
            rightMotorState = motorOFF;
        }

        motorMotion();
        printRPM(rightWheelRPM);

        __delay_cycles(1500000);
    }
}

void config432IO(void)
{
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);
}

void configRobotIO(void)
{
    // bumpers
    MAP_GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, BumperInputPins);

    // motor control pins
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN0 | GPIO_PIN2 | GPIO_PIN4 | GPIO_PIN5);
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN6 | GPIO_PIN7);

    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN0 | GPIO_PIN2 | GPIO_PIN4 | GPIO_PIN5);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6 | GPIO_PIN7);

    // pwm pin for right wheel
    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN6, GPIO_PRIMARY_MODULE_FUNCTION);
}

void configPWMTimer(uint16_t clockPeriod, uint16_t clockDivider, uint16_t duty, uint16_t channel)
{
    const uint32_t TIMER = TIMER_A0_BASE;
    uint16_t dutyCycle = duty * clockPeriod / 100;

    timerPWMConfig.clockSource = TIMER_A_CLOCKSOURCE_SMCLK;
    timerPWMConfig.clockSourceDivider = clockDivider;
    timerPWMConfig.timerPeriod = clockPeriod;
    timerPWMConfig.compareOutputMode = TIMER_A_OUTPUTMODE_TOGGLE_SET;
    timerPWMConfig.compareRegister = channel;
    timerPWMConfig.dutyCycle = dutyCycle;

    MAP_Timer_A_generatePWM(TIMER, &timerPWMConfig);
}

void powerUpMode(void)
{
    // led1 toggle once
    MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);

    // led2 white toggle once
    MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);

    // motors off
    rightMotorState = motorOFF;
    motorMotion();

    __delay_cycles(3000000);

    MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
    MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);
}

void RGBCheck(RGB state)
{
    switch(state)
    {
        case RED:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1 | GPIO_PIN2);
            break;

        case YELLOW:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
            break;

        case GREEN:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN1);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN2);
            break;

        case CYAN:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN1 | GPIO_PIN2);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
            break;

        case BLUE:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN2);
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1);
            break;

        case WHITE:
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);
            break;

        case DARK:
        default:
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0 | GPIO_PIN1 | GPIO_PIN2);
            break;
    }
}

void motorMotion(void)
{
    switch(rightMotorState)
    {
        case motorForward:
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);   // clockwise
            MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);  // wake motor
            break;

        case motorOFF:
        default:
            MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);   // sleep motor
            break;
    }
}

void TimerA3Capture_Init(void)
{
    // encoder input on p10.4
    P10->SEL0 |= BIT4;
    P10->SEL1 &= ~BIT4;
    P10->DIR &= ~BIT4;

    // stop timer a3
    TIMER_A3->CTL &= ~0x0030;

    // smclk, divider /1, stop mode
    TIMER_A3->CTL = 0x0200;

    // capture on rising edge, cci0a, sync, capture mode, interrupt enable
    TIMER_A3->CCTL[0] = 0x4910;

    // input divider /1
    TIMER_A3->EX0 &= ~0x0007;

    // nvic setup
    NVIC->IP[2] = (NVIC->IP[2] & 0xFFFFFF00) | 0x00000040;
    NVIC->ISER[0] = 0x00004000;

    // clear and start timer in continuous mode
    TIMER_A3->CTL |= 0x0024;
}

void TA3_0_IRQHandler(void)
{
    uint16_t currentCapture;

    // clear interrupt flag
    TIMER_A3->CCTL[0] &= ~0x0001;
 // capture + control register
    currentCapture = TIMER_A3->CCR[0];

    if(firstEdgeSeen == false)
    {
        firstCapture = currentCapture;
        firstEdgeSeen = true;
    }
    else  // if duty ^ , capture period decreses, rpm goes ^
    {
        capturePeriod = currentCapture - firstCapture;
        firstCapture = currentCapture;

        if(capturePeriod != 0)
        {
       // rpm for the right wheel
            rightWheelRPM = 500000 / capturePeriod;
        }
    }
}

void printRPM(uint16_t rpm)
{
    char buffer[64];
    sprintf(buffer, "right wheel rpm: %u\r\n", rpm);
    UART_transmitString(buffer);
}
