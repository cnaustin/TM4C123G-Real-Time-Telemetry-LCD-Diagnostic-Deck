/**
 * @file    main.cpp
 * @brief   Bare-metal UART0 (115,200 baud) two-way serial telemetry test and 1 Hz
 *          RGB LED heartbeat for the TI TM4C123GH6PM LaunchPad.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.1.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial bare-metal bring-up verifying 80 MHz PLL lock
 *                          and SysTick millisecond timing via PF3 (Green LED).
 *   - v1.1.0 (12/25/2026): Added UART0 115,200-baud telemetry heartbeat frames and
 *                          interactive RX echo / Blue LED (PF2) toggle test.
 *
 * @hardware
 *   - PA0 / PA1 : UART0 RX / TX routed through onboard ICDI Virtual COM Port
 *   - PF2       : Onboard Blue LED  (toggled remotely by sending 'b' over serial)
 *   - PF3       : Onboard Green LED (toggled every 500 ms for 1 Hz heartbeat)
 */
#include "tm4c123gh6pm_regs.h" // Memory-mapped register definitions for TM4C123GH6PM
#include "system_clock.h"       // 80 MHz PLL clock setup and SysTick delay routines
#include "uart_stream.h"        // 115,200-baud UART0 serial driver

/**
 * @brief  Application entry point invoked by Reset_Handler.
 * @return int (never returns in bare-metal firmware)
 */
int main() {
    // 1. Switch system clock from 16 MHz internal PIOSC to crystal-locked 80 MHz PLL
    SystemClock_Init80MHz();

    // 2. Enable Run-Mode Clock Gating for GPIO Port F (bit 5) and wait until ready
    SYSCTL_RCGCGPIO |= (1U << 5);
    while ((SYSCTL_PRGPIO & (1U << 5)) == 0U) {
        // Spin until GPIO Port F peripheral clock stabilizes
    }

    // 3. Configure PF1 (Red), PF2 (Blue), and PF3 (Green) as digital outputs
    GPIO_PORTF_DIR |= 0x0EU;
    GPIO_PORTF_DEN |= 0x0EU;

    // 4. Initialize UART0 on PA0/PA1 at 115,200 baud (8-N-1)
    Uart0_Init115200();

    // 5. Transmit startup banner to Tera Term over the ICDI Virtual COM Port
    Uart0_WriteLine("");
    Uart0_WriteLine("==================================================");
    Uart0_WriteLine(" TM4C123G Telemetry Deck @ 80 MHz | UART0 115200");
    Uart0_WriteLine(" Press 'b' in terminal to toggle Blue LED (PF2)");
    Uart0_WriteLine("==================================================");

    uint32_t tickCount = 0U; // Increments every 500 ms half-period

    // 6. Main superloop: stream telemetry every 500 ms while polling RX without blocking
    while (true) {
        // Toggle Green LED (PF3) every 500 ms for a 1 Hz full-cycle heartbeat
        GPIO_PORTF_DATA ^= (1U << 3);
        bool greenLedOn = ((GPIO_PORTF_DATA & (1U << 3)) != 0U);

        // Format and transmit a structured heartbeat telemetry line
        Uart0_WriteString("[TICK ");
        Uart0_WriteInt(static_cast<int32_t>(tickCount));
        Uart0_WriteString("] Uptime: ");
        Uart0_WriteInt(static_cast<int32_t>(tickCount / 2U));
        Uart0_WriteString("s | Green LED: ");
        Uart0_WriteLine(greenLedOn ? "ON" : "OFF");

        // Wait 500 ms in 10 ms slices so incoming Tera Term keystrokes feel instant
        for (uint8_t slice = 0U; slice < 50U; ++slice) {
            char rxChar = '\0';
            if (Uart0_TryReadChar(rxChar)) {
                Uart0_WriteString("  -> RX Echo: '");
                Uart0_WriteChar(rxChar);
                Uart0_WriteLine("'");

                // Toggle Blue LED (PF2) if user presses 'b' or 'B'
                if (rxChar == 'b' || rxChar == 'B') {
                    GPIO_PORTF_DATA ^= (1U << 2);
                }
            }
            DelayMilliseconds(10U);
        }

        ++tickCount;
    }
}