/**
 * @file    system_clock.h
 * @brief   Public interface for 80 MHz PLL system clock configuration and SysTick
 *          microsecond/millisecond delay functions on the TI TM4C123GH6PM.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial custom clock and SysTick delay declarations.
 */

#pragma once
#include <cstdint>

// Core CPU frequency in Hz after SystemClock_Init80MHz() configures the PLL
constexpr uint32_t SYSTEM_CLOCK_HZ = 80000000U;

void SystemClock_Init80MHz();
void DelayMicroseconds(uint32_t us);
void DelayMilliseconds(uint32_t ms);