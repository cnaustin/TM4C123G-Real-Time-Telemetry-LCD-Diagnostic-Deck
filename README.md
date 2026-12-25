\# TM4C123G Real-Time Telemetry \& LCD Diagnostic Deck



!\[Platform](https://shields.io)

!\[Core](https://shields.io)

!\[Language](https://shields.io)

!\[License](https://shields.io)



A deterministic, bare-metal embedded telemetry hub built on the \*\*Texas Instruments Tiva C Series TM4C123GXL LaunchPad\*\*. It samples high-speed analog and internal thermal sensors via hardware-triggered ADC pipelines, renders live bar graphs and readouts on a \*\*1602A 16x2 LCD\*\*, and streams structured telemetry frames to a Windows desktop dashboard over USB UART.



\---



\## Architecture Overview



```mermaid

flowchart LR

&#x20;   subgraph Sensors \["Analog \& Environmental Inputs"]

&#x20;       INT\_TEMP\["Internal Core Temp Sensor\\n(ADC0 Sequencer 3)"]

&#x20;       EXT\_AIN\["External Analog Sensors\\n(PE3 / AIN0, PE2 / AIN1)"]

&#x20;   end



&#x20;   subgraph MCU \["TM4C123GPM (ARM Cortex-M4F @ 80 MHz)"]

&#x20;       TIMER\["Timer0A Periodic Trigger\\n(100 Hz Deterministic Tick)"]

&#x20;       ADC\["12-Bit ADC0\\nHardware Averaging (16x)"]

&#x20;       RING\["Lock-Free Ring Buffer\\n(SRAM Telemetry Queue)"]

&#x20;       LCD\_DRV\["4-Bit Parallel LCD Driver\\n(SysTick Microsecond Delays)"]

&#x20;       UART\["UART0 TX/RX Engine\\n(115,200 Baud / ICDI Bridge)"]

&#x20;       CLI\["On-Board Button \& RGB UI\\n(PF4/PF0 Mode Switch, PF1-3 LEDs)"]

&#x20;   end



&#x20;   subgraph Outputs \["Local \& Host Displays"]

&#x20;       LCD\["1602A 16x2 Character LCD\\n(Live Metrics + Custom CGRAM Bars)"]

&#x20;       PC\["Host PC Serial / WinForms App\\n(Live Plotting \& CSV Export)"]

&#x20;   end



&#x20;   TIMER -->|"Hardware Trigger"| ADC

&#x20;   INT\_TEMP --> ADC

&#x20;   EXT\_AIN --> ADC

&#x20;   ADC -->|"Conversion ISR"| RING

&#x20;   RING --> LCD\_DRV

&#x20;   RING --> UART

&#x20;   CLI -->|"Switch Display Page"| LCD\_DRV

&#x20;   LCD\_DRV -->|"PB0..PB5"| LCD

&#x20;   UART -->|"USB Virtual COM"| PC

```



\---



\## Key Features



\* \*\*Deterministic Hardware Sampling:\*\* Uses `Timer0A` to trigger 12-bit `ADC0` conversions at a rock-solid 100 Hz without CPU polling overhead.

\* \*\*Custom CGRAM LCD Bar Graphs:\*\* Drives a standard HD44780-compatible 1602A LCD in 4-bit mode with custom character glyphs for live horizontal bar meters.

\* \*\*Multi-Page Local UI:\*\* Press \*\*SW1 (`PF4`)\*\* or \*\*SW2 (`PF0`)\*\* on the LaunchPad to cycle between live sensor values, min/max peak hold, and raw hex register diagnostics.

\* \*\*Zero-Jitter Serial Streaming:\*\* Streams non-blocking telemetry frames over `UART0` (`115200 8-N-1`) for real-time logging or visualization on a PC.

\* \*\*100% Bare-Metal:\*\* No bloated middleware—written directly against TI TivaWare / CMSIS register definitions for full transparency and easy porting.



\---



\## Hardware Pinout \& Wiring



| TM4C123G Pin | Peripheral / Role | 1602A LCD / Sensor Pin | Notes |

| :--- | :--- | :--- | :--- |

| \*\*PB0\*\* | GPIO Output | LCD Pin 4 (`RS`) | Register Select (0 = Command, 1 = Data) |

| \*\*PB1\*\* | GPIO Output | LCD Pin 6 (`E`) | Enable Strobe (Falling-edge latch) |

| \*\*PB2\*\* | GPIO Output | LCD Pin 11 (`D4`) | 4-Bit Data Bus Bit 4 |

| \*\*PB3\*\* | GPIO Output | LCD Pin 12 (`D5`) | 4-Bit Data Bus Bit 5 |

| \*\*PB4\*\* | GPIO Output | LCD Pin 13 (`D6`) | 4-Bit Data Bus Bit 6 |

| \*\*PB5\*\* | GPIO Output | LCD Pin 14 (`D7`) | 4-Bit Data Bus Bit 7 |

| \*\*GND\*\* | Ground | LCD Pins 1 (`VSS`), 5 (`RW`), 16 (`K`) | Tie `RW` low for write-only mode |

| \*\*VBUS (+5V)\*\* | 5V USB Power | LCD Pins 2 (`VDD`), 15 (`A`) | Use 220Ω resistor on backlight anode (`A`) |

| \*\*PE3 (`AIN0`)\*\* | 12-Bit ADC Input | External Analog Signal (0–3.3V) | Optional potentiometer or analog sensor |

| \*\*PA0 / PA1\*\* | `UART0` RX / TX | On-Board ICDI USB Bridge | Appears as Virtual COM Port on Windows |



> \*\*Note on 3.3V Logic to 5V LCD:\*\* When `RW` is tied permanently to `GND`, the 1602A LCD acts strictly as a receiver. Its TTL input high threshold (\\(V\_{IH} \\ge 2.0\\text{V}\\)) safely registers 3.3V signals from the TM4C123G without level shifters.



\---



\## Repository Structure



```text

├── docs/                  # Wiring schematics (KiCad 9.0) and capture screenshots

├── inc/                   # Hardware abstraction headers (lcd\_1602.h, adc\_sampler.h, uart\_stream.h)

├── src/                   # Bare-metal C/C++ implementation and startup vector table

├── tools/                 # Optional PC serial monitor \& CSV logger script

├── Makefile               # ARM GCC build script (arm-none-eabi-gcc)

├── LICENSE                # MIT License

└── README.md

```



\---



\## Quick Start



\### 1. Prerequisites

\* \*\*Toolchain:\*\* `arm-none-eabi-gcc` (or TI Code Composer Studio)

\* \*\*Flasher:\*\* \[LM Flash Programmer](https://ti.com) or `lm4tools` (`lm4flash`)



\### 2. Build \& Flash

```bash

\# Clone the repository

git clone https://github.com

cd TM4C123G-Real-Time-Telemetry-LCD-Diagnostic-Deck



\# Compile firmware binary

make all



\# Flash to TM4C123G LaunchPad over ICDI USB

lm4flash build/telemetry\_deck.bin

```



\### 3. View Serial Output

Open any serial terminal (e.g., Tera Term) on the LaunchPad's \*\*Stellaris Virtual Serial Port\*\* at \*\*115,200 baud (8-N-1)\*\*:

```text

\\$TEL,1042,27.4C,1.65V,PEAK:28.1C\*4A

```



\---



\## Roadmap

\- \[x] `v1.0` — 4-bit 1602A LCD driver, internal die temperature ADC, and 115.2k UART stream

\- \[ ] `v1.1` — Custom CGRAM bar-graph renderer and push-button screen paging

\- \[ ] `v1.2` — I2C (`I2C1` on `PA6`/`PA7`) plug-and-play support for BMP280/MPU6050 sensors

\- \[ ] `v2.0` — Windows desktop telemetry plotter \& CSV exporter



\---



\## Credits \& Acknowledgments



\* \*\*Author:\*\* \[Christina Austin](https://github.com) (`@cnaustin`)

\* \*\*Silicon \& Reference Manuals:\*\* \[Texas Instruments](https://ti.com) — \*TM4C123GH6PM Microcontroller Datasheet\* and TivaWare Peripheral Driver Library headers.

\* \*\*LCD Hardware Architecture:\*\* Hitachi HD44780U / 1602A dot-matrix liquid crystal display controller specification.

\* \*\*Open-Source Toolchain \& Utilities:\*\*

&#x20; \* \[Arm GNU Toolchain (`arm-none-eabi-gcc`)](https://arm.com) for bare-metal Cortex-M4F compilation.

&#x20; \* \[`lm4tools` (`lm4flash`)](https://github.com) for open-source ICDI USB firmware flashing.

&#x20; \* \[KiCad EDA](https://kicad.org) for schematic capture and hardware documentation.



\---



\## License



This project is licensed under the \*\*MIT License\*\* — see the \[LICENSE](LICENSE) file for details.



