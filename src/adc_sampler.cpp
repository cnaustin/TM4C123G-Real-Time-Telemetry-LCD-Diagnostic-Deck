/**
 * @file    adc_sampler.cpp
 * @brief   Bare-metal Timer0A + ADC0 (Sequencer 3) internal die temperature sensor
 *          implementation for the TI TM4C123GH6PM (80 MHz system clock).
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial bare-metal ADC0 SS3 + Timer0A hardware trigger driver.
 */
#include "adc_sampler.h"        // Function prototypes for ADC temperature sampler
#include "tm4c123gh6pm_regs.h"  // Memory-mapped SYSCTL, Timer0, and ADC0 registers
#include "system_clock.h"       // SYSTEM_CLOCK_HZ (80,000,000 Hz)

// ADC0 Sample Sequencer 3 bitmasks (TM4C123GH6PM Datasheet Chapter 13)
constexpr uint32_t ADC_SS3_MASK   = (1U << 3); // Bit 3 controls Sequencer 3 in ACTSS, RIS, ISC
constexpr uint32_t ADC_SSCTL3_IE0 = (1U << 2); // Bit 2: Assert raw interrupt flag (INR3) on sample
constexpr uint32_t ADC_SSCTL3_END0= (1U << 1); // Bit 1: Mark this sample as end of sequence
constexpr uint32_t ADC_SSCTL3_TS0 = (1U << 3); // Bit 3: Read internal die temperature sensor

/**
 * @brief Configures ADC0 Sequencer 3 and starts Timer0A periodic hardware triggers.
 */
void AdcTemp_InitTimerTriggered(uint32_t sampleRateHz) {
    if (sampleRateHz == 0U)
        sampleRateHz = 1U;

    // 1. Enable clock gating for ADC0 (bit 0) and Timer0 (bit 0)
    SYSCTL_RCGCADC   |= (1U << 0);
    SYSCTL_RCGCTIMER |= (1U << 0);

    // Wait until both ADC0 and Timer0 clocks stabilize before touching their registers
    while ((SYSCTL_PRADC & (1U << 0)) == 0U) {}
    while ((SYSCTL_PRTIMER & (1U << 0)) == 0U) {}

    // 2. Disable ADC0 Sample Sequencer 3 (clear ASEN3 = bit 3) during configuration
    ADC0_ACTSS &= ~ADC_SS3_MASK;

    // 3. Select Timer Trigger (0x5) for Sequencer 3 in Event Multiplexer (EM3 = bits [15:12])
    ADC0_EMUX = (ADC0_EMUX & ~(0x0FU << 12)) | (0x05U << 12);

    // 4. Enable 16x hardware oversampling (SAC = 0x4 -> 2^4 = 16 samples averaged per result)
    ADC0_SAC = 0x04U;

    // 5. Configure Sequencer 3 control register:
    //    TS0 (bit 3) = 1 -> Select internal temperature sensor instead of external AIN pin
    //    IE0 (bit 2) = 1 -> Set INR3 flag in ADC0_RIS when conversion completes
    //    END0 (bit 1) = 1 -> Single-sample sequence ends after sample 0
    ADC0_SSCTL3 = ADC_SSCTL3_TS0 | ADC_SSCTL3_IE0 | ADC_SSCTL3_END0;

    // 6. Clear any stale conversion-complete flag and re-enable Sequencer 3 (ASEN3 = bit 3)
    ADC0_ISC = ADC_SS3_MASK;
    ADC0_ACTSS |= ADC_SS3_MASK;

    // 7. Configure Timer0A as a 32-bit periodic down-counter with ADC trigger output:
    TIMER0_CTL &= ~(1U << 0);                          // Disable Timer0A (TAEN = 0) during setup
    TIMER0_CFG = 0x00000000U;                          // 32-bit timer mode (combines Timer A + B)
    TIMER0_TAMR = 0x00000002U;                         // Periodic timer mode (counts down & reloads)
    TIMER0_TAILR = (SYSTEM_CLOCK_HZ / sampleRateHz) - 1U; // Load ticks for desired sample rate
    TIMER0_ICR = (1U << 0);                            // Clear any prior timeout flag (TATOCINT)
    TIMER0_CTL |= (1U << 5) | (1U << 0);               // Set TAOTE (bit 5: ADC trigger) & TAEN (bit 0)
}

/**
 * @brief Polls ADC0 Sequencer 3 completion flag (INR3) without blocking.
 */
bool AdcTemp_TryReadRaw(uint16_t& outRawCode) {
    // Check Raw Interrupt Status bit 3 (INR3); return false if Timer0A hasn't triggered yet
    if ((ADC0_RIS & ADC_SS3_MASK) == 0U) {
        return false;
    }

    // Read 12-bit conversion result (bits [11:0]) from Sequencer 3 FIFO
    outRawCode = static_cast<uint16_t>(ADC0_SSFIFO3 & 0x0FFFU);

    // Acknowledge and clear INR3 flag by writing 1 to bit 3 of ADC0_ISC
    ADC0_ISC = ADC_SS3_MASK;
    return true;
}

/**
 * @brief Converts 12-bit ADC0 temperature code to Celsius using hardware FPU math.
 *        Formula (TM4C123GH6PM Datasheet Eq. 13-1): Temp_C = 147.5 - ((75 * 3.3 * CODE) / 4096)
 */
float AdcTemp_RawToCelsius(uint16_t rawCode) {
    float code = static_cast<float>(rawCode);
    return 147.5f - ((75.0f * 3.3f * code) / 4096.0f);
}