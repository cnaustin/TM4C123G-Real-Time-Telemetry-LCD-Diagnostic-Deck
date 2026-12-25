/**
 * @file    tm4c123gh6pm_regs.h
 * @brief   Bare-metal memory-mapped hardware register definitions for the
 *          Texas Instruments TM4C123GH6PM (ARM Cortex-M4F) microcontroller.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial custom register map for Cortex-M4 FPU/SysTick,
 *                          System Control (SYSCTL), GPIO Port B, and GPIO Port F.
 */

#pragma once
#include <cstdint>

// Dereferences a 32-bit memory-mapped hardware register address as volatile
#define REG32(addr) (*reinterpret_cast<volatile uint32_t*>(addr))

// ARM Cortex-M4F Core Peripherals (Private Peripheral Bus: 0xE000E000)
#define SCB_CPAC         REG32(0xE000ED88U) // Coprocessor Access Control (FPU enable)
#define NVIC_ST_CTRL     REG32(0xE000E010U) // SysTick Control and Status
#define NVIC_ST_RELOAD   REG32(0xE000E014U) // SysTick Reload Value (24-bit)
#define NVIC_ST_CURRENT  REG32(0xE000E018U) // SysTick Current Value

// System Control (SYSCTL: Base 0x400FE000) — Clock Tree & Peripheral Gating
#define SYSCTL_RIS       REG32(0x400FE050U) // Raw Interrupt Status (Bit 6 = PLLLRIS)
#define SYSCTL_RCC       REG32(0x400FE060U) // Run-Mode Clock Configuration
#define SYSCTL_RCC2      REG32(0x400FE070U) // Run-Mode Clock Configuration 2
#define SYSCTL_RCGCTIMER REG32(0x400FE604U) // Timer Run-Mode Clock Gating
#define SYSCTL_RCGCGPIO  REG32(0x400FE608U) // GPIO Run-Mode Clock Gating
#define SYSCTL_RCGCUART  REG32(0x400FE618U) // UART Run-Mode Clock Gating
#define SYSCTL_RCGCADC   REG32(0x400FE638U) // ADC Run-Mode Clock Gating
#define SYSCTL_PRGPIO    REG32(0x400FEA08U) // GPIO Peripheral Ready Status

// GPIO Port F (APB Base 0x40025000) — RGB LEDs (PF1..PF3) & Switches (PF4, PF0)
#define GPIO_PORTF_DATA  REG32(0x400253FCU) // Port F Data Register (all 8 pins unmasked)
#define GPIO_PORTF_DIR   REG32(0x40025400U) // Port F Data Direction
#define GPIO_PORTF_PUR   REG32(0x40025510U) // Port F Weak Pull-Up Select
#define GPIO_PORTF_DEN   REG32(0x4002551CU) // Port F Digital Enable
#define GPIO_PORTF_LOCK  REG32(0x40025520U) // Port F Lock Register
#define GPIO_PORTF_CR    REG32(0x40025524U) // Port F Commit Register

// GPIO Port B (APB Base 0x40005000) — 1602A 4-Bit Parallel LCD (PB0..PB5)
#define GPIO_PORTB_DATA  REG32(0x400053FCU) // Port B Data Register (all 8 pins unmasked)
#define GPIO_PORTB_DIR   REG32(0x40005400U) // Port B Data Direction
#define GPIO_PORTB_DEN   REG32(0x4000551CU) // Port B Digital Enable