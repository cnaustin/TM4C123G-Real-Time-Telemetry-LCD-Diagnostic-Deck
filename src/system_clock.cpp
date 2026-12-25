/**
 * @file    system_clock.cpp
 * @brief   80 MHz PLL system clock configuration and hardware SysTick delay
 *          routines for the TI TM4C123GH6PM (ARM Cortex-M4F).
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.1
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial 80 MHz PLL setup and SysTick microsecond/millisecond delays.
 *   - v1.0.1 (12/25/2026): Cleared MOSCDIS (bit 0 in SYSCTL_RCC) to enable the 16 MHz external crystal.
 */

#include "system_clock.h"
#include "tm4c123gh6pm_regs.h"

void SystemClock_Init80MHz() {
    // 1. Enable RCC2 override (USERCC2 = bit 31) and bypass PLL (BYPASS2 = bit 11)
    SYSCTL_RCC2 |= (1U << 31) | (1U << 11);

    // 2. Enable Main Oscillator (clear MOSCDIS = bit 0) and select 16 MHz crystal (XTAL = 0x15)
    SYSCTL_RCC = (SYSCTL_RCC & ~((0x1FU << 6) | 0x01U)) | (0x15U << 6);

    // 3. Select Main Oscillator source (OSCSRC2 = 0b000) and power up PLL (clear PWRDN2 = bit 13)
    SYSCTL_RCC2 &= ~((0x07U << 4) | (1U << 13));

    // 4. Enable 400 MHz PLL output path (DIV400 = bit 30)
    SYSCTL_RCC2 |= (1U << 30);

    // 5. Set 7-bit divider field (bits 28:22) to 4 -> 400 MHz / (4 + 1) = 80 MHz
    SYSCTL_RCC2 = (SYSCTL_RCC2 & ~(0x7FU << 22)) | (4U << 22);

    // 6. Spin until hardware sets PLL Lock Raw Interrupt Status (PLLLRIS = bit 6)
    while ((SYSCTL_RIS & (1U << 6)) == 0U) {}

    // 7. Engage 80 MHz PLL by clearing BYPASS2 (bit 11)
    SYSCTL_RCC2 &= ~(1U << 11);
}

void DelayMicroseconds(uint32_t us) {
    if (us == 0U)
        return;

    NVIC_ST_CTRL = 0U;                 // Disable SysTick during setup
    NVIC_ST_RELOAD = (us * 80U) - 1U;  // 80 cycles per us at 80 MHz
    NVIC_ST_CURRENT = 0U;              // Clear current counter and COUNT flag
    NVIC_ST_CTRL = 0x05U;              // Enable SysTick with 80 MHz core clock

    while ((NVIC_ST_CTRL & (1U << 16)) == 0U) {} // Wait for COUNT flag
    NVIC_ST_CTRL = 0U;                 // Stop SysTick
}

void DelayMilliseconds(uint32_t ms) {
    while (ms-- > 0U)
        DelayMicroseconds(1000U);
}