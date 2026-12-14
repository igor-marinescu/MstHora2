/*!****************************************************************************
\file       display.h
\brief		Display Driver

            Warning!!!
            All functions are NOT multi-tasking safe!
            Must be used inside of one task only!

\version    1.0
\addtogroup DISP
******************************************************************************/
#ifndef __DISPLAY_H
#define __DISPLAY_H

//******************************************************************************
// Includes
//******************************************************************************
#include <stdbool.h>
#include <stdint.h>
#include "fonts.h"

//******************************************************************************
// Defines
//******************************************************************************

typedef struct {
    uint8_t pages_cnt;  // Height of image in Pages
    uint8_t width_pix;  // Width of image in Pixels
    uint8_t data[];
} disp_img_t;

//******************************************************************************
// Exported Variables
//******************************************************************************

//******************************************************************************
// Functions
//******************************************************************************

// Initialize display
void disp_init(void);

// Poll display - manages display content. Must be called cyclically
bool disp_poll(void);

// Clear display content
void disp_clear(void);

// Clear a page with a specific index
void disp_clr_page(uint8_t page);

// Clear pages based on a mask
void disp_clr_page_mask(uint8_t mask);

// Display a string at current column and page and using currently selected font
void disp_puts(const char * str);

// Set font to be used for disp_puts and printf
void disp_set_font(disp_font_t font);

// Goto (set as current) a page and column for disp_puts and printf
void disp_goto(uint8_t page, uint8_t col);

// Draw Horizontal line
void disp_h_line(uint8_t y, uint8_t x0, uint8_t x1);

// Draw Vertical line
void disp_v_line(uint8_t x, uint8_t y0, uint8_t y1);

// Draw image
void disp_image(uint8_t page, uint8_t col, const disp_img_t * img);

// Display uint/int functions
void disp_uint32(uint32_t val);
void disp_tab_uint32(uint32_t val, uint8_t tab, char tab_symbol);
void disp_int32(int32_t val);
void disp_tab_int32(int32_t val, uint8_t tab, uint8_t tab_symbol);
void disp_uint16(uint16_t val);
void disp_tab_uint16(uint16_t val, uint8_t tab, uint8_t tab_symbol);
void disp_int16(int16_t val);
void disp_tab_int16(int16_t val, uint8_t tab, uint8_t tab_symbol);

void disp_hex8(uint8_t val);
void disp_hex16(uint16_t val);
void disp_hex32(uint32_t val);

bool disp_set_brightness_raw(uint8_t contrast, uint8_t vcomh, uint8_t precharge);
bool disp_set_brightness(uint8_t brightness);
bool disp_on(bool on);

//******************************************************************************
#endif  // __DISPLAY_H
