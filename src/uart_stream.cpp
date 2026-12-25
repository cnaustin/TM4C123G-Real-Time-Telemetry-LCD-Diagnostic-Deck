/**
 * @file    uart_stream.cpp
 * @brief   Bare-metal UART0 register-level implementation for 115,200 baud 8-N-1
 *          telemetry streaming on the TI TM4C123GH6PM (80 MHz system clock).
 *
 * @author  Christina Austin (@cnaustin)
 * @date    12/25/2026
 * @version 1.0.1
 *
 * @revision_history
 *   - v1.0.0 (12/25/2026): Initial UART0 register driver with FIFO buffering and
 *                          lightweight integer/hex formatters.
 *   - v1.0.1 (12/25/2026): Added detailed line-by-line register and algorithm comments.
 */
#include "uart_stream.h"        // Function prototypes for UART0 serial driver
#include "tm4c123gh6pm_regs.h"  // Memory-mapped SYSCTL, GPIO Port A, and UART0 registers

// UART0 Flag Register (UART0_FR) bitmasks (TM4C123GH6PM Datasheet Table 14-4)
constexpr uint32_t UART_FR_RXFE = (1U << 4); // Bit 4: Receive FIFO Empty (1 = no data waiting)
constexpr uint32_t UART_FR_TXFF = (1U << 5); // Bit 5: Transmit FIFO Full (1 = wait before writing)

/**
 * @brief Initializes UART0 and GPIO Port A pins PA0/PA1 for 115,200 baud 8-N-1.
   See Section 14.4 ("Initialization and Configuration") of the TM4C123GH6PM Microcontroller Datasheet.
 */
void Uart0_Init115200() {
    // 1. Enable run-mode clock gating for UART0 (bit 0) and GPIO Port A (bit 0)
    SYSCTL_RCGCUART |= (1U << 0);
    SYSCTL_RCGCGPIO |= (1U << 0);

    // Wait until both UART0 and GPIO Port A hardware modules report ready status
    while ((SYSCTL_PRUART & (1U << 0)) == 0U) {
        // Spin until UART0 clock stabilizes
    }

    while ((SYSCTL_PRGPIO & (1U << 0)) == 0U) {
        // Spin until GPIO Port A clock stabilizes
    }

    // 2. Disable UART0 (clear UARTEN = bit 0) before changing baud rate or frame format
    UART0_CTL &= ~(1U << 0);

    // 3. Configure baud rate divisors for 115,200 bps from the 80 MHz system clock:
    //    Formula: BRD = SysClk / (16 * BaudRate) = 80,000,000 / (16 * 115,200) = 43.402778
    //    Integer part (IBRD) = 43
    //    Fractional part (FBRD) = integer(0.402778 * 64 + 0.5) = 26
    UART0_IBRD = 43U;
    UART0_FBRD = 26U;

    // 4. Configure frame format in Line Control Register (UART0_LCRH):
    //    - Bits [6:5] WLEN = 0x3 (8 data bits per frame)
    //    - Bit 4      FEN  = 1   (enable 16-byte hardware TX and RX FIFOs)
    //    - Bit 3      STP2 = 0   (1 stop bit)
    //    - Bit 1      PEN  = 0   (no parity bit)
    UART0_LCRH = (0x03U << 5) | (1U << 4);

    // 5. Select System Clock (80 MHz) as the UART0 baud clock source (0x0 = System Clock)
    UART0_CC = 0x0U;

    // 6. Enable UART0 module (UARTEN = bit 0), Transmitter (TXE = bit 8), and Receiver (RXE = bit 9)
    UART0_CTL = (1U << 0) | (1U << 8) | (1U << 9);

    // 7. Route PA0 and PA1 pins from standard GPIO to the internal UART0 peripheral:
    GPIO_PORTA_AFSEL |= 0x03U;                            // Set bits 0 & 1 to enable Alternate Function
    GPIO_PORTA_PCTL = (GPIO_PORTA_PCTL & ~0xFFU) | 0x11U; // Select Port Mux Control 1 (U0RX/U0TX) for PA0/PA1
    GPIO_PORTA_DEN |= 0x03U;                              // Enable digital buffers on PA0 and PA1
    GPIO_PORTA_AMSEL &= ~0x03U;                           // Ensure analog isolation is disabled on PA0/PA1
}

