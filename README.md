# TI-RSLK MAX Labs for Adv. Microprocessor-Based System Design 
Hi! Check out the code for some of the labs we have done with the robot kit. By chance if you have the same one, feel free to flash the code to your own device to see 
how it runs!


## Labs
Written for the MSP432P401R LaunchPad with TI's DriverLib (EEL 4742L, Spring 2026).

| File | What it does |
|---|---|
| `lab1a.c`, `lab1b.c` | Blink and cycle the LaunchPad LEDs |
| `lab2.c` | Read the push buttons, timed with SysTick |
| `lab4.c` | Drive the motors with PWM and react to the bumper switches |
| `lab5.c` | Forward and reverse driving, with bumper interrupts |
| `lab7.c` | Read the line sensors and show the line position on the RGB LED |
| `lab8.c` | First version of line following (turning and lost mode were unfinished) |
| `lab9.c` | Measure wheel speed in RPM from the encoder and send it over UART |
| `lab10.c` | Final project: line following with bumper stops and lost-line recovery |

Labs 4, 5, 7, 8, 9 and 10 were done with my lab partner, Ashley Dennis.

`lab9.c` also needs the course's `HALUART432` UART helper files, which are not included here.
