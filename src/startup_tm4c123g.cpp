/**
 * @file    startup_tm4c123g.cpp
 * @brief   Cortex-M4F interrupt vector table and bare-metal Reset_Handler startup
 *          sequence for the TI TM4C123GH6PM microcontroller.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial Cortex-M4F vector table at 0x00000000, hardware FPU
 *                          enable, .data/.bss SRAM initialization, and C++ constructor runner.
 */

#include <cstdint>
#include "tm4c123gh6pm_regs.h"

extern "C" uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss;
extern "C" void (*__init_array_start[])(), (*__init_array_end[])();
int main();

extern "C" void Reset_Handler();
extern "C" void Default_Handler() {
    while (true) {}
}

extern "C" void NMI_Handler()       __attribute__((weak, alias("Default_Handler")));
extern "C" void HardFault_Handler() __attribute__((weak, alias("Default_Handler")));
extern "C" void SysTick_Handler()   __attribute__((weak, alias("Default_Handler")));
extern "C" void ADC0SS3_Handler()   __attribute__((weak, alias("Default_Handler")));
extern "C" void Timer0A_Handler()   __attribute__((weak, alias("Default_Handler")));
extern "C" void UART0_Handler()     __attribute__((weak, alias("Default_Handler")));

using IsrFunc = void (*)();
__attribute__((section(".isr_vector"), used))
const IsrFunc vectorTable[] = {
    reinterpret_cast<IsrFunc>(&_estack), Reset_Handler, NMI_Handler, HardFault_Handler,
    Default_Handler, Default_Handler, Default_Handler, nullptr, nullptr, nullptr, nullptr,
    Default_Handler, Default_Handler, nullptr, Default_Handler, SysTick_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    UART0_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
    Default_Handler, Default_Handler, ADC0SS3_Handler, Default_Handler, Timer0A_Handler
};

extern "C" void Reset_Handler() {
    // Enable Cortex-M4F Hardware Floating-Point Unit (CP10 & CP11 Full Access)
    SCB_CPAC |= (0x0FU << 20);
    __asm volatile ("dsb");
    __asm volatile ("isb");

    // Copy initialized .data variables from Flash to SRAM
    uint32_t *src = &_sidata, *dst = &_sdata;
    while (dst < &_edata) *dst++ = *src++;

    // Zero-initialize .bss section in SRAM
    for (dst = &_sbss; dst < &_ebss; ) *dst++ = 0U;

    // Run global C++ static constructors
    for (auto ctor = __init_array_start; ctor < __init_array_end; ++ctor) (*ctor)();

    main();
    while (true) {}
}