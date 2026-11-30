# Firmware and integration

## Authentication

`Keypad_GetKey()` provides key events. The application accepts up to four digits in a five-byte null-terminated buffer; `*` clears and `#` submits. `strcmp()` checks the normal PIN or, during an active alarm, the master PIN. A valid normal PIN resets the attempt counter and requests unlock. Three incorrect complete normal PINs activate an alarm. The master PIN clears the alarm and resets the counter; it does not itself grant access. PIN contents are cleared after submission.

## Door controller

`Door_SetState()` coordinates `STATE_LOCKED` and `STATE_UNLOCKED` with the servo, OLED and UART. A closed door that has not been opened relocks after five seconds of unlock. After opening, a detected closure requests relock. The state function blocks lock requests when the debounced reed input indicates open. This is software state, not independent confirmation of locking-arm position.

## Timing and peripherals

| Setting | Configured value |
|---|---|
| System clock | 8 MHz HSI |
| TIM2 prescaler / ARR | 7 / 19999 |
| Servo period | 20 ms (50 Hz) |
| Lock / unlock pulse targets | 1500 / 900 us |
| TIM1 counter rate | 1 MHz; ARR updated per buzzer tone |
| Reed / PIR filter | 50 / 100 ms |
| PIR warm-up | 30 s |
| Motion LED hold | 10 s after last reported motion |
| Access LED feedback | 2 s |
| Alarm LED toggle interval | 300 ms |
| Door-open reminder | 10 s; 150 ms beep, nominal 2 s repeat |
