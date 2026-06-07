# Chewing Simulator — Arduino Firmware

> Dual-axis stepper motor controller for a mechanical chewing simulator, designed as a university capstone project. Controls jaw-like X/Z motion via serial commands from a companion GUI application.

---

## Overview

This firmware runs on an Arduino board and drives two stepper motors to replicate a chewing motion along two axes:

- **X-axis** — controlled via an A4988 driver
- **Z-axis** — controlled via a TB6600 driver

The system supports both **manual jogging** (for calibration and setup) and **automatic cycling** (for running repeated chewing strokes). All parameters are configurable at runtime through a serial command interface, making it fully compatible with the companion Qt-based GUI (`chewing-simulator-gui`).

---

## Features

- Synchronized dual-axis movement with accumulator-based step interpolation
- Serial command protocol for GUI integration (115200 baud)
- Configurable speed, step distance, and pulse width per axis
- Software zero-point setting with `GOTO ZERO` return
- Automatic cycling with optional cycle count limit
- Emergency stop command
- Status LED heartbeat via hardware Timer1 interrupt

---

## Hardware Requirements

| Component | Specification |
|---|---|
| Microcontroller | Arduino Uno / Mega |
| X-axis driver | A4988 stepper driver |
| Z-axis driver | TB6600 stepper driver |
| Power supply | Appropriate for your stepper motors |

### Pin Mapping

| Signal | Pin |
|---|---|
| X STEP | 4 |
| X DIR | 7 |
| Z STEP | 2 |
| Z DIR | 5 |
| Status LED | Built-in (LED_BUILTIN) |

---

## Dependencies

Install via Arduino Library Manager:

- **TimerOne** — hardware timer interrupt for LED heartbeat

---

## Getting Started

1. Clone this repository and open `Dual_StepperMotor7.ino` in Arduino IDE.
2. Install the **TimerOne** library from Library Manager.
3. Select your board and COM port.
4. Upload the sketch.
5. Open Serial Monitor at **115200 baud** to verify the firmware is running.

---

## Serial Command Reference

### Manual Control

| Command | Description |
|---|---|
| `JOG X <steps>` | Move X axis by N steps (negative = reverse) |
| `JOG Z <steps>` | Move Z axis by N steps (negative = reverse) |

### Zero Position

| Command | Description |
|---|---|
| `ZERO X` | Set X zero at current position |
| `ZERO Z` | Set Z zero at current position |
| `ZERO ALL` | Set both axes to zero at current positions |
| `GOTO ZERO` | Move both axes back to their zero positions |

### Parameters

| Command | Description |
|---|---|
| `SET X_DIST <n>` | X stroke distance in steps |
| `SET X_SPEED <n>` | X step delay in microseconds (lower = faster) |
| `SET X_PULSE <n>` | X pulse width in microseconds |
| `SET Z_DIST <n>` | Z stroke distance in steps |
| `SET Z_SPEED <n>` | Z step delay in microseconds |
| `SET Z_PULSE <n>` | Z pulse width in microseconds |
| `SET CYCLES <n>` | Max cycles to run (`0` = infinite) |

### Cycle Control

| Command | Description |
|---|---|
| `START` | Begin automatic chewing cycle |
| `STOP` | Stop after current cycle completes |
| `EMERGENCY` | Immediate halt |
| `STATUS` | Print current position and configuration |
| `HELP` | Print command reference |

---

## Default Configuration

| Parameter | Default Value |
|---|---|
| X distance | 800 steps |
| Z distance | 400 steps |
| X step delay | 1000 µs |
| Z step delay | 1500 µs |
| Pulse width | 5 µs |
| Cycle delay | 500 ms |
| Max cycles | 0 (infinite) |

---

## Project Structure

```
chewing-simulator-firmware/
├── Dual_StepperMotor7.ino   # Main firmware file
└── README.md
```

---

## Related Repository

The companion desktop GUI for this firmware:
👉 [chewing-simulator-gui](https://github.com/YOUR_USERNAME/chewing-simulator-gui)

---

## License

This project was developed as a university capstone project. All rights reserved by the author.
