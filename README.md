# STM32 Smart Door Security System

**CPE 187 — Embedded Systems | California State University, Sacramento**

A microcontroller-based door-security prototype combining keypad authentication, a motorized locking arm, door-position sensing, motion detection, and visual and audible feedback. Built in C using STM32CubeIDE and the STM32 Nucleo-F303K8 (ARM Cortex-M4).

## Features

- Four-digit PIN entry, clear and submit commands, and failed-attempt tracking.
- Three failed attempts trigger an alarm; a separate master PIN clears the alarm.
- PWM-controlled servo releases and engages the locking arm.
- Reed switch detects door position; firmware requests relocking after closure or a five-second unused unlock window.
- OLED displays access and door status; RGB LED and buzzer provide feedback.
- PIR activates white illumination, with a 10-second hold after motion stops being reported.
- A door-open reminder starts after 10 seconds; UART reports system events.

## System architecture

```mermaid
flowchart LR
    K[4x4 keypad] -->|GPIO scan| M[STM32 Nucleo-F303K8]
    R[Magnetic reed switch] -->|GPIO PA9| M
    P[PIR sensor] -->|GPIO PA10| M
    M -->|I2C1| O[SSD1306 OLED]
    M -->|GPIO| L[RGB LED]
    M -->|TIM2 CH1 PWM| S[Servo locking arm]
    M -->|TIM1 CH1 PWM| B[Buzzer]
    M -->|USART2 38400 baud| U[PC serial terminal]
    E[External servo supply] --> S
    E ---|Common ground| M
```

The servo supply and microcontroller share a ground reference. The servo actuates the locking arm rather than the door hinge.

## Firmware design

The main loop polls keypad and debounced sensor inputs, processes authentication, updates the two-state lock controller, and schedules status feedback with `HAL_GetTick()`. The firmware uses tick-based scheduling for timed feedback and relocking, with HAL peripheral calls for keypad scanning, display updates and diagnostic output.

| Interface | Implementation |
|---|---|
| GPIO | Matrix keypad, RGB LED, reed switch and PIR |
| I2C1 | SSD1306 display |
| TIM2 CH1 | 50 Hz servo PWM; 1500 and 900 microsecond configured pulse targets |
| TIM1 CH1 | Variable-frequency PWM buzzer |
| USART2 | 38400 baud diagnostic messages |
| SysTick | Timing for feedback, sensor filtering and relock |

See [hardware and pin map](docs/PIN_MAP.md), [firmware and integration notes](docs/FIRMWARE.md), and [test cases and results](docs/TEST_CASES.md).

## Team

Troy Sengmany, Marcus Perkins, Khalid Abid, and Daisy De Lara.

| Team member | Contributions |
|---|---|
| Troy Sengmany | Keypad authentication, PIN validation, failed-attempt tracking, master-code reset and system integration |
| Daisy De Lara | Servo motor and buzzer control |
| Khalid Abid | Magnetic reed switch and PIR motion sensing |
| Marcus Perkins | OLED display development and 3D printing of the physical prototype |

## Build and run

1. Install STM32CubeIDE with STM32F3 device support.
2. Clone or download this repository and import the project via **File → Import → General → Existing Projects into Workspace**.
3. Select the repository directory containing `.project` and the `.ioc` file.
4. Build the project, connect the Nucleo board via its ST-LINK USB connection, and flash the firmware.
5. Connect the peripherals according to the pin map and use a serial terminal at 38400 baud (8N1).
6. Verify servo movement with the horn disconnected from the latch before testing mechanical motion. With the latch attached, keep the door closed and the mechanism clear during power-up and reset.

Third-party ST and CMSIS files retain their included license notices.
