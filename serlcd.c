/********************************************************************
 * File:        serlcd.c
 * Author:      Jin Yuan Chen
 * Created:     4/24/2026
 * Modified:    4/28/2026
 *
 * @file serlcd.c
 * @brief SPI0-based SERLCD driver for multi-page display output.
 *
 * @details
 * This module provides interrupt-driven SPI0 communication with
 * a SERLCD display. It supports formatted multi-page output for:
 * - Sensor measurements
 * - Control register debugging
 * - System identification page
 ********************************************************************/

#include "global.h"
#include "serlcd.h"

//=================================================================//
//                     SPI0 TX CONTROL FLAG                       //
//=================================================================//

/**
 * @brief Transmission ready flag.
 *
 * @details
 * Controls SPI0 byte transmission flow.
 *
 * Pseudo-logic:
 * @code
 * 1. Set when SPI is idle
 * 2. Cleared when transmission starts
 * 3. Set again in SPI ISR after completion
 * @endcode
 */

void SPI0_SerLCD_byte_write(char);
void SPI0_SerLCD_line(int);
/**
 * @brief SPI0 Interrupt Service Routine.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Clear interrupt flag by reading DATA register
 * 2. Mark transmission complete (spi_ready = 1)
 * @endcode
 */

//=================================================================//
//                     SPI0 INITIALIZATION                         //
//=================================================================//

/**
 * @brief Initialize SPI0 for SERLCD communication.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Configure SPI pins (MOSI, SCK, SS)
 * 2. Set SPI mode (Mode 0, MSB first)
 * 3. Set clock rate (fosc/4 or appropriate)
 * 4. Enable SPI as master
 * 5. Enable SPI interrupt
 * 6. Configure SS pin as output and pull low for transmission
 * @endcode
 */

/********************************************************************
 * File:        serlcd.c
 * Author:      Jin Yuan Chen
 * Created:     4/24/2026
 * Modified:    4/28/2026
 *
 * @file serlcd.c
 * @brief USART2-based SERLCD driver for multi-page display output.
 *
 * @details
 * This module provides interrupt-driven USART2 communication with
 * a SERLCD display. It supports formatted multi-page output for:
 * - Sensor measurements
 * - Control register debugging
 * - System identification page
 ********************************************************************/

#include "global.h"
#include "serlcd.h"

//=================================================================//
//                     USART2 TX CONTROL FLAG                      //
//=================================================================//

/**
 * @brief Transmission ready flag.
 *
 * @details
 * Controls USART2 byte transmission flow.
 *
 * Pseudo-logic:
 * @code
 * 1. Set when USART is idle
 * 2. Cleared when transmission starts
 * 3. Set again in TX ISR after completion
 * @endcode
 */
volatile uint8_t uart_ready = 1;
volatile uint8_t spi_ready = 1;
volatile uint16_t def_baud = 1667;
/**
 * @brief USART2 Data Register Empty ISR.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Load next byte into TX register
 * 2. Mark transmission complete (uart_ready = 1)
 * 3. Disable DRE interrupt until next byte
 * @endcode
 */

void USART2_SerLCD_clear(void);
void USART2_SerLCD_line(int);

//=================================================================//
//                     USART2 INITIALIZATION                       //
//=================================================================//

/**
 * @brief Initialize USART2 for SERLCD communication.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Configure port multiplexing
 * 2. Set baud rate
 * 3. Enable TX mode
 * 4. Set 8N1 frame format
 * 5. Enable TX interrupt
 * 6. Configure TX pin as output
 * @endcode
 */
void init_avr_USART2()
{
    PORTMUX.USARTROUTEA |= PIN4_bm;

    USART2.BAUD  = def_baud;
    USART2.CTRLB = 0x40;
    USART2.CTRLC = 0x03;
    PORTF.DIR |= PIN4_bm;
}

void init_SerLCD(uint16_t baud)
{
	USART2_SerLCD_clear();
	
	if (def_baud == 1667 && baud == 138) {
		// Change from 9600 to 115200
		USART2_SerLCD_byte_write('|');
		USART2_SerLCD_byte_write(0x12);
		_delay_ms(200);  // CRITICAL: Wait for baud change to take effect
		def_baud = 138;
		init_avr_USART2();
		_delay_ms(500);  // Wait for display to be ready after re-init
		
		} else if ((def_baud == 138) && (baud == 1667)) {
		// Change from 115200 to 9600
		USART2_SerLCD_byte_write('|');
		USART2_SerLCD_byte_write(0x0D);
		_delay_ms(200);  // CRITICAL: Wait for baud change to take effect
		def_baud = 1667;
		init_avr_USART2();
		_delay_ms(500);  // Wait for display to be ready after re-init
	}
	
	USART2_SerLCD_clear();
}

