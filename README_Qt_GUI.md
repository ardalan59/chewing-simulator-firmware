# Chewing Simulator — Desktop GUI Controller

> Cross-platform Qt6 desktop application for controlling a dual-axis mechanical chewing simulator. Provides a full graphical interface for setup, calibration, and automated cycle execution over a serial connection to the companion Arduino firmware.

---

## Overview

This application is the desktop control panel for the Chewing Simulator hardware project, developed as a university capstone. It communicates with an Arduino running the companion firmware (`chewing-simulator-firmware`) over a serial (USB) connection.

The interface is divided into two operational modes:

- **Setup Mode** — jog motors manually using buttons or arrow keys, set zero positions, and configure motion parameters
- **Run Mode** — lock settings and execute automatic chewing cycles

---

## Features

- Serial port auto-detection and one-click connection
- Real-time position display for both axes
- Keyboard-driven jogging (arrow keys) in Setup Mode
- Per-axis configuration: stroke distance, speed, and pulse width
- Automatic cycle control with configurable cycle count (or infinite)
- Emergency stop button always visible
- Console output panel showing raw serial communication
- Scrollable, high-density UI layout (1400×1000 minimum)

---

## Screenshots

> *(Add screenshots of the running application here)*

---

## Requirements

### Build Dependencies

| Dependency | Version |
|---|---|
| Qt | 6.x |
| Qt SerialPort module | Included with Qt6 |
| C++ compiler | C++17 or later |
| CMake | 3.16+ (or use Qt Creator) |

### Runtime

- A USB-connected Arduino running [chewing-simulator-firmware](https://github.com/YOUR_USERNAME/chewing-simulator-firmware)
- Windows, macOS, or Linux (cross-platform via Qt)

---

## Getting Started

### 1. Clone the repository

```bash
git clone https://github.com/YOUR_USERNAME/chewing-simulator-gui.git
cd chewing-simulator-gui
```

### 2. Open in Qt Creator

- Open `CMakeLists.txt` (or `.pro` file if applicable) in **Qt Creator**
- Select a Qt 6 kit with the **SerialPort** module
- Build and run

### 3. Connect to hardware

1. Plug in the Arduino via USB
2. Launch the application
3. Select the correct COM port from the dropdown
4. Click **Connect**
5. The status indicator will turn green when the link is established

---

## Usage

### Setup Mode

Use Setup Mode to calibrate the machine before running automatic cycles:

1. **Jog** the motors using the on-screen buttons or arrow keys to reach the desired starting position
2. Click **Set Zero** for each axis (or **Set All Zeros**)
3. Adjust **X and Z parameters** (stroke distance, speed, pulse width) and click Apply
4. Switch to **Run Mode** when ready

### Run Mode

1. Set the number of cycles (0 = infinite)
2. Click **▶ START CYCLE**
3. Monitor progress in the status panel and console
4. Click **■ STOP CYCLE** to finish gracefully, or **⚠ EMERGENCY STOP** to halt immediately

---

## Project Structure

```
chewing-simulator-gui/
├── main.cpp        # Full application source (single-file Qt project)
├── CMakeLists.txt  # Build configuration (add your own)
└── README.md
```

> **Note:** This project uses a single-file architecture with `#include "main.moc"` — Qt's MOC is invoked automatically when built through CMake or Qt Creator.

---

## Serial Protocol

The GUI communicates with the Arduino firmware using plain-text commands at **115200 baud**. Commands are newline-terminated. See the firmware repository for the full command reference.

Key commands sent by the GUI:

| Action | Command sent |
|---|---|
| Jog X axis | `JOG X <steps>` |
| Jog Z axis | `JOG Z <steps>` |
| Set zero | `ZERO ALL` |
| Apply parameter | `SET X_DIST <n>`, etc. |
| Start cycle | `START` |
| Stop | `STOP` |
| Emergency | `EMERGENCY` |

---

## Related Repository

The Arduino firmware this GUI controls:
👉 [chewing-simulator-firmware](https://github.com/YOUR_USERNAME/chewing-simulator-firmware)

---

## License

This project was developed as a university capstone project. All rights reserved by the author.
