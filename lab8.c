// Matthew Gomez + Ashley Dennis
// lab 8

// 3/24/2026

#include <ti/devices/msp432p4xx/driverlib/driverlib.h>
#include <stdint.h>
#include <stdbool.h>

// defines
#define BumperInputPins GPIO_PIN0|GPIO_PIN2|GPIO_PIN3|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7
#define Port7 GPIO_PIN0|GPIO_PIN1|GPIO_PIN2|GPIO_PIN3|GPIO_PIN4|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7
#define PERIOD 1000
#define DUTY 14
#define Increment 18
#define Decrement 14
#define CLOCKDIVIDER TIMER_A_CLOCKSOURCE_DIVIDER_48
#define LEFTCHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_4
#define RIGHTCHANNEL TIMER_A_CAPTURECOMPARE_REGISTER_3

// enums
typedef enum {motorOFF,motorForward,motorReverse,standby} motorStates;
typedef enum {RED, YELLOW, GREEN, CYAN, BLUE, WHITE, DARK} RGB;
typedef enum {POWERUP, STANDBY, TRACKING, LOST} LED1STATUS;

// global vars
LED1STATUS LED1;
motorStates leftMotorState, rightMotorState;
Timer_A_PWMConfig timerPWMConfig;

uint8_t sen[8] = {};
uint8_t rCount = 0, lCount = 0;

// function prototypes
void config432IO(void);
void configRobotIO(void);
void motorControl(motorStates leftMotorState, motorStates rightMotorState);
void configPWMTimer(uint16_t clockPeriod, uint16_t clockDivider, uint16_t duty, uint16_t channel);

void RGBCheck(RGB state);
void led1Mode(LED1STATUS LED1);
void readSensors(void);
void sensorsCount(void);
void lineFollow(void);

int main(void)
{
    MAP_WDT_A_holdTimer();

    config432IO();
    configRobotIO();

    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);

    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);

    leftMotorState = standby;
    rightMotorState = standby;

    led1Mode(POWERUP);

    configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, LEFTCHANNEL);
    configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, RIGHTCHANNEL);

    Timer_A_startCounter(TIMER_A0_BASE, TIMER_A_UP_MODE);

    LED1 = TRACKING;

    while(1)
    {

        readSensors();
        sensorsCount();
        lineFollow();
        led1Mode(LED1);
        __delay_cycles(30000);
    }
}

// launchpad leds.
void config432IO(void)
{
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P1, GPIO_PIN0);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
}

// bumpers, motor pins, pwm pins, and other robot outputs.
void configRobotIO(void)
{
    MAP_GPIO_setAsInputPinWithPullUpResistor(GPIO_PORT_P4, BumperInputPins);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P8, GPIO_PIN0|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P8, GPIO_PIN0|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN0|GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN0|GPIO_PIN2);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN4|GPIO_PIN5);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4|GPIO_PIN5);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P3, GPIO_PIN6|GPIO_PIN7);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6|GPIO_PIN7);

    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN6, GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN6);

    MAP_GPIO_setAsPeripheralModuleFunctionOutputPin(GPIO_PORT_P2, GPIO_PIN7, GPIO_PRIMARY_MODULE_FUNCTION);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN7);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P5, GPIO_PIN3);
    MAP_GPIO_setAsOutputPin(GPIO_PORT_P9, GPIO_PIN2);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN3);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P9, GPIO_PIN2);
}

// tells each motor what to do.
//it can stop a motor, move it forward, or move it backward.
void motorControl(motorStates leftMotorState, motorStates rightMotorState)
{
    switch(leftMotorState)
    {
        case motorOFF:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
          break;
        case motorForward:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN4);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
          break;
        case motorReverse:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN4);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN7);
          break;
        case standby:
        default:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN7);
          break;
    }

    switch(rightMotorState)
    {
        case motorOFF:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
          break;
        case motorForward:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN5);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);
          break;
        case motorReverse:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN5);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P3, GPIO_PIN6);
          break;
        case standby:
        default:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P3, GPIO_PIN6);
          break;
    }
}

// controls how much power goes to the wheel
// so the wheel can spin at different speeds.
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

