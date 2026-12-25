/**
 * @file    main.cpp
 * @brief   Bare-metal 80 MHz PLL system clock verification and 1 Hz RGB LED heartbeat
 *          for the TI TM4C123GH6PM (Tiva C Series TM4C123GXL LaunchPad).
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial bare-metal bring-up verifying 80 MHz PLL lock
 *                          and SysTick millisecond timing via PF3 (Green LED).
 */

#include "tm4c123gh6pm_regs.h"
#include "system_clock.h"

int main() {
    // Switch system clock from default 16 MHz PIOSC to crystal-stabilized 80 MHz PLL
    SystemClock_Init80MHz();

    // Enable Run-Mode Clock Gating for GPIO Port F (bit 5) and wait until ready
    SYSCTL_RCGCGPIO |= (1U << 5);
    while ((SYSCTL_PRGPIO & (1U << 5)) == 0U) {}

    // Configure PF1 (Red), PF2 (Blue), and PF3 (Green) as digital outputs
    GPIO_PORTF_DIR |= 0x0EU;
    GPIO_PORTF_DEN |= 0x0EU;

    // Toggle Green LED (PF3) every 500 ms for a 1 Hz clock-verification heartbeat
    while (true) {
        GPIO_PORTF_DATA ^= (1U << 3);
        DelayMilliseconds(500U);
    }
}