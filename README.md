# Firefighting Robot Car

A small Arduino car designed to look for a flame, drive up to it and spray water on it.

I built the car on my own as a hardware project in my first semester, in 2025. This repository also holds version 2, a 2026 redesign of its wiring and control program.

![Version 1 on a table, with the water bottle and pump at the back and the servo at the front](photos/side.jpg)

## Version 1: the car (2025)

Three infrared sensors at the front detect the fire. An Arduino Uno reads them and drives four motors through an L298N motor driver. A pump draws water from the bottle, and a servo at the front is there to turn the hose and spread the water.

It was a prototype. The hose was not yet fixed to the servo when these photos were taken, and there are no recorded test results.

| From above | Close up |
|---|---|
| <img src="photos/top.jpg" width="380" alt="The car from above: servo at the front, Uno board, red motor driver, pump and breadboard"> | <img src="photos/close-up.jpg" width="380" alt="Side view of the breadboard, motor driver, Uno board and servo"> |

## Version 2: the redesign (2026)

Version 2 keeps the same main parts and gives the car a plan for each situation, including the ones where something goes wrong.

![Simulated run: the car finds two fires and puts them out one after the other](docs/simulation.gif)

The original program was not kept, so the code here is new. It has been tested in simulation and compiled for the Uno, but it has not been run on the car yet.

### How it decides

```mermaid
stateDiagram-v2
    [*] --> Calibrate
    Calibrate --> Search: room light learned
    Search --> Approach: flame seen
    Search --> Watch: full circle, nothing found
    Watch --> Approach: flame seen
    Watch --> Search: after 15 s
    Approach --> Spray: close and facing it
    Approach --> Search: flame lost
    Spray --> Check: after 3 s
    Check --> Search: fire is out
    Check --> Approach: still burning
    Check --> BackOff: 4 failed tries
    BackOff --> Stopped
```

- **Room light:** it measures the normal light for two seconds after switching on, so a bright room is not mistaken for a fire.
- **Steering:** it compares the three sensors to estimate the direction of the flame, and corrects its path as it drives.
- **Spraying:** the pump runs only while the car stands still, for 3 seconds at most. The nozzle sweeps around the direction of the flame.
- **Checking:** it looks again after each spray, and then searches for another fire.
- **Giving up:** after four failed tries, for example with an empty bottle, it backs away, stops and blinks its light.
- **Hanging:** if the program freezes, a watchdog restarts the Uno, which switches off the motors and the pump.

### Tests

`firebot/brain.cpp` makes the decisions and knows nothing about pins, so the same file runs on the Uno and in a simulated room on a computer. The tests cover fires in different directions, two fires, a fire that starts later, no fire, a bright room and a fire that will not go out.

In 1,000 simulated runs, with one fire placed at random 0.6 to 1.1 m away, it put out every one in 12 seconds on average. The simulated sensors, motors and water use estimated values, so this shows that the logic works, not how well a real car would do.

```bash
make test
```

### Wiring

![Wiring diagram for version 2](docs/wiring.svg)

| Uno pin | Goes to |
|---|---|
| A0, A1, A2 | Left, centre and right flame sensor, analog output (AO) |
| 5, 2, 4 | L298N ENA, IN1, IN2 (left motors) |
| 6, 7, 8 | L298N ENB, IN3, IN4 (right motors) |
| 9 | Servo signal |
| 10 | Pump transistor, through 220 Ω |
| VIN | Battery + |
| 5V | Flame sensors + |
| GND | Common ground for everything |

- Take the jumpers off ENA and ENB, and leave the 5V jumper on the L298N in place.
- The sensors need an analog output. Modules with only a digital output cannot tell the car how close the fire is.
- The servo and pump have their own 5 V converter, because the Uno cannot supply enough current for them.
- The transistor must be a logic-level MOSFET, and the diode across the pump protects it.

### Put it on an Uno

1. Open `firebot/firebot.ino` in the Arduino IDE. The other files in the folder open with it.
2. Choose **Arduino Uno** and upload.
3. Lift the wheels off the table and open the Serial Monitor at 9600 baud. It prints the state and the heat on each sensor.
4. If a wheel turns the wrong way, swap that motor's two wires. If the nozzle turns the wrong way, change `SERVO_DIRECTION`.
5. Hold a candle at the distance where the car should stop, and set `HEAT_CLOSE` to the value shown for the centre sensor.

All pins and settings are in [`config.h`](firebot/config.h).

### Limits

- It cannot see obstacles, so it turns on the spot to search and only drives towards a flame. A distance sensor would be the next part to add.
- Direct sunlight and some lamps also give off infrared light and can fool the sensors.
- Try it only with a candle, on a surface that cannot burn, with someone next to it. Keep the electronics away from the water, and never use it on electrical or oil fires.

## Files

```
firebot/            the program for the Uno
  firebot.ino         reads the sensors, drives the motors, pump and servo
  brain.cpp           decides what to do
  config.h            pins and settings
simulation/         the simulated room, the tests and the animation
docs/               wiring diagram and animation
photos/             version 1
```

## Licence

[MIT](LICENSE)
