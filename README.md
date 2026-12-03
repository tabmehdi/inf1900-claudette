<div align="center">

# Claudette: an autonomous line-following robot

First-year project, INF1900, Polytechnique Montréal, Fall 2026

![C++14](https://img.shields.io/badge/C%2B%2B-14-00599C?logo=cplusplus&logoColor=white)
![AVR](https://img.shields.io/badge/MCU-ATmega324PA%20%40%208%20MHz-red)
![avr-gcc](https://img.shields.io/badge/toolchain-avr--gcc%20%7C%20avrdude-informational)

<img src="docs/images/support.png" alt="Front of the robot with the Maker Line sensor and the Sharp distance sensor mounted on the wooden support" width="850">

</div>

<p align="center"><b>Winner of the Philip and Lily Malouf Prize for the best project in Section 1, INF1900, Fall 2026</b></p>

This is the code for Claudette, the robot my team built in our first year at Polytechnique Montréal for [INF1900](https://cours.polymtl.ca/inf1900/), the first-year embedded systems project course. It runs on an ATmega324PA microcontroller with no operating system, and everything is written in C++. On its own, the robot follows black lines across a 4' × 8' table, looks for poles at four spots, parks in the middle of the table and then drives to its finish point.

During the semester, each team gets a small robot and learns how to program it directly through a series of labs (I/O, ADC, timers, PWM, interrupts, UART). The project at the end lasts about four weeks and puts all of it together. The code had to be object-oriented and split into a reusable static library and an application, and the robots were evaluated by judges in a public event at the end of the semester.

## Table of contents

1. [The challenge](#1-the-challenge)
2. [The robot](#2-the-robot)
3. [Demo](#3-demo)
4. [Software architecture](#4-software-architecture)
5. [How the run goes](#5-how-the-run-goes)
6. [Technical details](#6-technical-details)
7. [Building and flashing](#7-building-and-flashing)
8. [Repository layout](#8-repository-layout)
9. [Changes from the original spec](#9-changes-from-the-original-spec)
10. [What I learned](#10-what-i-learned)
11. [Team and credits](#11-team-and-credits)

## 1. The challenge

### The table

The course is made of colored tape on a 4' × 8' table (units on the plan are in inches). The line sensor can only see the black tape, and the robot is never allowed to be on top of a red segment.

<p align="center">
  <img src="docs/images/plan.png" alt="Table plan: start points A and B, finish points C and D, four green points, central square with yellow markers" width="900">
</p>

| Element | Meaning |
|---|---|
| A, B | Possible start points (left side) |
| C, D | Possible finish points (right side) |
| Green points (4) | Spots where a 2" pole might be. The evaluator chooses how many poles to place (from zero to four) and where |
| Black central square | Parking area |
| Yellow markers (4) | The robot has to center itself between them |
| Red tape | Forbidden areas |

### Goals

1. **Choose the start and finish.** Each choice is confirmed by blinking the LED at 4 Hz for 2 s (green or red depending on the choice). After that the LED turns amber, which means the robot is ready.

   <p align="center"><img src="docs/images/placement.png" alt="Starting position at point A: the receiver robot on the black line, the transmitter robot next to it and a pole on the green point" width="550"></p>

   The image above shows the starting position from the original spec, where a second transmitter robot sent the start and finish over infrared. We dropped that part, so on our robot the choice is made with the buttons instead (see [Changes from the original spec](#9-changes-from-the-original-spec)).

2. **Detect the poles.** At each green point, the robot gets exactly one attempt. It then has to point at the pole (or roughly toward the green point if there's no pole) and report the result:
   - pole found: three high-pitched 500 ms beeps, LED blinking green at 4 Hz
   - no pole: three low-pitched 500 ms beeps, LED blinking red at 4 Hz

3. **Park.** Halfway through, the robot enters the central square and centers itself between the four yellow markers. The LED then alternates red and green at 8 Hz until someone presses the button.

   <p align="center"><img src="docs/images/stationnement.png" alt="Ideal parking position between the four yellow markers" width="380"></p>

4. **Finish.** The robot drives to C or D, facing the opposite way from how it started, and then loops a signal that shows how many poles it found (one green blink per pole, at 1 Hz).

   <p align="center"><img src="docs/images/arrivee.png" alt="Finish position at point C" width="550"></p>

It's not a race, so speed doesn't give extra points, but the robot can't be unreasonably slow either.

## 2. The robot

### Hardware

| Component | Details |
|---|---|
| Microcontroller | Atmel AVR ATmega324PA at 8 MHz (32 KB flash, 2 KB SRAM) |
| Drive | 2 geared DC motors driven through an H-bridge, plus 2 ball casters |
| Line sensor | Cytron Maker Line, 5 digital IR sensors |
| Distance sensor | Sharp GP2Y0A21YK0F, analog IR, 10 to 80 cm |
| User interface | Bicolor red/green LED, piezo buzzer, Interrupt button (on the board), white button (on the breadboard) |
| Power | 9 V battery for the logic and sensors, 6 AA batteries for the motors |
| Programmer | USBasp with `avrdude` |

<p align="center">
  <img src="docs/images/suiveurLigne.jpg" alt="Line sensor" width="400">
</p>

### Wiring

| Component | Pins |
|---|---|
| Bicolor LED | `PA0` (green), `PA1` (red) |
| Sharp distance sensor | `PA2` (ADC) |
| Maker Line sensor | `PA3` to `PA7` (D1, the leftmost sensor, is on `PA3`) |
| Left wheel | `PB2` (direction), `PB3` (PWM, OC0A) |
| Right wheel | `PB5` (direction), `PB4` (PWM, OC0B) |
| Interrupt button | `PD2` (active high) |
| White button | `PD3` (external pull-up, active low) |
| Piezo | `PD5` (OC1A) and `PD4` (ground) |

### Timers

| Timer | Used for |
|---|---|
| Timer 0 | PWM for both wheels (phase correct, about 1.96 kHz) |
| Timer 1 | Piezo notes (CTC mode, toggling OC1A) |
| Timer 2 | Millisecond delays (`Delay` class) |

## 3. Demo

Our run at the final evaluation, from the start to the final parking. The long drives are sped up, and the sound comes in at the end.

<p align="center">
  <a href="https://youtu.be/AYBDgxRuDYQ">
    <img src="docs/images/demo-thumbnail.jpg" alt="Demo video thumbnail: the robot next to a pole on the table. Click to watch the full run on YouTube" width="850">
  </a>
</p>

## 4. Software architecture

The code is split in two parts that are compiled separately:

- `lib/` is a static library (`libstatique.a`) of hardware drivers. None of these classes know anything about the challenge, so they could be reused on another robot.
- `app/` is the program for the challenge itself, linked against the library.

```mermaid
classDiagram
    direction TB

    namespace app {
        class Course {
            -Corner start_
            -Corner finish_
            -uint8_t nPoles_
            +run()
            -chooseCorner()
            -detectPole()
            -transfer()
            -enterParking()
            -exitParking()
            -finalParking()
        }
        class Navigator {
            -bool isMirrored_
            +mirror(isEnabled)
            +followUntil(target, linePlacement) bool
            +driveUntil(target, maxTimeMs, direction) bool
            +turnUntil(side, target) bool
            +alignTo(target, direction) bool
            +catchLine(savedPosition, defaultSide) bool
            +scootOver(side, nScoots)
            +scanForPole() ScanResult
            +stop()
        }
        class Signals {
            +confirmChoice(color)
            +ready(button)
            +pole(isPoleFound)
            +parking(button)
            +arrival(nPoles)
        }
    }

    namespace lib {
        class Wheel {
            +setDirection(direction)
            +setSpeed(percent)
            +stop()
        }
        class PWM {
            +setDutyCycle(percent)
        }
        class LineSensor {
            +getPosition() LinePosition
            +mirrored(position)$ LinePosition
        }
        class DistanceSensor {
            +isObjectDetected() bool
            +reset()
        }
        class can {
            +lecture(pin) uint16_t
        }
        class LED {
            +setColor(color, durationMs)
        }
        class Sound {
            +play(note, durationMs)
            +stop()
        }
        class Button {
            +isPressed() bool
            +isReleased() bool
        }
    }

    Course --> Navigator
    Course --> Signals
    Course --> "2" Button
    Navigator --> "2" Wheel
    Navigator --> LineSensor
    Navigator --> DistanceSensor
    Signals --> LED
    Signals --> Sound
    Signals ..> Button : uses
    Wheel *-- PWM
    DistanceSensor *-- can
```

All the objects are created in `main.cpp` and passed to the classes that need them by reference, so the plain arrows are associations: a class uses an object without owning it. The filled diamonds are compositions, where the object is a member of the class (each `Wheel` has its own `PWM`, and `DistanceSensor` has its own `can` converter). The dotted arrow means `Signals` only receives a `Button` as a method parameter. `Delay` is left out because almost every class calls it.

### `lib/`: hardware drivers

| Class | What it does |
|---|---|
| `Wheel` / `PWM` | Direction and speed of one wheel through the H-bridge (Timer 0) |
| `LineSensor` | Reads the 5 Maker Line sensors and turns the pattern into a position (`CENTER`, `SLIGHT_LEFT`, `CORNER_RIGHT`, `CROSSING`, etc.) |
| `DistanceSensor` | Reads the Sharp sensor through the ADC and smooths it with a moving average over 4 samples |
| `LED` | Bicolor LED: green, red, or amber (switching quickly between the two) |
| `Sound` | Plays MIDI notes on the piezo (Timer 1, CTC), either blocking or not |
| `Button` | Push button with debouncing, active high or active low |
| `Delay` | Blocking millisecond delays (Timer 2) |
| `can` | ADC driver (provided by the course) |
| `Timer`, `ExternalInterrupt`, `UART`, `Debug`, `memoire_24` | Written during the labs, not used by the final program |

### `app/`: the challenge program

| File | What it does |
|---|---|
| `main.cpp` | Creates the hardware objects, passes them by reference and starts the run |
| `Course` | The whole challenge scenario. Its only public method is `run()` |
| `Navigator` | Line following, pivots, squaring up on a line, active braking, sideways shifting and pole scanning |
| `Signals` | All the LED and sound sequences required by the spec |

## 5. How the run goes

<p align="center">
  <img src="docs/images/run.svg" alt="The run in order: choosing start and finish, scanning for pole 1, heading to pole 2 through the central square, scanning for pole 2, parking in the center, scanning for pole 3, heading to pole 4 through the central square, scanning for pole 4, arriving at C or D" width="850">
</p>

1. Pick the start and finish with the two buttons. The LED confirms each choice, then goes amber.
2. Pole 1: drive to the scanning position, look for the pole, signal the result.
3. Go toward the middle and use the central square to get to the other side of the table: the robot enters it, follows its inside edges around two corners and leaves on the other side.
4. Go to the corner and check pole 2.
5. Come back to the middle and park between the 4 yellow markers. The LED blinks at 8 Hz until Interrupt is pressed.
6. Leave the parking spot toward the corner opposite the finish, then check pole 3.
7. Go through the central square again the same way, then check pole 4.
8. Drive to the finish point, square up on the line and loop the finish signal.

## 6. Technical details

### Mirror mode

The table is symmetric, so instead of writing four separate paths (A→C, A→D, B→C, B→D), we wrote the path once for a start at A. Calling `Navigator::mirror(true)` swaps left and right in the pivots and in the line positions we *ask for*, but never in what the sensor actually reads. `Course::run()` turns the mirror on, flips it or resets it at the points where the path changes direction.

```cpp
navigator_.mirror(start_ == Corner::B);          // starting at B is the mirror image of A
// ...
navigator_.mirror(!navigator_.getMirrored());    // the way back is the opposite of the way there
// ...
navigator_.mirror(finish_ == Corner::D);         // second half is written for a finish at C
```

### Line following

The pattern from the 5 sensors is converted to an offset from -2 (left) to +2 (right). The correction works in steps: for a small offset the inner wheel drops to half speed, and for a big one it drops to a third. If the line is lost, the robot turns hard toward the side where it last saw it. We can also choose to keep the line under one side of the sensor (`SLIGHT_LEFT` or `SLIGHT_RIGHT`), which helps when following a line that has another one close by.

### Squaring up on a line (`alignTo`)

The robot drives toward a perpendicular line and measures the time between the first sensor touching the line and all 5 sensors seeing it. That time depends on the approach angle. If it's over 30 ms, the robot backs up, pivots a little (20 ms) toward the right side and tries again, up to 8 times.

### Moving sideways (`scootOver`)

A two-wheeled robot can't move sideways directly. `scootOver` gets around this by moving each wheel forward and then backward, one at a time. The robot ends up shifted to the side with the same heading.

### Making movements reliable

- **Starting a pivot:** a 100 ms pulse at full power gets past static friction.
- **Active braking:** every stop sends a short reverse pulse (170 ms), then waits 500 ms so the robot is completely still before the next move.
- **Motor compensation:** the right wheel runs at 94% of the requested speed so the robot drives straight.
- **Timeouts:** every move that waits for something has a maximum duration. If the robot misses a line, it pivots to find it again instead of driving forever.

### Pole detection (`scanForPole`)

The robot pivots in place and checks two sensors at different rates: the line sensor every 5 ms and the distance sensor every 50 ms (the Sharp only gives a new reading about every 40 ms). A moving average over 4 readings, kept in a circular buffer, filters out the noise. The scan stops as soon as a pole is detected, or when the robot reaches a line again (meaning there was no pole).

### Sound and light at the same time without interrupts

The spec asks for three beeps and a 4 Hz blink at the same time. We split the 2 seconds into 16 slots of 125 ms. The sound (non-blocking, on Timer 1) starts at slots 0, 6 and 12 and stops at slots 4 and 10, while the LED turns on every other slot.

### Debugging

While developing, we printed values over UART with the `DEBUG_PRINT` macro from the `Debug` class. `make debug` recompiles with `-DDEBUG`, which turns the macros on. Without that flag they compile to nothing, so they don't cost any space or time. The final program doesn't have any `DEBUG_PRINT` calls left, but `make debug` still works if you add some back.

## 7. Building and flashing

### Requirements

- `avr-gcc`, `avr-libc`, `avr-binutils`
- `avrdude` and a USBasp programmer
- `make`

### Commands

```bash
cd app
make            # builds the library in ../lib, then the program
make install    # flashes the robot with avrdude (USBasp)
make debug      # rebuilds with the DEBUG_PRINT macros turned on
make clean      # removes build output
```

Running `make` in `app/` rebuilds the library automatically. Build output (`.o`, `.a`, `.elf`, `.hex`) goes in `build/`.

### Using the robot

| Step | White button | Interrupt button |
|---|---|---|
| 1. Choose start | A (green LED) | B (red LED) |
| 2. Choose finish | C (green LED) | D (red LED) |
| 3. Amber LED (ready) | | Starts the run after 2 s |

## 8. Repository layout

```
.
├── app/                    # Challenge program
│   ├── main.cpp
│   ├── Course.{hpp,cpp}
│   ├── Navigator.{hpp,cpp}
│   ├── Signals.{hpp,cpp}
│   └── Makefile
├── lib/                    # Static library (hardware drivers)
│   ├── Wheel, PWM, LineSensor, DistanceSensor, LED, Sound, Button, Delay
│   ├── can, Timer, ExternalInterrupt, UART, Debug, memoire_24
│   └── Makefile
├── docs/images/            # Images used in this README
├── Makefile.commun         # Shared build rules
└── README.md
```

The code comments are in French, since that's the language of the course.

## 9. Changes from the original spec

The original spec had a second "transmitter" robot that would send the start and finish points to our robot over infrared, using the SIRC protocol. We agreed with the professor to drop that part. Instead, the start and finish are chosen directly with the robot's two buttons, and the LED confirmations are the same as in the spec.

## 10. What I learned

Going into the project, I thought the hard part would be the code. It wasn't. The same program could do a perfect run and then miss a turn five minutes later, because the batteries were a bit weaker or a wheel slipped on a different spot of the table. Even the two motors don't turn at the same speed, which is why the right wheel runs at 94%. A good part of `Navigator` ended up being about that: a short full-power push at the start of each pivot, and a reverse pulse to brake at every stop.

It also changed how I write code. Before, I mostly assumed things would work. On the robot, if it misses a line and keeps going, the run is over. So every move that waits for a line has a time limit, and when it runs out the robot turns to look for the line instead of driving off the table.

Mirror mode came from noticing that the table was symmetric. We wrote the path for a start at A and flipped left and right for B, so every fix only had to be made once.

Calibration also took a lot more time than I expected. A new movement took maybe an hour to write and the rest of the evening to tune on the table. Every duration in `Course.cpp` has an `(à calibrer)` comment because each one was adjusted by hand.

## 11. Team and credits

Team 0809:

- Mehdi Tabti
- Adlane Makhlouf
- Jana El Farji

Made for [INF1900](https://cours.polymtl.ca/inf1900/) at Polytechnique Montréal. The challenge and hardware images come from the course website. `Makefile.commun` is based on the Makefile provided by Simon Barrette and Jérôme Collin, and the `can` and `memoire_24` classes were provided by the course.
