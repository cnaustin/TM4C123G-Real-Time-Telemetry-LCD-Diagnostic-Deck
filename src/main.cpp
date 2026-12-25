/**
 * @file    main.cpp
 * @brief   Bare-metal Timer0A + ADC0 internal core temperature telemetry stream
 *          over 115,200-baud UART0 for the TI TM4C123GH6PM LaunchPad.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.2.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial 80 MHz PLL bring-up and PF3 Green LED heartbeat.
 *   - v1.1.0 (12/25/2026): Added 115,200-baud UART0 serial stream and 'b' Blue LED toggle.
 *   - v1.2.0 (12/25/2026): Integrated hardware-triggered Timer0A + ADC0 internal die
 *                          temperature telemetry (1 Hz sampling, °C/°F + raw 12-bit hex).
 */

#include "tm4c123gh6pm_regs.h" // Memory-mapped register definitions
#include "system_clock.h"       // 80 MHz PLL initialization
#include "uart_stream.h"        // 115,200-baud UART0 serial output & RX polling
#include "adc_sampler.h"        // Hardware-triggered Timer0A + ADC0 temperature driver

// Helper to print a floating-point temperature with 1 decimal place (e.g., 27.4) without printf
static void Uart0_WriteTempTenths(float tempVal) {
    int32_t tenths = static_cast<int32_t>(tempVal * 10.0f + (tempVal >= 0.0f ? 0.5f : -0.5f));
    if (tenths < 0) {
        Uart0_WriteChar('-');
        tenths = -tenths;
    }
    Uart0_WriteInt(tenths / 10);
    Uart0_WriteChar('.');
    Uart0_WriteInt(tenths % 10);
}

int main() {
    // 1. Switch system clock to crystal-locked 80 MHz PLL
    SystemClock_Init80MHz();

    // 2. Enable GPIO Port F for onboard RGB LEDs (PF1=Red, PF2=Blue, PF3=Green)
    SYSCTL_RCGCGPIO |= (1U << 5);
    while ((SYSCTL_PRGPIO & (1U << 5)) == 0U) {}
    GPIO_PORTF_DIR |= 0x0EU;
    GPIO_PORTF_DEN |= 0x0EU;

    // 3. Initialize 115,200-baud UART0 and print telemetry header
    Uart0_Init115200();
    Uart0_WriteLine("");
    Uart0_WriteLine("==========================================================");
    Uart0_WriteLine(" TM4C123G Telemetry Deck v0.3 | Timer0A + ADC0 Core Temp");
    Uart0_WriteLine(" Sampling @ 1 Hz (16x Avg) | Press 'b' to toggle Blue LED");
    Uart0_WriteLine("==========================================================");

    // 4. Start hardware-triggered Timer0A + ADC0 sampling at 1 Hz (1 sample per second)
    AdcTemp_InitTimerTriggered(1U);

    uint32_t sampleNum = 0U;
    float peakTempC = -100.0f;

    // 5. Event-driven superloop: reacts immediately whenever Timer0A triggers an ADC sample
    while (true) {
        uint16_t rawAdc = 0U;
        if (AdcTemp_TryReadRaw(rawAdc)) {
            ++sampleNum;
            float tempC = AdcTemp_RawToCelsius(rawAdc);
            float tempF = (tempC * 1.8f) + 32.0f;

            if (tempC > peakTempC)
                peakTempC = tempC;

            // Toggle Green LED (PF3) on each hardware-triggered ADC sample
            GPIO_PORTF_DATA ^= (1U << 3);

            // Stream formatted telemetry frame over UART0
            Uart0_WriteString("[SAMPLE ");
            Uart0_WriteInt(static_cast<int32_t>(sampleNum));
            Uart0_WriteString("] ADC0: 0x");
            Uart0_WriteHex16(rawAdc);
            Uart0_WriteString(" | Core Temp: ");
            Uart0_WriteTempTenths(tempC);
            Uart0_WriteString(" C (");
            Uart0_WriteTempTenths(tempF);
            Uart0_WriteString(" F) | Peak: ");
            Uart0_WriteTempTenths(peakTempC);
            Uart0_WriteLine(" C");
        }

        // Non-blocking check for incoming Tera Term keystrokes ('b' toggles Blue LED)
        char rxChar = '\0';
        if (Uart0_TryReadChar(rxChar)) {
            if (rxChar == 'b' || rxChar == 'B') {
                GPIO_PORTF_DATA ^= (1U << 2);
                Uart0_WriteLine("  -> Toggled Blue LED (PF2)");
            }
        }
    }
}