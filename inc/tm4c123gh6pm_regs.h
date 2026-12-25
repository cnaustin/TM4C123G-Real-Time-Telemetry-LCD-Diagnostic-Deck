/**
 * @file    tm4c123gh6pm_regs.h
 * @brief   Bare-metal memory-mapped hardware register definitions for the
 *          Texas Instruments TM4C123GH6PM (ARM Cortex-M4F) microcontroller.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.2.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial custom register map for Cortex-M4 FPU/SysTick,
 *                          System Control (SYSCTL), GPIO Port B, and GPIO Port F.
 *   - v1.1.0 (12/25/2026): Added GPIO Port A and UART0 registers for 115,200-baud ICDI serial.
 *   - v1.2.0 (12/25/2026): Added Timer0A and ADC0 (Sample Sequencer 3) registers for
 *                          hardware-triggered internal temperature sampling.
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
#define SYSCTL_PRTIMER   REG32(0x400FEA04U) // Timer Peripheral Ready Status
#define SYSCTL_PRGPIO    REG32(0x400FEA08U) // GPIO Peripheral Ready Status
#define SYSCTL_PRUART    REG32(0x400FEA18U) // UART Peripheral Ready Status
#define SYSCTL_PRADC     REG32(0x400FEA38U) // ADC Peripheral Ready Status

// GPIO Port A (APB Base 0x40004000) — UART0 Virtual COM Port (PA0 = U0RX, PA1 = U0TX)
#define GPIO_PORTA_AFSEL REG32(0x40004420U) // Port A Alternate Function Select
#define GPIO_PORTA_DEN   REG32(0x4000451CU) // Port A Digital Enable
#define GPIO_PORTA_AMSEL REG32(0x40004528U) // Port A Analog Mode Select
#define GPIO_PORTA_PCTL  REG32(0x4000452CU) // Port A Port Control (mux peripheral signals)

// GPIO Port B (APB Base 0x40005000) — 1602A 4-Bit Parallel LCD (PB0..PB5)
#define GPIO_PORTB_DATA  REG32(0x400053FCU) // Port B Data Register (all 8 pins unmasked)
#define GPIO_PORTB_DIR   REG32(0x40005400U) // Port B Data Direction
#define GPIO_PORTB_DEN   REG32(0x4000551CU) // Port B Digital Enable

// GPIO Port F (APB Base 0x40025000) — RGB LEDs (PF1..PF3) & Switches (PF4, PF0)
#define GPIO_PORTF_DATA  REG32(0x400253FCU) // Port F Data Register (all 8 pins unmasked)
#define GPIO_PORTF_DIR   REG32(0x40025400U) // Port F Data Direction
#define GPIO_PORTF_PUR   REG32(0x40025510U) // Port F Weak Pull-Up Select
#define GPIO_PORTF_DEN   REG32(0x4002551CU) // Port F Digital Enable
#define GPIO_PORTF_LOCK  REG32(0x40025520U) // Port F Lock Register
#define GPIO_PORTF_CR    REG32(0x40025524U) // Port F Commit Register

// UART0 (Base 0x4000C000) — 115,200 Baud Serial Bridge over ICDI USB
#define UART0_DR         REG32(0x4000C000U) // UART0 Data Register (TX/RX FIFO)
#define UART0_FR         REG32(0x4000C018U) // UART0 Flag Register (TXFF, RXFE, BUSY)
#define UART0_IBRD       REG32(0x4000C024U) // UART0 Integer Baud-Rate Divisor
#define UART0_FBRD       REG32(0x4000C028U) // UART0 Fractional Baud-Rate Divisor
#define UART0_LCRH       REG32(0x4000C02CU) // UART0 Line Control (8-N-1, FIFO enable)
#define UART0_CTL        REG32(0x4000C030U) // UART0 Control Register (UARTEN, TXE, RXE)
#define UART0_CC         REG32(0x4000C0FCU) // UART0 Clock Configuration (0 = System Clock)

// Timer0 (Base 0x40030000) — 32-Bit Periodic Hardware Trigger for ADC0
#define TIMER0_CTL       REG32(0x4003000CU) // GPTM Control (TAEN, TAOTE ADC trigger enable)
#define TIMER0_CFG       REG32(0x40030000U) // GPTM Configuration (0x0 = 32-bit timer mode)
#define TIMER0_TAMR      REG32(0x40030004U) // GPTM Timer A Mode (0x2 = Periodic mode)
#define TIMER0_TAILR     REG32(0x40030028U) // GPTM Timer A Interval Load (reload ticks)
#define TIMER0_ICR       REG32(0x40030024U) // GPTM Interrupt Clear Register

// ADC0 (Base 0x40038000) — 12-Bit ADC & Internal Temperature Sensor (Sequencer 3)
#define ADC0_ACTSS       REG32(0x40038000U) // ADC Active Sample Sequencer (Bit 3 = ASEN3)
#define ADC0_RIS         REG32(0x40038004U) // ADC Raw Interrupt Status (Bit 3 = INR3)
#define ADC0_ISC         REG32(0x4003800CU) // ADC Interrupt Status and Clear (Bit 3 = IN3)
#define ADC0_EMUX        REG32(0x40038014U) // ADC Event Multiplexer Select (0x5 = Timer)
#define ADC0_SAC         REG32(0x40038030U) // ADC Sample Averaging Control (0x4 = 16x avg)
#define ADC0_SSCTL3      REG32(0x400380A4U) // ADC Sample Sequence Control 3 (TS0, IE0, END0)
#define ADC0_SSFIFO3     REG32(0x400380A8U) // ADC Sample Sequence Result FIFO 3 (12-bit data)