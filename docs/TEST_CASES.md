# Functional test cases and results

The following functional results were reported by the project team after testing the integrated prototype. Timing values are firmware settings, not independent instrument measurements.

| ID | Test | Expected behavior | Result |
|---|---|---|---|
| A01 | Valid normal PIN + # | Access granted, green feedback, unlock | Pass |
| A02 | Incorrect four-digit PIN | Access denied, red feedback, failed count increases | Pass |
| A03 | Three incorrect PINs | Repeating alarm and flashing red LED | Pass |
| A04 | Master PIN during alarm | Alarm clears and failed-attempt count resets | Pass |
| A05 | Clear or incomplete entry | Clear buffer or reject incomplete PIN | Pass |
| S01 | PIR motion | White RGB illumination when higher-priority feedback is inactive | Pass |
| S02 | Open and close reed switch | Door status follows switch | Pass |
| S03 | Door remains open 10 s | Repeating reminder; stops on closure | Pass |
| M01 | Servo lock/unlock command | Servo moves to the configured lock/unlock position | Pass |
| M02 | Valid PIN, no opening for 5 s | Automatic relock | Pass |
| M03 | Open after unlock, then close | Lock remains released during normal open-door operation; relocks after closure | Pass |

Functional results describe the tested operating sequence.
