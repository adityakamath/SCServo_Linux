# SCServo_Linux

![Project Status](https://img.shields.io/badge/Status-Active-green)
![C++](https://img.shields.io/badge/C++-17-blue?style=flat&logo=cplusplus&logoColor=white)
[![CI](https://github.com/adityakamath/SCServo_Linux/actions/workflows/ci.yml/badge.svg)](https://github.com/adityakamath/SCServo_Linux/actions/workflows/ci.yml)
![License](https://img.shields.io/github/license/adityakamath/SCServo_Linux?label=License)

Linux SDK for Feetech serial servo motors with native C++ support

A high-performance Linux SDK for controlling Feetech SMS/STS/SCSCL/HLSCL series serial bus servo motors. Features position, velocity, PWM, and force control with multi-servo synchronization support.

> 📌 Added support for the SCS0009 servo used in the [AmazingHand](https://github.com/pollen-robotics/AmazingHand) from [Pollen Robotics](https://www.pollen-robotics.com/). Feetech uses different firmware on each of their different servo product families, which means the SCS0009 has enough differences in register addresses, values, etc. to need its own driver. SCS0009 support is useful for those who want to use SCServo_Linux with an [AmazingHand](https://github.com/pollen-robotics/AmazingHand) or integrate it into programming their [Reachy](https://www.pollen-robotics.com/) or [SO-10x arm](https://github.com/TheRobotStudio/SO-ARM100).
>
> 

## Table of Contents

- [Features](#features)
- [Hardware Support](#hardware-support)
- [Installation](#installation)
- [Quick Start](#quick-start)
- [Operating Modes](#operating-modes)
- [SMS/STS Register Access](#smssts-register-access)
- [Usage Examples](#usage-examples)
- [Documentation](#documentation)
- [Contributing](#contributing)
- [References & Acknowledgments](#references--acknowledgments)
- [Releases](#releases)
- [Migration Guide](#migration-guide)
- [License](#license)

## Features

- **Protocol Support**: SMS/STS, SCSCL, HLSCL and SCS0009 series
- **Control Modes**: Position (servo with velocity/acceleration), Velocity (closed-loop wheel), PWM (open-loop wheel), Force/Torque (constant force output - HLSCL only)
- **Multi-Servo Operations**: Synchronized Write / Broadcast commands
- **Comprehensive Feedback**: Position, speed, load, voltage, temperature, current readings
- **Configuration Tools**: EEPROM programming, midpoint calibration, ID management
- **Platform Optimized**: Linux (x86_64, ARM64), Raspberry Pi tested
- **Language**: Native C++ (C++17)
- **Rich Examples**: 50+ comprehensive examples with full documentation

## Hardware Support

### Supported Servo Models

| Protocol | Models | Common Baud Rates* | Position Resolution | Special Features |
|----------|--------|-------------------|---------------------|------------------|
| SMS/STS  | STS3215, STS3032, STS3250, SMS40 | 1000000 (STS), 115200 (SMS) | 12-bit (0-4095) | Standard modes |
| SCSCL    | SC09, SC15 | 115200, 1000000 | 10-bit (0-1023) | Position + PWM |
| HLSCL    | HLS series | 115200, 1000000 | 12-bit (0-4095) | **Includes force/torque mode** |
| SCS0009 | SCS0009 series | 115200, 1000000 | 10-bit (0-1023) | Position + PWM, Response Timing, Status Level config |

* Factory default is typically 1000000 (1M) for most models, but can be reconfigured. Check your specific servo's current setting.

### Connection Requirements

- **Serial Interface**: USB-to-Serial adapter (FTDI, CP2102, CH340) or direct UART
- **Wiring**: TX/RX/GND (half-duplex serial communication)
- **Power Supply**: External power required (6-14V depending on model)
- **Data Bus**: Daisy-chainable for multi-servo setups

> **⚠️ Bus Compatibility Warning:** The motor controller may not support mixing different motor types (e.g., STS3215 and SC09) on the same serial bus. Different series may use incompatible protocols, baud rates, or memory maps. STS3215 and HLS3950M are tested together on one bus at 1000000 baud. Use the matching class (`SMS_STS` or `HLSCL`) for each ID. For other combinations, use motors from the same series on a single bus. If you need to control different motor types, consider using separate serial interfaces.

### Tested Platforms

- Ubuntu 20.04/22.04/24.04 (x86_64, ARM64)
- Raspberry Pi OS (Pi 3/4/5, Zero 2)

> **⚠️ Important:** This SDK has only been tested with **STS3215**, **HLS3950M** and **SCS0009** servo motors. While it should work with other SMS/SCSCL/HLSCL series motors according to protocol specifications, exercise caution and thoroughly test functionality before deploying with other motor models.

## Installation

### Prerequisites

```bash
sudo apt-get update
sudo apt-get install build-essential cmake git
```

### Build from Source

```bash
# Clone repository
git clone https://github.com/adityakamath/SCServo_Linux.git
cd SCServo_Linux

# Build library
mkdir -p build
cd build
cmake ..
make -j4

# The build produces:
# - build/libSCServo.a (static library)
```

### Serial Port Permissions

Add your user to the dialout group for `/dev/ttyUSB*` access:

```bash
sudo usermod -a -G dialout $USER
# Log out and log back in for changes to take effect
```

Alternatively, use `sudo` for testing:

```bash
sudo ./WritePos /dev/ttyUSB0
```

## Quick Start

### Step 1: Connect Hardware

Connect your motors in a chain to the motor driver board, and connect the motor driver via USB to a Linux computer. Connect the motor driver and the Linux computer to appropriate (check specs) power sources.

> **⚠️ Important:** Each motor must have a unique motor ID, if there are duplicates on the chain, they are not detected. Since new motors always have motor ID 1, first assign each motor unique IDs one by one, and only then connect them to the chain.

### Step 2: Verify Connection

```bash
# Find your serial port
ls /dev/ttyUSB*  # or /dev/ttyACM*

# Test with Ping example
cd examples/SMS_STS/Ping
cmake . && make
./Ping /dev/ttyUSB0

# Expected output: "ID:1 PingOK!" (if servo ID=1 is connected)
```

### Step 3: Run Your First Example

**⚠️ Important:** Before running any example, double check the baud rate and motor ID(s) in the example code, and change them if needed to match your setup. Then build the example before running it. 

```bash
# Position control example
cd examples/SMS_STS/WritePos
cmake . && make
./WritePos /dev/ttyUSB0

# Servo will oscillate between position 0 and 4095
# Press Ctrl+C to stop. Note: this example leaves the torque on.
```

## Operating Modes

### Mode 0: Servo Mode (Position Control)

- **Use case**: Precise position control (robot arms, pan-tilt mechanisms)
- **Control parameters**: Position, Speed, Acceleration (SMS/STS, HLSCL) or Time (SCSCL)
- **Functions**: `WritePosEx()` (SMS/STS, HLSCL), `WritePos()` (SCSCL), `RegWritePosEx()`, `SyncWritePosEx()`
- **Behavior**: Motor moves to target position and holds
- **Protocols**: SMS/STS, SCSCL, HLSCL

### Mode 1: Closed-Loop Wheel Mode (Velocity Control)

- **Use case**: Continuous rotation with speed feedback (wheeled mobile robots)
- **Control parameters**: Speed (SMS/STS: ±3400 steps/s; HLSCL: units of 50 steps/s), Acceleration
- **Functions**: `WriteSpe()` (SMS/STS, HLSCL), `RegWriteSpe()` (SMS/STS, HLSCL), `SyncWriteSpe()` (SMS/STS, HLSCL)
- **Behavior**: Motor maintains target speed using encoder feedback
- **Protocols**: SMS/STS, HLSCL
- **Note**: SCSCL and SCS0009 do not support velocity control mode

### Mode 2: Protocol-Specific Modes

Mode 2 behavior differs by protocol. SCSCL uses mode numbering differently (Mode 1 = PWM).

#### SMS/STS Mode 2: Open-Loop Wheel Mode (PWM Control)

- **Use case**: Direct motor power control without feedback
- **Control parameters**: PWM duty cycle (-1000 to +1000, represents -100% to +100% duty cycle)
- **Functions**: `WritePwm()`, `RegWritePwm()`, `SyncWritePwm()`
- **Behavior**: No speed feedback; actual speed depends on load
- **Protocols**: SMS/STS only

#### SCSCL Mode 1: PWM Mode

- **Use case**: Direct motor power control without feedback
- **Control parameters**: PWM duty cycle
- **Functions**: `WritePWM()` (note: capital PWM)
- **Behavior**: Open-loop control via PWM output
- **Protocols**: SCSCL only
- **Note**: SCSCL uses different mode numbering - Mode 0 = Position, Mode 1 = PWM

#### HLSCL Mode 2: Force/Torque Mode (Electric Mode)

- **Use case**: Constant force/torque output (grippers, tensioning, compliant manipulation)
- **Control parameters**: Current (±2047, 6.5 mA units); a positive value turns toward lower positions
- **Functions**: `WriteEle()` (HLSCL only)
- **Behavior**: Motor maintains constant torque regardless of position or speed
- **Protocols**: HLSCL only
- **⚠️ Note**: A free shaft reaches full speed. Conversion factors are verified on the HLS3950M only.

#### HLSCL Mode 3: PWM Mode

- **Use case**: Direct motor power control without feedback
- **Control parameters**: PWM duty cycle (-1000 to +1000)
- **Functions**: `WritePwm()`, `RegWritePwm()`, `SyncWritePwm()`
- **Behavior**: Open-loop output; a positive value turns toward lower positions
- **Protocols**: HLSCL only

## SMS/STS Register Access

The `SMS_STS` class now exposes explicit helper APIs for direct access to common motion-tuning registers.

- `WriteAcc()` / `ReadAcc()` for register `SMS_STS_ACC` (41)
- `WriteMovingThreshold()` / `ReadMovingThreshold()` for register `SMS_STS_MOVING_THRESHOLD` (80)
- `WriteDTS()` / `ReadDTS()` for register `SMS_STS_DTS` (81)
- `WriteVkMs()` / `ReadVkMs()` for register `SMS_STS_VK_MS` (82)
- `WriteVMin()` / `ReadVMin()` for register `SMS_STS_VMIN` (83)
- `WriteVMax()` / `ReadVMax()` for register `SMS_STS_VMAX` (84)
- `WriteAMax()` / `ReadAMax()` for register `SMS_STS_AMAX` (85)
- `WriteKAcc()` / `ReadKAcc()` for register `SMS_STS_KACC` (86)

These registers are model and firmware dependent. The SDK intentionally exposes write/read capability without prescribing target values. Registers 80, 82, and 83 (moving threshold, `Vk(ms)`, `Vmin`) come from community firmware reverse-engineering rather than a vendor datasheet — their exact semantics and safe ranges are inferred, not guaranteed, and may vary by firmware version. See [sts3215-firmware](https://github.com/0o8o0-blip/sts3215-firmware) for the source analysis.

```cpp
#include <scservo/SCServo.h>

SMS_STS servo;
servo.begin(1000000, "/dev/ttyUSB0");

int id = 1;
u8 moving_threshold = /* user-defined */;
u8 dts = /* user-defined */;
u8 vk_ms = /* user-defined */;
u8 vmin = /* user-defined */;
u8 vmax = /* user-defined */;
u8 amax = /* user-defined */;
u8 kacc = /* user-defined */;
u8 acc = /* user-defined */;
servo.unLockEeprom(id);
servo.WriteMovingThreshold(id, moving_threshold);
servo.WriteDTS(id, dts);
servo.WriteVkMs(id, vk_ms);
servo.WriteVMin(id, vmin);
servo.WriteVMax(id, vmax);
servo.WriteAMax(id, amax);
servo.WriteKAcc(id, kacc);
servo.LockEeprom(id);

servo.WriteAcc(id, acc);  // runtime register
servo.end();
```

For a hands-on read/write sandbox tool against real hardware, see
[`examples/sandbox/sts_examples/InternalTuningRegs`](examples/sandbox/sts_examples/InternalTuningRegs).

### HLS series notes

HLS servos do not use the SMS/STS units.

- Speed is in 0.732 RPM units (50 steps/s), and `0` means stop.
- Register 44 is a current limit in 6.5 mA units in modes 0 and 1, and `0` means the servo does not move. In modes 2 and 3 it is the output.
- **Warning:** in constant-current and PWM mode, a write to register 44 turns the torque on, even right after torque off.
- Calibration uses instruction `0x0B` (`CalibrationOfs()`).
- `HLSCL` has `InitMotor()`, `RegWriteSpe()`, `RegWritePwm()` and `SyncWritePwm()`, as `SMS_STS` does.

The programs in [`examples/HLSCL`](examples/HLSCL) run at 1000000 baud; pass another rate as the second argument. [`examples/sandbox/hls_examples`](examples/sandbox/hls_examples) has HLS versions of [`examples/sandbox/sts_examples`](examples/sandbox/sts_examples) (without `InternalTuningRegs`), plus `WriteTorque`. They use servo ID 1. [`HLSModes`](examples/sandbox/hls_examples/HLSModes) checks every operating mode (position, velocity, constant current, PWM, damping, calibration) on a servo with nothing attached.

## Usage Examples

The SDK includes over 50 comprehensive examples demonstrating all servo control modes and techniques.

### Quick Example - Basic Position Control

```cpp
#include <scservo/SCServo.h>

int main() {
    SMS_STS servo;
    servo.begin(1000000, "/dev/ttyUSB0");
    servo.WritePosEx(1, 2048, 2400, 50);  // ID=1, center position, 2400 steps/s, accel=50
    servo.end();
}
```

The SDK includes multiple example programs in the `examples/` directory, organized by protocol (SMS_STS, SCSCL, HLSCL) and `sandbox` for advanced workflows. Each example includes inline documentation and can be built individually using CMake.

## Documentation

### Source Code Documentation

All C++ source files and headers include comprehensive Doxygen-style and inline comments:
- Header files (`*.h`) contain detailed function signatures, parameter descriptions, and return values
- Implementation files (`*.cpp`) include inline comments explaining complex logic and algorithms
- Example files feature extensive comments for learning and reference

### Experimental AI-Generated Documentation

> **⚠️ EXPERIMENTAL - USE WITH CAUTION**
> 
> The [`with_ai_docs`](https://github.com/adityakamath/SCServo_Linux/tree/with_ai_docs) branch contains extensive AI-generated documentation (API reference, architecture guide, examples guide, troubleshooting guide). This documentation was **entirely generated by AI** and has **NOT been fully verified** against the actual implementation.

> The AI-generated docs are provided "as-is" for experimental purposes only. When in doubt, trust the code, not the docs.

> DeepWiki provides an additional set of AI-generated documentation. Once again, this has not been manually reviewed, and is purely experimental

## Contributing

Contributions (issues, PRs) are welcome, but this is only a personal project for now, so do not expect active maintenance!

## References & Acknowledgments

This repository is a fork of Feetech's official [FTServo_Linux SDK](https://gitee.com/ftservo/FTServo_Linux) with the following enhancements:

**Improvements in this fork:**
- Enhanced code comments and Doxygen documentation
- Comprehensive English documentation (README, experimental AI-generated documentation including API reference, architecture guide, troubleshooting guide)
- HLSCL protocol support for HLS series servos
- Additional example programs with detailed explanations
- Code quality improvements (includes, error handling, consistency)

---

## Releases

### v1.0 — Namespaced headers *(current)*

Headers moved to `include/scservo/` to prevent include-path collisions. Build-tree and install-tree include contracts are now identical. **Breaking change** — see [Migration Guide](#migration-guide).

```cpp
#include <scservo/SCServo.h>
#include <scservo/SMS_STS.h>
```

---

### v0.1 — Initial release

The first release of SCServo_Linux. Includes full support for SMS/STS, SCSCL, HLSCL, and SCS0009 servo protocols with position, velocity, PWM, and force control modes. Public headers are located flat in `include/`:

```
include/
  SMS_STS.h      SCS.h       SCS0009.h
  SCSCL.h        HLSCL.h     SCServo.h
  SCSerial.h     INST.h      ServoErrors.h
  ServoUtils.h   SyncWriteBuffer.h
```

Include using quoted paths:
```cpp
#include "SMS_STS.h"
#include "SCServo.h"
```

---

## Migration Guide

### v0.x → v1.0 (namespaced headers)

v1.0 moves all public headers into an `include/scservo/` subdirectory to prevent include-path collisions. This is a **breaking change** for any code that includes SDK headers directly.

**Update all include directives:**
```cpp
// Before (v0.x):
#include "SMS_STS.h"
#include "SCServo.h"

// After (v1.0):
#include <scservo/SMS_STS.h>
#include <scservo/SCServo.h>
```

**CMake consumers** using `add_subdirectory` or `find_package` and linking against the `SCServo` target only need to update their `#include` directives — no CMakeLists.txt changes are needed on the consumer side.

---

## License

This project is licensed under the MIT License — see the [LICENSE](LICENSE) file for details.

Original SDK copyright © 2024 FTServo / Feetech. Modifications and enhancements copyright © Aditya Kamath (Kamath Robotics).