//=================================================================//
//                        SERLCD PAGE 0                             //
//=================================================================//

/**
 * @brief System identification / splash page.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Send LCD control header
 * 2. Load static text into buffer
 * 3. Transmit buffer byte-by-byte
 * 4. Delay for display stability
 * @endcode
 */
void USART2_SerLCD_page0(void)
{
	snprintf((char*)dsp.buf.ln1, DISPLAY_COLS + 1, " AK9723AJ Temp/C02  ");
	snprintf((char*)dsp.buf.ln2, DISPLAY_COLS + 1, " ---- Sensor ----   ");
	snprintf((char*)dsp.buf.ln3, DISPLAY_COLS + 1, "   S2026, ESE 381   ");
	snprintf((char*)dsp.buf.ln4, DISPLAY_COLS + 1, "JIN Y. CHEN, ERIC WU");

	for (int row = 0; row < DISPLAY_ROWS; row++) {
		USART2_SerLCD_line(row + 1);
		for (int col = 0; col < DISPLAY_COLS; col++) {
			uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
			USART2_SerLCD_byte_write(c != '\0' ? c : ' ');
		}
	}
}



//=================================================================//
//                        SERLCD PAGE 1                             //
//=================================================================//

/**
 * @brief Real-time sensor measurement display.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Load IR1, IR2, VF values
 * 2. Format values into fixed-width strings
 * 3. Transfer buffer to SERLCD
 * 4. Delay for display refresh
 * @endcode
 */
void USART2_SerLCD_page1()		
{
	USART2_SerLCD_line(0);
	//task 2
    snprintf((char*)dsp.buf.ln1, 21, "IR1 = 0xFF%02X%02X%02X       ", meas.at.IR1H, meas.at.IR1M, meas.at.IR1L);
    snprintf((char*)dsp.buf.ln2, 21, "IR1 = %7.2f mV     ", ir1_mV);
    snprintf((char*)dsp.buf.ln3, 21, "IR2 = %7.2f mV     ", ir2_mV);
    snprintf((char*)dsp.buf.ln4, 21, "VF  = %7.2f mV     ", vf_mV);

    for (int row = 0; row < DISPLAY_ROWS; row++) {
	    USART2_SerLCD_line(row + 1);
	    for (int col = 0; col < DISPLAY_COLS; col++) {
		    uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
		    USART2_SerLCD_byte_write(c != '\0' ? c : ' ');
	    }
    }
}

//=================================================================//
//                        SERLCD PAGE 2                             //
//=================================================================//

/**
 * @brief Control register debug page.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Read control register values (C0–C9)
 * 2. Format into display buffer
 * 3. Transmit buffer to LCD
 * 4. Delay for readability
 * @endcode
 */
void USART2_SerLCD_page2()
{
	USART2_SerLCD_line(0);
	
	snprintf((char*)dsp.buf.ln1, 21, "AK9723 cntl,  C0=%02X ", cntl.at.c0);

	snprintf((char*)dsp.buf.ln2, 21,
			 "C1=%02X, C2=%02X, C3=%02X ",
			 cntl.at.c1, cntl.at.c2, cntl.at.c3);

	snprintf((char*)dsp.buf.ln3, 21,
			 "C4=%02X, C5=%02X, C6=%02X ",
			 cntl.at.c4, cntl.at.c5, cntl.at.c6);

	snprintf((char*)dsp.buf.ln4, 21,
			 "C7=%02X, C8=%02X, C9=%02X ",
			 cntl.at.c7, cntl.at.c8, cntl.at.c9);

    for (int row = 0; row < DISPLAY_ROWS; row++) {
	    USART2_SerLCD_line(row + 1);
	    for (int col = 0; col < DISPLAY_COLS; col++) {
		    uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
		    USART2_SerLCD_byte_write(c != '\0' ? c : ' ');
	    }
    }
}

