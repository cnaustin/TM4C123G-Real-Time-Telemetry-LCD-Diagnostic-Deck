/**
 * @file    uart_stream.h
 * @brief   Bare-metal UART0 serial telemetry driver interface (115,200 baud 8-N-1)
 *          routed over the TM4C123GXL LaunchPad ICDI Virtual COM Port (PA0/PA1).
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.1
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial UART0 initialization, character/string TX, and
 *                          integer/hex formatting declarations.
 *   - v1.0.1 (12/25/2026): Expanded header documentation and parameter comments.
 */
#pragma once

#include <cstdint> // Fixed-width integer types (int32_t, uint16_t)

/**
 * @brief Configures UART0 on GPIO Port A (PA0 = U0RX, PA1 = U0TX) for 115,200 baud,
 *        8 data bits, no parity, 1 stop bit (8-N-1) using the 80 MHz system clock.
 */
void Uart0_Init115200();

/**
 * @brief  Transmits a single ASCII byte over UART0 (blocks if the 16-byte TX FIFO is full).
 * @param  ch The character or raw byte to transmit.
 */
void Uart0_WriteChar(char ch);

/**
 * @brief  Transmits a null-terminated C-string over UART0.
 * @param  str Pointer to the null-terminated character array to send.
 */
void Uart0_WriteString(const char* str);

/**
 * @brief  Transmits a null-terminated C-string followed by CRLF ("\r\n").
 * @param  str Pointer to the null-terminated line of text to send.
 */
void Uart0_WriteLine(const char* str);

/**
 * @brief  Converts a signed 32-bit integer to ASCII decimal and transmits it over UART0.
 * @param  value Signed integer to print (range: -2,147,483,648 to +2,147,483,647).
 */
void Uart0_WriteInt(int32_t value);

/**
 * @brief  Formats an unsigned 16-bit integer as 4 uppercase hexadecimal characters
 *         (e.g., 0x03F -> "003F") and transmits them over UART0.
 * @param  value 16-bit unsigned integer to print in hex.
 */
void Uart0_WriteHex16(uint16_t value);

/**
 * @brief  Checks the UART0 Receive FIFO without blocking and reads one byte if available.
 * @param  outChar Reference where the received byte will be stored if available.
 * @return true if a character was read from the RX FIFO; false if the RX FIFO is empty.
 */
bool Uart0_TryReadChar(char& outChar);