// this function changes the rgb led color.
void RGBCheck(RGB state)
{
    switch(state)
    {
        case RED:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN1|GPIO_PIN2);
          break;
        case YELLOW:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN2);
          break;
        case GREEN:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN1);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN2);
          break;
        case CYAN:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN1|GPIO_PIN2);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0);
          break;
        case BLUE:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN2);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1);
          break;
        case WHITE:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
          break;
        case DARK:
        default:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
          break;
    }
}

// this function controls the led behavior for each robot mode.
void led1Mode(LED1STATUS LED1)
{
    switch (LED1)
    {
        case POWERUP:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P8, GPIO_PIN0|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7);
          __delay_cycles(3000000);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P2, GPIO_PIN0|GPIO_PIN1|GPIO_PIN2);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P8, GPIO_PIN0|GPIO_PIN5|GPIO_PIN6|GPIO_PIN7);
          break;

        case STANDBY:
          MAP_GPIO_toggleOutputOnPin(GPIO_PORT_P1, GPIO_PIN0);
          motorControl(motorOFF, motorOFF);
          __delay_cycles(1500000);
          break;

        case TRACKING:
          MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P1, GPIO_PIN0);
          break;

        case LOST:
          MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P1, GPIO_PIN0);
          motorControl(motorOFF, motorOFF);
          break;
    }
}

// this function reads the line sensors.
void readSensors(void)
{

    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P5, GPIO_PIN3);
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P9, GPIO_PIN2);

    MAP_GPIO_setAsOutputPin(GPIO_PORT_P7, Port7);
    MAP_GPIO_setOutputHighOnPin(GPIO_PORT_P7, Port7);

    __delay_cycles(30);

    MAP_GPIO_setAsInputPin(GPIO_PORT_P7, Port7);

    __delay_cycles(2250);

    sen[0] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN0) == 0);
    sen[1] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN1) == 0);
    sen[2] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN2) == 0);
    sen[3] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN3) == 0);
    sen[4] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN4) == 0);
    sen[5] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN5) == 0);
    sen[6] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN6) == 0);
    sen[7] = (MAP_GPIO_getInputPinValue(GPIO_PORT_P7, GPIO_PIN7) == 0);

    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P5, GPIO_PIN3);
    MAP_GPIO_setOutputLowOnPin(GPIO_PORT_P9, GPIO_PIN2);
}

// this function adds up how many right sensors and left sensors
// are seeing the line, so the robot knows which side it is drifting toward.
void sensorsCount(void)
{
    rCount = sen[0] + sen[1] + sen[2] + sen[3];
    lCount = sen[4] + sen[5] + sen[6] + sen[7];
}

// looks at the sensor counts and decides whether to go straight,
// turn left, turn right, or stop because the line is lost.

void lineFollow(void)
{
    if(rCount == 0 && lCount == 0)
    {
        RGBCheck(WHITE);
        LED1 = LOST;
        motorControl(motorOFF, motorOFF);
    }
    else
    {
        LED1 = TRACKING;

        if(rCount == lCount)
        {
            RGBCheck(GREEN);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, LEFTCHANNEL);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY, RIGHTCHANNEL);
            motorControl(motorForward, motorForward);
        }
        else if(rCount >= 1 && lCount == 0)
        {
            RGBCheck(BLUE);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY + Increment, LEFTCHANNEL);
            configPWMTimer(PERIOD, CLOCKDIVIDER, 0, RIGHTCHANNEL);
            motorControl(motorForward, motorForward);
        }
        else if(rCount > lCount)
        {
            RGBCheck(CYAN);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY + Increment, LEFTCHANNEL);
            configPWMTimer(PERIOD, CLOCKDIVIDER, 2, RIGHTCHANNEL);
            motorControl(motorForward, motorForward);
        }
        else if(rCount == 0 && lCount >= 1)
        {
            RGBCheck(RED);

            configPWMTimer(PERIOD, CLOCKDIVIDER, 0, LEFTCHANNEL);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY + Increment, RIGHTCHANNEL);
            motorControl(motorForward, motorForward);
        }
        else if(rCount < lCount)
        {
            RGBCheck(YELLOW);
            configPWMTimer(PERIOD, CLOCKDIVIDER, 2, LEFTCHANNEL);
            configPWMTimer(PERIOD, CLOCKDIVIDER, DUTY + Increment, RIGHTCHANNEL);
            motorControl(motorForward, motorForward);
        }
    }
}
