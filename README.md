# Sensor Lie Detector

**[▶ Try the live simulation](https://wokwi.com/projects/484809810350561281)**

ESP32 firmware that checks whether a sensor reading can be trusted before using it.

## Why I built this

I am learning embedded firmware. This is a basic project, and that is the point: I wanted to understand the fundamentals by building something and testing it, not just reading about it.

The question behind it: **what happens if a sensor gives the wrong value and the code believes it?**

## What it does

A potentiometer acts as the sensor. A push button injects faults so I can check how the firmware reacts.

| Mode | What it imitates |
|---|---|
| normal | A healthy sensor |
| stuck | A frozen sensor repeating one value |
| spike | An occasional false jump |
| noise | A loose or disturbed signal |
| rail | A reading stuck at the limit |

| LED | State | Meaning |
|---|---|---|
| Green | Healthy | Reading is trusted |
| Yellow | Suspect | Something looks wrong, last good value is kept |
| Red | Failed | A safe default value (2048) is used |

## How it works

1. Read the sensor every 100 ms without using `delay()`.
2. Store the last 20 readings in a ring buffer.
3. Check for rail, spike, stuck and noisy behaviour.
4. Keep a score: bad readings add 2, good readings remove 1, so one glitch does not mean failure.
5. A watchdog resets the board if the code stops responding.

## Wiring

| Part | ESP32 pin |
|---|---|
| Potentiometer VCC, GND, SIG | 3V3, GND, GPIO34 |
| Green, yellow, red LEDs (each with 220 ohm) | GPIO25, GPIO26, GPIO27 |
| Push button | GPIO14 and GND |

## How to try it

1. Open the simulation and press play.
2. Keep the knob near the middle and wait for green.
3. Press the button to move to the next fault.
4. Type `h` in the serial monitor and press Enter to freeze the code and test the watchdog.
   <img width="508" height="517" alt="{BF35B89E-BCE6-4336-9D19-A94B5FCA8905}" src="https://github.com/user-attachments/assets/42f5919c-7c96-46c7-b759-cf41d485f7e7" />
   <img width="485" height="505" alt="{1719FD7A-AF5D-43FE-8A65-2641A409574E}" src="https://github.com/user-attachments/assets/a49acbae-73df-48d7-b2cf-e7b2fe74d348" />
   <img width="494" height="515" alt="{6886E380-7FB1-452C-B8BF-33F5A9EEF458}" src="https://github.com/user-attachments/assets/6f7cc4ee-d301-4c0f-8082-710420abfb09" />



## What I am learning

- ADC readings and GPIO control
- Non-blocking timing with `millis()`
- Button debouncing
- Ring buffers
- State-based design
- Fault detection and safe fallback
- Watchdog timers

## Limitations

- Simulated only, not yet tested on real hardware
- A real sensor that is perfectly steady could be wrongly reported as stuck
- Turning the knob very fast can look like a fault
