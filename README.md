# PONG for STM32F429I-DISC1

Two-player PONG game for the STM32F429I-DISC1 board, written in C in STM32CubeIDE with the HAL and BSP libraries.

## Features

- First player to 11 points wins, the game counts won series
- Three maps: Classic, Tennis, Space
- Nine power-ups: bigger paddle, shield, faster paddle, faster ball, slower ball, ghost ball, inverted controls, smaller paddle and frozen paddle for the opponent
- Double buffering with two LTDC layers in SDRAM
- Non-blocking music and sound effects on a buzzer driven by TIM3 PWM
- Joysticks read through ADC1 configured directly on registers

## Hardware

- STM32F429I-DISC1
- Two analog joysticks on PC1 (ADC channel 11) and PC2 (ADC channel 12)
- Buzzer on TIM3 channel 1
- USER button (PA0): start and confirm

## Music

The menu melody is Korobeiniki, a 19th-century Russian folk song (public domain).