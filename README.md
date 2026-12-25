# TM4C123G Real-Time Telemetry & Diagnostic Deck

[![Platform](https://img.shields.io/badge/Platform-TI%20TM4C123GXL-red)](#hardware-pinout--wiring)
[![Core](https://img.shields.io/badge/Core-ARM%20Cortex--M4F%20%40%2080MHz-blue)](#architecture-overview)
[![Language](https://img.shields.io/badge/Language-Bare--Metal%20C%2FC%2B%2B-00599C)](#key-features)
[![License](https://img.shields.io/badge/License-MIT-green)](LICENSE)

A deterministic, bare-metal embedded telemetry hub built on the **Texas Instruments Tiva C Series TM4C123GXL LaunchPad**. It samples high-speed analog and internal thermal sensors via hardware-triggered ADC pipelines, streams structured telemetry frames to a Windows desktop dashboard over USB UART.

---

## Architecture Overview

```mermaid
flowchart TD
    subgraph Sensors ["1. Internal Thermal & Analog Inputs"]
        direction LR
        INT_TEMP["<b>Internal Core Temp Sensor</b><br/>ADC0 Sequencer 3 (TS0)"]
        EXT_AIN["<b>Optional External Analog</b><br/>PE3 (AIN0) & PE2 (AIN1)"]
    end

    subgraph MCU ["2. TM4C123GH6PM MCU (ARM Cortex-M4F @ 80 MHz)"]
        direction TB
        TIMER["<b>Timer0A Periodic Trigger</b><br/>32-Bit Deterministic Tick (1 Hz)"]
        ADC["<b>12-Bit ADC0</b><br/>16x Hardware Oversampling"]
        FPU["<b>Cortex-M4F Hardware FPU</b><br/>Live °C / °F & Peak Calculation"]
        UART["<b>UART0 TX/RX Engine</b><br/>115,200 Baud / ICDI Bridge"]
        LED["<b>On-Board RGB LED UI</b><br/>PF2 Blue (RX), PF3 Green (Sample)"]

        TIMER -->|"Hardware Trigger"| ADC
        ADC -->|"Conversion Complete"| FPU
        FPU --> UART
        FPU -->|"Pulse Heartbeat"| LED
        UART -->|"RX Command ('b')"| LED
    end

    subgraph Outputs ["3. Host PC & On-Board Status"]
        direction LR
        RGB["<b>On-Board RGB LEDs</b><br/>PF2 (Blue) & PF3 (Green)"]
        PC["<b>Host PC Applications</b><br/>Tera Term & .NET 8 WinForms Plotter"]
    end

    INT_TEMP --> ADC
    EXT_AIN --> ADC
    LED --> RGB
    UART -->|"USB Virtual COM"| PC
```

---

## Key Features

* **Deterministic Hardware Sampling:** Uses `Timer0A` to trigger 12-bit `ADC0` conversions at a rock-solid 100 Hz without CPU polling overhead.
* **Multi-Page Local UI:** Press **SW1 (`PF4`)** or **SW2 (`PF0`)** on the LaunchPad to cycle between live sensor values, min/max peak hold, and raw hex register diagnostics.
* **Zero-Jitter Serial Streaming (`uart_stream.h` / `uart_stream.cpp`):** Implements a bare-metal `UART0` driver (`115200 8-N-1`) over the LaunchPad's onboard ICDI Virtual COM Port (`PA0`/`PA1`) with hardware 16-byte TX/RX FIFOs, non-blocking RX command polling (e.g., pressing `b` to toggle the Blue LED), and lightweight integer/hex formatters without `stdio` `printf` bloat.
* **100% Bare-Metal:** No bloated middleware—written directly against TM4C123GH6PM datasheet register addresses for full transparency and easy porting.

---

## Hardware Pinout & Wiring

| :--- | :--- | :--- | :--- |
| **GND** | Ground | LCD Pins 1 (`VSS`), 5 (`RW`), 16 (`K`) | Tie `RW` low for write-only mode |
| **VBUS (+5V)** | 5V USB Power | LCD Pins 2 (`VDD`), 15 (`A`) | Use 220Ω resistor on backlight anode (`A`) |
| **PE3 (`AIN0`)** | 12-Bit ADC Input | External Analog Signal (0–3.3V) | Optional potentiometer or analog sensor |
| **PA0 / PA1** | `UART0` RX / TX | On-Board ICDI USB Bridge | Appears as Virtual COM Port on Windows |


---

## Repository Structure

```text
|-- docs/                                    # Captured telemetry logs and project documentation
|   +-- TM4C123G_Telemetry_20261225_080005.csv # Sample exported CSV core temperature session log
|-- Images/                                  # Setup, hardware bring-up, and desktop plotter screenshots
|   |-- Baud rate.png                        # Tera Term 115,200 baud (8-N-1) serial port settings
|   |-- LED.jpg                              # v0.1 hardware bring-up: 1 Hz Green LED (PF3) heartbeat
|   |-- Stellaris Virtual Serial COM Port.png # Selecting the LaunchPad Virtual COM port
|   |-- Telemetry Plotter.png                # v1.0 Windows Forms real-time temperature plotter UI
|   |-- Timer0A ADC Core Temp.png            # v0.3 live Timer0A + ADC0 internal core temperature output
|   |-- TM4C123G Telemetry Deck.png          # Live 80 MHz UART0 heartbeat and RX echo output
|   +-- UART.jpg                             # v0.2 hardware verification: Blue LED (PF2) toggled via RX
|-- inc/                                     # Hardware abstraction and register headers
|   |-- system_clock.h                       # 80 MHz PLL clock and SysTick delay declarations
|   |-- tm4c123gh6pm_regs.h                  # Bare-metal memory-mapped register definitions
|   |-- adc_sampler.h                        # Hardware-triggered Timer0A + ADC0 core temperature API
|   +-- uart_stream.h                        # 115,200-baud UART0 serial telemetry & RX command API
|-- src/                                     # Bare-metal C++ implementation and startup vector table
|   |-- main.cpp                             # Main telemetry superloop, LED heartbeat, and RX handler
|   |-- startup_tm4c123g.cpp                 # Cortex-M4F vector table, FPU setup, and Reset_Handler
|   |-- system_clock.cpp                     # 16 MHz crystal + 400 MHz PLL (/5 = 80 MHz) driver
|   |-- adc_sampler.cpp                      # Timer0A periodic trigger + ADC0 SS3 (16x avg) driver
|   +-- uart_stream.cpp                      # Bare-metal UART0 FIFO driver and integer/hex formatters
|-- tools/                                   # Host PC companion applications
|   +-- TelemetryPlotter/                    # .NET 8 Windows Forms live plotter & CSV exporter
|       |-- MainForm.cs                      # Serial parser, GDI+ strip-chart renderer, and CSV export
|       |-- Program.cs                       # WinForms application entry point
|       +-- TelemetryPlotter.csproj          # .NET 8 Windows Forms project configuration
|-- Makefile                                 # ARM GCC build script (arm-none-eabi-gcc)
|-- tm4c123gh6pm.ld                          # GNU linker script (256 KB Flash, 32 KB SRAM)
|-- LICENSE                                  # MIT License
+-- README.md
```

---

## Quick Start

### 1. Prerequisites
* **Toolchain:** `arm-none-eabi-gcc` (or TI Code Composer Studio)
* **Flasher:** [OpenOCD](https://openocd.org) or [LM Flash Programmer](https://https://ti.com)

### 2. Build & Flash
```bash
# Clone the repository
git clone https://github.com/cnaustin/TM4C123G-Real-Time-Telemetry-LCD-Diagnostic-Deck.git
cd TM4C123G-Real-Time-Telemetry-LCD-Diagnostic-Deck

# Compile firmware binary
make all

# Flash to TM4C123G LaunchPad over ICDI USB
make flash
```

### 3. View Serial Output (Tera Term Setup)

The `uart_stream.h` and `uart_stream.cpp` modules configure `UART0` (`PA0`/`PA1`) at **115,200 baud (8-N-1)** over the LaunchPad's onboard ICDI USB bridge, streaming periodic heartbeat frames and listening for single-character PC commands (such as pressing `b` to toggle the onboard Blue LED on `PF2`).

1. **Select the Stellaris Virtual Serial Port:** Open Tera Term, choose **Serial**, and select **Stellaris Virtual Serial Port (COMx)** from the port list:

   ![Stellaris Virtual Serial COM Port Selection](<Images/Stellaris Virtual Serial COM Port.png>)

2. **Set the Baud Rate to 115,200 (8-N-1):** Open **Setup → Serial port...**, set **Speed** to `115200` (8 bit data, none parity, 1 stop bit, no flow control), and click **New setting**:

   ![Tera Term 115200 Baud Rate Configuration](<Images/Baud rate.png>)

3. **Press RESET on the LaunchPad:** Press the physical **RESET** button on the board to view the startup banner and live streaming telemetry ticks:

   ![TM4C123G Telemetry Deck Live Serial Output](<Images/TM4C123G Telemetry Deck.png>)

---

## Hardware Bring-Up & Verification

### 1. `v0.1` — 80 MHz PLL Clock & Green LED (`PF3`) Heartbeat
Verifies the bare-metal Cortex-M4F startup vector table, hardware FPU initialization, and 80 MHz PLL clock lock by toggling the onboard Green LED (`PF3`) at 1 Hz (500 ms ON, 500 ms OFF):

![TM4C123GXL Green LED Heartbeat](Images/LED.jpg)

### 2. `v0.2` — `UART0` Two-Way Serial & Blue LED (`PF2`) RX Toggle
Verifies 115,200-baud `UART0` transmit/receive over the onboard ICDI Virtual COM Port by streaming live heartbeat ticks to Tera Term and toggling the onboard Blue LED (`PF2`) upon receiving `'b'`:

![TM4C123GXL UART0 Blue LED Toggle](Images/UART.jpg)

### 3. `v0.3` — Hardware-Triggered `Timer0A` + `ADC0` Internal Core Temperature Stream
Uses 32-bit periodic `Timer0A` (1 Hz) to hardware-trigger `ADC0` Sample Sequencer 3 with 16x hardware oversampling (`ADC0_SAC = 0x4`), converting the 12-bit die temperature code to °C and °F via the Cortex-M4F hardware FPU and streaming live readings with peak tracking to Tera Term:

![Timer0A ADC0 Internal Core Temperature Output](<Images/Timer0A ADC Core Temp.png>)

### 4. `v1.0` — Windows Desktop Telemetry Plotter & CSV Exporter (`.NET 8 WinForms`)
Connects directly to the LaunchPad's **Stellaris Virtual Serial Port** at 115,200 baud, plots live °C / °F core temperature curves via hardware-accelerated GDI+, provides remote Blue LED (`'b'`) control, and exports timestamped sessions to CSV (see [sample CSV log](docs/TM4C123G_Telemetry_20261225_080005.csv)):

```bash
dotnet run --project tools/TelemetryPlotter
```

![TM4C123G Windows Desktop Telemetry Plotter](<Images/Telemetry Plotter.png>)

---

## Roadmap
- [x] `v0.1` — Bare-metal 80 MHz PLL clock, Cortex-M4F startup vector table, and 1 Hz Green LED (`PF3`) heartbeat test
- [x] `v0.2` — 115,200-baud `UART0` two-way serial stream and Blue LED (`PF2`) RX toggle test over ICDI Virtual COM
- [x] `v0.3` — Hardware-triggered `Timer0A` + `ADC0` internal core temperature sensor sampler
- [x] `v1.0` — Windows desktop telemetry plotter & CSV exporter
---

## Credits & Acknowledgments

* **Author:** [Christina Austin](https://github.com/cnaustin) (`@cnaustin`)
* **Silicon & Reference Manuals:** [Texas Instruments](https://https://ti.com) — *TM4C123GH6PM Microcontroller Datasheet* and TivaWare Peripheral Driver Library reference.
* **Open-Source Toolchain & Utilities:**
  * [Arm GNU Toolchain (`arm-none-eabi-gcc`)](https://https://arm.com) for bare-metal Cortex-M4F compilation.
  * [`lm4tools` (`lm4flash`)](https://github.com/utzig/lm4tools) and OpenOCD for ICDI USB firmware flashing and debugging.
  * [KiCad EDA](https://www.kicad.org) for schematic capture and hardware documentation.

---

## License

This project is licensed under the **MIT License** — see the [LICENSE](LICENSE) file for details.
