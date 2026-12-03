/*******************************************************************************
 * This file is part of the MstHora distribution.
 * Copyright (c) 2024 Igor Marinescu (igor.marinescu@gmail.com).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 *
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 ******************************************************************************/
/*******************************************************************************
 * in_out - input/output textual communication interface. 
 * Uses uart_drv module (IO_USE_USB=0) or pico_stdio_usb (IO_USE_USB=1) for
 * data transfer. IO_USE_USB is set by CMakeLists.txt (option IO_INTERFACE).
 ******************************************************************************/

//******************************************************************************
// Includes
//******************************************************************************
#include <stdio.h>
#include <string.h>
#include <stdarg.h>     //varg

#include "pico/stdlib.h"

#include "in_out.h"

//******************************************************************************
// Low level (interface specific) functions
//******************************************************************************
#if IO_USE_USB

/* USB CDC via pico_stdio_usb. stdio_init_all() (called in main) initializes
 * the USB stack. Output is dropped while no host has the port open. */

static void io_ll_init(void)
{
    // Nothing to do: USB stdio is initialized by stdio_init_all()
}

#define IO_USB_RX_BUFF  128

static char usb_rx_line[IO_USB_RX_BUFF];   // line being typed
static int  usb_rx_idx = 0;

static void io_ll_puts(const char * txt);

/* Line assembly, same behavior as uart_drv_irq():
 *  - characters are collected (and echoed) until CR or LF is received,
 *    only then the complete line (incl. terminating '\0') is returned
 *  - Backspace (0x7F, also 0x08) removes the last character
 *  - Ctrl+C (0x03) or ESC (0x1B) discards the current line */
static int io_ll_getRx(char * buff, int buff_max_len)
{
    int c;
    while((c = stdio_getchar_timeout_us(0)) >= 0)   // non-blocking
    {
        char ch = (char) c;
        char echo[2] = { ch, '\0' };

        // Ctrl+C or ESC: discard line
        if((ch == (char) 0x03) || (ch == (char) 0x1B))
        {
            usb_rx_idx = 0;
            echo[0] = '\r';
        }
        // Backspace
        else if((ch == (char) 0x7F) || (ch == (char) 0x08))
        {
            if(usb_rx_idx > 0)
                usb_rx_idx--;
        }
        // End of line: return the complete line
        else if((ch == '\r') || (ch == '\n'))
        {
            io_ll_puts(echo);
            if(usb_rx_idx > 0)
            {
                int len = usb_rx_idx;
                usb_rx_idx = 0;
                if(len > buff_max_len)
                    len = buff_max_len;
                memcpy(buff, usb_rx_line, len);
                if(len < buff_max_len)
                    buff[len++] = '\0';
                return len;
            }
            continue;
        }
        else if(usb_rx_idx < IO_USB_RX_BUFF)
        {
            usb_rx_line[usb_rx_idx++] = ch;
        }

        io_ll_puts(echo);
    }
    return 0;
}

static void io_ll_puts(const char * txt)
{
    if(txt == NULL)
        return;
    // Raw output, no LF -> CR LF translation (same behavior as uart_drv)
    stdio_put_string(txt, (int) strlen(txt), false, false);
}

#else

#include "uart_drv.h"

static inline void io_ll_init(void)                       { uart_drv_init(); }
static inline int  io_ll_getRx(char * buff, int max_len)  { return uart_drv_getRx(buff, max_len); }
static inline void io_ll_puts(const char * txt)           { uart_drv_puts(txt); }

#endif

//******************************************************************************
// Function Prototypes
//******************************************************************************

//******************************************************************************
// Global Variables
//******************************************************************************

/***************************************************************************//**
* @brief Init Input/Output module
*******************************************************************************/
void io_init(void)
{
    io_ll_init();
}

/***************************************************************************//**
* @brief Check if there are input characters and copy them to buffer
* @param buff [out] pointer to buffer where the received characters are copied
* @param buff_max_len [in] the length in bytes (characters) of buff
* @return count of copied characters
*******************************************************************************/
int io_gets(char * buff, int buff_max_len)
{
    return io_ll_getRx(buff, buff_max_len);
}

/***************************************************************************//**
* @brief Write text to output
* @param txt [in] string to write to output
*******************************************************************************/
void io_puts(const char * txt)
{
    io_ll_puts(txt);
}

/***************************************************************************//**
* @brief Write formatted data from variable argument list to output.
* @param format [in] string that contains the format string (see printf)
* @return the number of characters sent to output
*******************************************************************************/
int io_printf(const char* format, ...)
{
    char temp_buff[128];

    va_list argp;
    va_start(argp, format);
    int res = vsnprintf(temp_buff, sizeof(temp_buff), format, argp);
    va_end(argp);

    io_ll_puts(temp_buff);
    return res;
}

/***************************************************************************//**
* @brief Output a buffer of data in a hexadecimal 'dump' format
* @param ptr_buffer [in] - pointer to the buffer to display as dump
* @param len [in] - length of the buffer (in bytes)
* @param addr [in] - address offset of data to be displayed
*******************************************************************************/
void io_dump(const void * ptr_buffer, int len, unsigned long addr)
{
    int i, j;
    const uint8_t * ptr = (const uint8_t *) ptr_buffer;

    for(i = 0; i < len;)
    {
        io_printf("%08lx  ", addr);

        for(j = 0; j < (int) (addr % 16); j++)
        {
            io_puts(".. ");
        }

        for(; (j < 16) && (i < len); j++, i++)
        {
            io_printf("%02hhx ", *ptr);
            ptr++;
            addr++;
        }

        io_puts("\r\n");
    }
}