//=================================================================//
//                     USART2 BYTE TRANSMISSION                    //
//=================================================================//

/**
 * @brief Send single character to SERLCD via USART2.
 *
 * @param c Character to transmit
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Wait until USART is ready
 * 2. Load character into TX buffer
 * 3. Enable DRE interrupt
 * 4. ISR handles actual transmission
 * @endcode
 */
void USART2_SerLCD_byte_write(char c)
{
	while (!(USART2.STATUS & USART_DREIF_bm));  // wait for data register empty
	USART2.TXDATAL = c;
	_delay_us(2);
}

void USART2_SerLCD_clear() {
	USART2_SerLCD_byte_write('|');
    USART2_SerLCD_byte_write('-');
	//_delay_us(2);
	USART2_SerLCD_line(0);
}

void USART2_SerLCD_line(int i)
{
	if (i < 1 || i > 4) return;  // hard guard, send nothing
	switch(i) {
		case 1: USART2_SerLCD_byte_write(0xFE); USART2_SerLCD_byte_write(0x80); break;
		case 2: USART2_SerLCD_byte_write(0xFE); USART2_SerLCD_byte_write(0xC0); break;
		case 3: USART2_SerLCD_byte_write(0xFE); USART2_SerLCD_byte_write(0x94); break;
		case 4: USART2_SerLCD_byte_write(0xFE); USART2_SerLCD_byte_write(0xD4); break;
	}
}
void init_avr_SPI0(void)
{
	// Configure SPI0 Control Register B
	
	// Configure SPI0 Control Register A
	SPI0.CTRLA = (SPI_MASTER_bm | SPI_PRESC_DIV4_gc | SPI_CLK2X_bm | SPI_ENABLE_bm);         // Enable SPI
	SPI0.CTRLB = 0x04;                  // Standard mode, no SS control

    
	// PIN4 = MOSI, PIN6 = SCK, PIN7 = SS,
	PORTA.DIR |= (PIN4_bm | PIN6_bm | PIN7_bm);
	PORTA.OUTSET |= PIN7_bm;  // Set SS and SCK high initially

	// Enable SPI interrupt on receive complete
}

//=================================================================//
//                        SERLCD PAGE 0                             //
//=================================================================//

/**
 * @brief System identification / splash page.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Send LCD control header
 * 2. Load static text into buffer
 * 3. Transmit buffer byte-by-byte
 * 4. Delay for display stability
 * @endcode
 */
void SPI0_SerLCD_page0(void)
{
	snprintf((char*)dsp.buf.ln1, 21, "  AK9723AJ Temp/C02 ");

	snprintf((char*)dsp.buf.ln2, 21, "  ---- Sensor ----  ");

	snprintf((char*)dsp.buf.ln3, 21, "   S2026, ESE 381   ");

	snprintf((char*)dsp.buf.ln4, 21, "JIN Y. CHEN, ERIC WU");

    for (int row = 0; row < DISPLAY_ROWS; row++) {
	    SPI0_SerLCD_line(row + 1);
	    for (int col = 0; col < DISPLAY_COLS; col++) {
		    uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
		    SPI0_SerLCD_byte_write(c != '\0' ? c : ' ');
	    }
    }
}

//=================================================================//
//                        SERLCD PAGE 1                             //
//=================================================================//

/**
 * @brief Real-time sensor measurement display.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Load IR1, IR2, VF values
 * 2. Format values into fixed-width strings
 * 3. Transfer buffer to SERLCD
 * 4. Delay for display refresh
 * @endcode
 */
void SPI0_SerLCD_page1(void)
{
    snprintf((char*)dsp.buf.ln1, 21, "IR1 = 0xFF%02X%02X%02X       ", 
             meas.at.IR1H, meas.at.IR1M, meas.at.IR1L);
    snprintf((char*)dsp.buf.ln2, 21, "IR1 = %7.2f mV     ", ir1_mV);
    snprintf((char*)dsp.buf.ln3, 21, "IR2 = %7.2f mV     ", ir2_mV);
    snprintf((char*)dsp.buf.ln4, 21, "VF  = %7.2f mV     ", vf_mV);

    for (int row = 0; row < DISPLAY_ROWS; row++) {
	    SPI0_SerLCD_line(row + 1);
	    for (int col = 0; col < DISPLAY_COLS; col++) {
		    uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
		    SPI0_SerLCD_byte_write(c != '\0' ? c : ' ');
	    }
    }
}

