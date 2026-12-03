//******************************************************************************
//******************************************************************************
#ifndef FONTS_H
#define FONTS_H

//******************************************************************************
// Includes
//******************************************************************************
#include <stdint.h>
#include <stdbool.h>

//******************************************************************************
// Defines
//******************************************************************************
typedef enum {
    disp_font_8,
    disp_font_16,
    disp_font_48
} disp_font_t;

//------------------------------------------------------------------------------
// Font 8 x 6 pixels (1 page x 6 bytes)
// Every symbol in font table occupies 1 page * 6 bytes = 6 bytes
// Start offset of a symbol (ch): ch*6
// Symbols 0...31 from ASCII table are not displayed (32 * 6 = 192)
//------------------------------------------------------------------------------
#define F8X6(ch)        font8x6[(ch)*6-192]

//------------------------------------------------------------------------------
// Font 16 x 8 pixels (2 pages x 8 bytes)
// Every symbol in font table occupies 2 pages * 8 bytes = 16 bytes
// Start offset of a symbol (ch): ch*16
// Symbols 0...31 from ASCII table are not displayed (32 * 16 = 512)
//------------------------------------------------------------------------------
#define F16X8_0(ch)     font16x8[(ch)*16-512]
#define F16X8_1(ch)     font16x8[(ch)*16-512+8]

//------------------------------------------------------------------------------
// Font 48 x 32 pixels (6 pages x 32 bytes)
// Every symbol in font table occupies 6 pages * 32 bytes = 192 bytes
// Start offset of a symbol (ch): ch*192
// Symbols 0...31 from ASCII table are not displayed (32 * 192 = 6144)
//------------------------------------------------------------------------------
#define F48X32_0(ch)    font48x32[(ch)*192-6144]
#define F48X32_1(ch)    font48x32[(ch)*192-6144+32]
#define F48X32_2(ch)    font48x32[(ch)*192-6144+64]
#define F48X32_3(ch)    font48x32[(ch)*192-6144+96]
#define F48X32_4(ch)    font48x32[(ch)*192-6144+128]
#define F48X32_5(ch)    font48x32[(ch)*192-6144+160]

//******************************************************************************
// Global Variables
//******************************************************************************

// Fonts
extern const uint8_t font8x6[];
extern const uint8_t font16x8[];
extern const uint8_t font48x32[];

// Images
//extern const uint8_t img_32x32[];
//extern const uint8_t img_logo[];
//******************************************************************************
#endif
