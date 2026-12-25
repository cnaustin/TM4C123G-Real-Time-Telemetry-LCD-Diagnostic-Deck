/**
 * @file    adc_sampler.h
 * @brief   Hardware-triggered Timer0A + ADC0 (Sequencer 3) internal core temperature
 *          sampler interface for the TI TM4C123GH6PM microcontroller.
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.0
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial Timer0A periodic trigger + ADC0 internal temperature
 *                          sensor API with 16x hardware oversampling.
 */
#pragma once
#include <cstdint>

/**
 * @brief  Initializes ADC0 Sequencer 3 (internal temperature sensor, 16x hardware
 *         averaging) and configures Timer0A as a periodic hardware trigger.
 * @param  sampleRateHz Sampling frequency in Hz (e.g., 1 Hz = 1 sample/sec, 10 Hz = 10/sec).
 */
void AdcTemp_InitTimerTriggered(uint32_t sampleRateHz);

/**
 * @brief  Non-blocking check for a completed Timer0A-triggered ADC0 conversion.
 * @param  outRawCode Reference receiving the 12-bit ADC result (0..4095).
 * @return true if a fresh sample was read and cleared; false if still waiting for timer tick.
 */
bool AdcTemp_TryReadRaw(uint16_t& outRawCode);

/**
 * @brief  Converts a 12-bit ADC0 temperature sensor code to degrees Celsius using the
 *         Cortex-M4F hardware FPU and the TM4C123GH6PM datasheet formula.
 * @param  rawCode 12-bit ADC conversion result (0..4095).
 * @return Die temperature in degrees Celsius (°C).
 */
float AdcTemp_RawToCelsius(uint16_t rawCode);