/**
 * @brief Transmits a single byte over UART0, waiting if the TX FIFO is full.
 */
void Uart0_WriteChar(char ch) {
    // Poll Transmit FIFO Full flag (TXFF = bit 5); loop while all 16 FIFO slots are occupied
    while ((UART0_FR & UART_FR_TXFF) != 0U) {
        // Wait for at least one byte to shift out of the TX FIFO
    }

    // Write the 8-bit character into the bottom byte of the UART0 Data Register
    UART0_DR = static_cast<uint8_t>(ch);
}

/**
 * @brief Transmits each character of a null-terminated string until '\0' is reached.
 */
void Uart0_WriteString(const char* str) {
    // Advance pointer and transmit one byte at a time until the null terminator
    while (*str != '\0') {
        Uart0_WriteChar(*str++);
    }
}

/**
 * @brief Transmits a null-terminated string followed by standard terminal CRLF ("\r\n").
 */
void Uart0_WriteLine(const char* str) {
    Uart0_WriteString(str); // Send the message body
    Uart0_WriteChar('\r');  // Carriage Return (moves cursor to column 0 in Tera Term)
    Uart0_WriteChar('\n');  // Line Feed (advances cursor down one row)
}

/**
 * @brief Converts a signed 32-bit integer into ASCII digits and transmits it over UART0.
 */
void Uart0_WriteInt(int32_t value) {
    char buffer[12];     // Temporary stack buffer large enough for "-2147483648\0"
    uint32_t index = 0U; // Tracks number of digits pushed into buffer

    // Handle zero explicitly so the extraction loop outputs '0' instead of nothing
    if (value == 0) {
        Uart0_WriteChar('0');
        return;
    }

    // Convert signed value to unsigned magnitude safely (avoids overflow on INT32_MIN)
    uint32_t magnitude = 0U;
    if (value < 0) {
        Uart0_WriteChar('-'); // Transmit minus sign immediately
        magnitude = static_cast<uint32_t>(-(value + 1)) + 1U;
    } else {
        magnitude = static_cast<uint32_t>(value);
    }

    // Extract decimal digits from least-significant to most-significant via modulo 10
    while (magnitude > 0U) {
        buffer[index++] = static_cast<char>('0' + (magnitude % 10U)); // Convert digit 0..9 to ASCII '0'..'9'
        magnitude /= 10U;                                             // Shift right by one decimal place
    }

    // Pop and transmit digits in reverse so the most-significant digit goes out first
    while (index > 0U) {
        Uart0_WriteChar(buffer[--index]);
    }
}

/**
 * @brief Formats a 16-bit unsigned value as 4 uppercase hex characters and sends it.
 */
void Uart0_WriteHex16(uint16_t value) {
    // Lookup table mapping 4-bit nibble values (0x0..0xF) to ASCII hex characters
    const char hexChars[] = "0123456789ABCDEF";

    // Iterate over all 4 nibbles from bit 15 down to bit 0 (shifts: 12, 8, 4, 0)
    for (int shift = 12; shift >= 0; shift -= 4) {
        uint8_t nibble = static_cast<uint8_t>((value >> shift) & 0x0FU); // Isolate 4 bits
        Uart0_WriteChar(hexChars[nibble]);                              // Transmit corresponding hex char
    }
}

/**
 * @brief Non-blocking read from the UART0 Receive FIFO.
 */
bool Uart0_TryReadChar(char& outChar) {
    // Check Receive FIFO Empty flag (RXFE = bit 4); return immediately if no byte arrived
    if ((UART0_FR & UART_FR_RXFE) != 0U) {
        return false;
    }

    // Mask bottom 8 bits of UART0_DR (upper bits hold framing/parity error flags)
    outChar = static_cast<char>(UART0_DR & 0xFFU);
    return true;
}