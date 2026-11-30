# Hardware and pin map

Source: integrated `CPE187_Project_SmartDoor.ioc`, `Core/Src/tim.c`, `gpio.c`, `keypad.c`, `usart.c` and `main.c`.

| Peripheral | STM32 MCU pin(s) | Interface / setting |
|---|---|---|
| Keypad rows R1–R4 | PA12, PA11, PB5, PB4 | Open-drain GPIO outputs |
| Keypad columns C1–C4 | PA1, PA3, PA4, PA7 | GPIO inputs with pull-ups |
| Reed switch | PA9 | GPIO input with pull-up; high = open |
| PIR | PA10 | GPIO input |
| RGB LED | PB0 red, PB1 green, PB3 blue | Active-high GPIO, common cathode |
| SSD1306 OLED | PB6 SCL, PB7 SDA | I2C1 |
| Servo signal | PA0 | TIM2 CH1, AF1, 50 Hz |
| Buzzer | PA8 | TIM1 CH1, AF6, PWM |
| UART TX/RX | PA2 / PA15 | USART2, 38400 baud |

Use suitable LED current-limiting resistors. Follow each sensor module's voltage ratings; the STM32 uses 3.3 V logic. The external servo supply must meet the servo voltage/current requirements and share ground with STM32. Do not tie external supply positive voltage to an MCU GPIO. The table lists MCU pin names, not assumed Nucleo header positions; verify the physical header mapping and wiring before powering the prototype.