void SPI0_SerLCD_page1_disable(void)
{
    snprintf((char*)dsp.buf.ln1, DISPLAY_COLS + 1, "                    ");
    snprintf((char*)dsp.buf.ln2, DISPLAY_COLS + 1, "   Display  OFF     ");
    snprintf((char*)dsp.buf.ln3, DISPLAY_COLS + 1, "                    ");
    snprintf((char*)dsp.buf.ln4, DISPLAY_COLS + 1, "                    ");

	for (int row = 0; row < DISPLAY_ROWS; row++) {
		SPI0_SerLCD_line(row + 1);
		for (int col = 0; col < DISPLAY_COLS; col++) {
			uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
			SPI0_SerLCD_byte_write(c != '\0' ? c : ' ');
		}
	}
}

//=================================================================//
//                        SERLCD PAGE 2                             //
//=================================================================//

/**
 * @brief Control register debug page.
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Read control register values (C0–C9)
 * 2. Format into display buffer
 * 3. Transmit buffer to LCD
 * 4. Delay for readability
 * @endcode
 */
void SPI0_SerLCD_page2(void)
{
    snprintf((char*)dsp.buf.ln1, 21, "AK9723 cntl,  C0=%02X ", cntl.at.c0);

    snprintf((char*)dsp.buf.ln2, 21,
             "C1=%02X, C2=%02X, C3=%02X ",
             cntl.at.c1, cntl.at.c2, cntl.at.c3);

    snprintf((char*)dsp.buf.ln3, 21,
             "C4=%02X, C5=%02X, C6=%02X ",
             cntl.at.c4, cntl.at.c5, cntl.at.c6);

    snprintf((char*)dsp.buf.ln4, 21,
             "C7=%02X, C8=%02X, C9=%02X ",
             cntl.at.c7, cntl.at.c8, cntl.at.c9);

    for (int row = 0; row < DISPLAY_ROWS; row++) {
	    SPI0_SerLCD_line(row + 1);
	    for (int col = 0; col < DISPLAY_COLS; col++) {
		    uint8_t c = dsp.buffer[row * (DISPLAY_COLS + 1) + col];
		    SPI0_SerLCD_byte_write(c != '\0' ? c : ' ');
	    }
    }
}

//=================================================================//
//                     SPI0 BYTE TRANSMISSION                      //
//=================================================================//

/**
 * @brief Send single character to SERLCD via SPI0.
 *
 * @param c Character to transmit
 *
 * @details
 * Pseudo-logic:
 * @code
 * 1. Pull SS (CS) low to select device
 * 2. Wait until SPI is ready
 * 3. Load character into SPI data register
 * 4. Wait for transmission to complete
 * 5. Pull SS (CS) high to deselect
 * @endcode
 */
void SPI0_SerLCD_byte_write(char c)
{
	PORTA.OUTCLR = PIN7_bm;
	SPI0.DATA = c;
	while (!(SPI0.INTFLAGS & SPI_IF_bm)); 
	PORTA.OUTSET = PIN7_bm;
	_delay_us(400);  //around 0.40 ms for stable operation
}

/**
 * @brief Clear the SerLCD display.
 *
 * @details
 * Sends clear command sequence for SPI mode.
 */
void SPI0_SerLCD_clear(void)
{
    SPI0_SerLCD_byte_write('-');  // Command prefix
    SPI0_SerLCD_byte_write('|');  // Clear command (for OpenLCD firmware)
    SPI0_SerLCD_line(1);
}

/**
 * @brief Move cursor to specified line.
 *
 * @param i Line number (1-4)
 *
 * @details
 * Uses OpenLCD firmware commands (prefix '-') for SPI mode.
 */
void SPI0_SerLCD_line(int i)
{
	if (i >= 1 && i <= 4) {
		SPI0_SerLCD_byte_write(0xFE);
		
		switch(i) {
			case 1:
			SPI0_SerLCD_byte_write(0x80);
			break;
			case 2:
			SPI0_SerLCD_byte_write(0xC0);
			break;
			case 3:
			SPI0_SerLCD_byte_write(0x94);
			break;
			case 4:
			SPI0_SerLCD_byte_write(0xD4);
			break;
		}
	}
}