# Arduino-Powered Home Security System
**Platform:** Arduino Uno (ATmega328P) | **Language:** Bare-metal Embedded C | **Protocols:** GPIO, UART

## Overview
A dual-layer intrusion detection firmware system built on ATmega328P. Combines HC-SR04 ultrasonic ranging with a laser/LDR beam-break sensor. Uses hardware interrupt (INT0) for laser detection and polling for ultrasonic distance measurement. Intrusion events trigger a buzzer, LED alert, and structured UART log output.

## Hardware Required
| Component | Details |
|---|---|
| Microcontroller | Arduino Uno (ATmega328P) |
| Ultrasonic Sensor | HC-SR04 |
| Laser Module | 5V laser diode + 100Ω resistor |
| LDR | Light Dependent Resistor (beam receiver) |
| Buzzer | Active buzzer, 5V |

## Wiring
```
HC-SR04 TRIG  →  Arduino D9
HC-SR04 ECHO  →  Arduino D10
LDR output    →  Arduino D2  (INT0 interrupt pin)
Buzzer +      →  Arduino D8
Laser VCC     →  Arduino 5V (via 100Ω resistor)
```

## How It Works
1. **Laser Layer:** LDR connected to INT0 (D2). When beam breaks, FALLING edge triggers hardware ISR instantly — no polling delay
2. **Ultrasonic Layer:** HC-SR04 polled every 200ms. If object detected within 100cm threshold, alert fires
3. **Alert:** Buzzer + LED activate for 2 seconds, event logged to Serial Monitor with timestamp
4. **Auto-reset:** System returns to IDLE after alert duration, ready for next detection

## Serial Output Example
```
[SONAR] Distance: 245 cm
[SONAR] Distance: 187 cm
!!! INTRUSION DETECTED !!!
Source : LASER BEAM BROKEN
Time   : 4521 ms since boot
----------------------------
[INFO] Alert cleared. System back to IDLE.
```

## Key Technical Concepts Demonstrated
- Bare-metal AVR register manipulation (DDRD, PORTD, EICRA, EIMSK)
- External hardware interrupt (INT0) with ISR — falling edge trigger
- HC-SR04 ultrasonic ranging via timed pulse measurement
- Pull-up resistor configuration in firmware
- UART serial communication for real-time event logging
- Finite state machine (IDLE / ALERT_LASER / ALERT_ULTRASONIC)

## Author
Joshua Jose Pulickan  
B.Tech ECE, CHRIST University Bengaluru  
[linkedin.com/in/joshua-jose-74a7b6296](https://linkedin.com/in/joshua-jose-74a7b6296)
