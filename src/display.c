/*!****************************************************************************
\file       display.h
\brief		Display Driver

            Warning!!!
            All functions are NOT multi-tasking safe!
            Must be used inside of one task only!

\version    1.0
\addtogroup DISP
@{
******************************************************************************/

//******************************************************************************
// Includes
//******************************************************************************

#include <string.h> // memset
#include "pico/stdlib.h"

#include "display.h"
#include "spi_drv_dma.h"

//#include "utils.h"

//******************************************************************************
// Defines
//******************************************************************************
#define DISP_PAGE_SIZE  128

#define DISP_DATA(page, col)    disp_data[(((page)&7)<<7)+(col)]
#define REFRESH_PAGE(page)      refresh_page_mask |= (1<<((page)&7))

#define OLED_RST_PIN    21
#define OLED_DC_PIN     20
#define OLED_RST_1      gpio_put(OLED_RST_PIN, 1)
#define OLED_RST_0      gpio_put(OLED_RST_PIN, 0)
#define OLED_DC_1       gpio_put(OLED_DC_PIN, 1)
#define OLED_DC_0       gpio_put(OLED_DC_PIN, 0)

#define OLED_WIDTH      128
#define OLED_PAGES      8

//******************************************************************************
// Function prototypes
//******************************************************************************

//******************************************************************************
// Local Constants
//******************************************************************************

static uint8_t spi_tx_buff[256];

// SPI Constants
static const spi_drv_dma_config_t spi_drv_dma_config = {
    .spi = spi0,
    .baudrate = 10000000,
    .mode = 0,
    .pin_tx = 19,
    .pin_sck = 18,
    .pin_rx = 16,
    .pin_cs = 17,
    .dma_irq_index = 0,
    .tx_buf = spi_tx_buff,
    .tx_buf_size = sizeof(spi_tx_buff),
    .on_done = NULL,
    .user_ctx = NULL
};


static const char * hex_digits_hi = "0123456789ABCDEF"; 

static const uint8_t config_cmd_SH1106[] = {//1.3inch-SH1106
    0xAE,   //--turn off oled panel
    0x02,   //---set low column address
    0x10,   //---set high column address
    0x40,   //--set start line address  Set Mapping RAM Display Start Line (0x00~0x3F)
    0x81,   //--set contrast control register
    0xA0,   //--Set SEG/Column Mapping
    0xC0,   //Set COM/Row Scan Direction
    0xA6,   //--set normal display
    0xA8,   //--set multiplex ratio(1 to 64)
    0x3F,   //--1/64 duty
    0xD3,   //-set display offset    Shift Mapping RAM Counter (0x00~0x3F)
    0x00,   //-not offset
    0xd5,   //--set display clock divide ratio/oscillator frequency
    0x80,   //--set divide ratio, Set Clock as 100 Frames/Sec
    0xD9,   //--set pre-charge period
    0xF1,   //Set Pre-Charge as 15 Clocks & Discharge as 1 Clock
    0xDA,   //--set com pins hardware configuration
    0x12,   
    0xDB,   //--set vcomh
    0x40,   //Set VCOM Deselect Level
    0x20,   //-Set Page Addressing Mode (0x00/0x01/0x02)
    0x02,   //
    0xA4,   // Disable Entire Display On (0xa4/0xa5)
    0xA6,   // Disable Inverse Display On (0xa6/a7)
};

static const uint8_t config_cmd_SSD1305[] = {// 2.23inch-SSD1305-OLED
    0xAE,   //--turn off oled panel
    0x00,   //--Set Lower Column Start Address for Page Addressing Mode	
    0x10,   //--Set Higher Column Start Address for Page Addressing Mode
    0x40,   //---Set Display Start Line
    0x81,   //---Set Contrast Control for BANK0
    0x80,   //--Contrast control register is set
    0xA1,   //--Set Segment Re-map
    0xA6,   //--Set Normal/Inverse Display
    0xA8,   //--Set Multiplex Ratio
    0x1F,   
    0xC8,   //--Set COM Output Scan Direction
    0xD3,   //--Set Display Offset
    0x00,   
    0xD5,   //--Set Display Clock Divide Ratio/ Oscillator Frequency
    0xF0,   
    0xD8,   //--Set Area Color Mode ON/OFF & Low Power Display Mode
    0x05,   
    0xD9,   //--Set pre-charge period
    0xC2,   
    0xDA,   //--Set COM Pins Hardware Configuration
    0x12,   
    0xDB,   //--Set VCOMH Deselect Level
    0x3C,   //--Set VCOM Deselect Level
};

static uint8_t config_cmd_SSD1309[] = {// 2.42inch-SSD1309-OLED
    0xFD, 0x12,                 // Unlock command interface
    0xAE,                       // Display OFF
    0xD5, 0xA0,                 // Clock divide ratio / oscillator freq
    0xA8,   63,                 // Multiplex ratio = 63 (64 rows)
    0xD3, 0x00,                 // Display offset = 0
    0x40,                       // Display start line = 0
    0x20, 0x00,                 // Memory addressing: horizontal mode
    0xA1,                       // Segment remap, 0xA0=Normal, 0xA1=flip_X
    0xC8,                       // COM scan direction, 0xC0=Normal, 0xC8=flip_Y
    0xDA, 0x12,                 // COM pins: alternative config
    0x81, 0xFF,                 // Contrast: 0x00..0xFF (brightness)
    0xD9, 0x82,                 // Pre-charge period (phase1=2, phase2=8)
    0xDB, 0x34,                 // VCOMH deselect level (~0.78*VCC)
    0xA4,                       // Display follows RAM content
    0xA6,                       // Normal, 0xA7 to invert
    0xAF                        // Switch display ON
};

//******************************************************************************
// Local Variables
//******************************************************************************

// SPI variables
static spi_drv_dma_t spi_drv_dma_dev;

// Display variables
static uint8_t disp_data[1024];  // 8 pages * 128 bytes
static uint8_t cmd_buff[sizeof(config_cmd_SSD1309)];
static size_t cmd_cnt = 0;

static uint8_t refresh_page_mask;   // Every bit represent a page that has been
                                    // modified and needs to be send to display
static uint8_t poll_page_idx;       // Index used to resend refreshed page

// Internally selected page and column (auto track change of address and resend it)
static uint8_t int_page;
static uint8_t int_col;

// Variables used for dspPuts and printf
static uint8_t disp_page;       // Currently used page for dspPuts and printf
static uint8_t disp_col;        // Currently used column for dspPuts and printf
static disp_font_t disp_font;   // Currently used font for dspPuts and printf

// Variables used for display uint/int
static char disp_int_buff[16];

//******************************************************************************
// Functions
//******************************************************************************
/***************************************************************************//**
\brief  Initialize Command Buffer
*******************************************************************************/
static void cmd_init(void){
    
    memcpy(cmd_buff, config_cmd_SSD1309, sizeof(config_cmd_SSD1309));    
    cmd_cnt = sizeof(config_cmd_SSD1309);
}

/*
You are using the command correctly. On the SSD1309, 0x81 followed by one value byte 
(0x00–0xFF) sets the contrast, and 0xFD 0x12 correctly unlocks the command 
interface first.

On the SSD1309, contrast alone changes brightness only a little.
Even when the command arrives, many SSD1309 modules (including the common 2.42" ones) 
show only a small difference between 0x01 and 0xFF. Brightness also depends on 
two other settings, so for real dimming combine three:

┌─────────────────────────────────┬──────────────────┬──────────────────────┬─────────────────────────────────────────────────────────────┐
│             Command             │    Your value    │     For dimming      │                           Effect                            │
├─────────────────────────────────┼──────────────────┼──────────────────────┼─────────────────────────────────────────────────────────────┤
│ 0x81 contrast                   │ 0x01             │ 0x00…0x10            │ segment current                                             │
├─────────────────────────────────┼──────────────────┼──────────────────────┼─────────────────────────────────────────────────────────────┤
│ 0xDB VCOMH deselect level       │ 0x34 (~0.78·VCC) │ 0x00 (~0.65·VCC)     │ lower level = noticeably dimmer                             │
├─────────────────────────────────┼──────────────────┼──────────────────────┼─────────────────────────────────────────────────────────────┤
│ 0xD9 pre-charge (phase2:phase1) │ 0x82             │ try 0x22, 0x11, 0xF1 │ changes pixel drive; the effect varies by panel, so test it │
└─────────────────────────────────┴──────────────────┴──────────────────────┴─────────────────────────────────────────────────────────────┘

Starting point for a dim configuration:

    0x81, 0x00, // Contrast minimum
    0xD9, 0x22, // Pre-charge (try 0x11 / 0x22 / 0xF1)
    0xDB, 0x00, // VCOMH ~0.65*VCC (dimmest)

Testing at runtime

To avoid reflashing for every value, add a function that sets the contrast 
while the display is running:

void disp_set_brightness(uint8_t contrast, uint8_t vcomh, uint8_t precharge){
    static uint8_t cmd[6];          // static: DMA reads it after return
    _spi_drv_wait_ready();          // don't overwrite cmd while it is being sent
    cmd[0] = 0x81; cmd[1] = contrast;
    cmd[2] = 0xDB; cmd[3] = vcomh;
    cmd[4] = 0xD9; cmd[5] = precharge;
    OLED_SendCommands(cmd, sizeof(cmd));
}

Call it from main (for example from a UART command, since your project already 
has a UART) and try values while you watch the display. 
Compare disp_set_brightness(0xFF, 0x34, 0x82) with disp_set_brightness(0x00, 0x00, 0x22). 
Be careful when updating the screen at the same time: OLED_SendCommands switches 
DC only after the previous transfer has finished, so a page update that is waiting 
can run first.

If the display is still too bright with all three set to their minimum, 
the limit is in the hardware. The 2.42" modules have a boost converter for the panel 
supply (VCC around 12–13 V), and lowering it means changing the module, not the code.
*/

/***************************************************************************//**
\brief  Set brightness (queued, sent by disp_poll)
\return false if command buffer is full
*******************************************************************************/
bool disp_set_brightness_raw(uint8_t contrast, uint8_t vcomh, uint8_t precharge){

    const uint8_t cmd[] = {
        0xFD, 0x12,         // Unlock (optional, defensive)
        0x81, contrast,     // Contrast
        0xDB, vcomh,        // VCOMH deselect level
        0xD9, precharge,    // Pre-charge period
    };

    if((cmd_cnt + sizeof(cmd)) > sizeof(cmd_buff))
        return false;

    memcpy(&cmd_buff[cmd_cnt], cmd, sizeof(cmd));   // append, don't overwrite pending init
    cmd_cnt += sizeof(cmd);
    return true;
}

/***************************************************************************//**
\brief  Set brightness (queued, sent by disp_poll)
\param  brightness - brightness in percent: 0 = min, 100 = max.
                     Values above 100 are treated as 100.
\return false if command buffer is full

The percentage is mapped onto three SSD1309 registers:
  - Contrast (0x81):   linear 0x00..0xFF over 0..100 %
  - Pre-charge (0xD9): phase1 fixed at 2, phase2 linear 2..8 (0x22..0x82)
  - VCOMH (0xDB):      0x00 (~0.65*VCC) below 50 %, 0x34 (~0.78*VCC) from 50 %
                       (only discrete levels are documented, so no interpolation)
At 100 % the values equal the init sequence (0xFF, 0x82, 0x34).
*******************************************************************************/
bool disp_set_brightness(uint8_t brightness){

    if(brightness > 100)
        brightness = 100;

    const uint8_t contrast  = (uint8_t)(((uint16_t)brightness * 0xFF) / 100);
    const uint8_t phase2    = (uint8_t)(2 + ((uint16_t)brightness * 6) / 100);
    const uint8_t precharge = (uint8_t)((phase2 << 4) | 0x02);
    const uint8_t vcomh     = (brightness < 50) ? 0x00 : 0x34;

    const uint8_t cmd[] = {
        0xFD, 0x12,         // Unlock (optional, defensive)
        0x81, contrast,     // Contrast
        0xDB, vcomh,        // VCOMH deselect level
        0xD9, precharge,    // Pre-charge period
    };

    if((cmd_cnt + sizeof(cmd)) > sizeof(cmd_buff))
        return false;

    memcpy(&cmd_buff[cmd_cnt], cmd, sizeof(cmd));   // append, don't overwrite pending init
    cmd_cnt += sizeof(cmd);
    return true;
}

/***************************************************************************//**
\brief  Set brightness (queued, sent by disp_poll)
\return false if command buffer is full
*******************************************************************************/
bool disp_on(bool on){

    uint8_t cmd_on_off = on ? 0xAF : 0xAE;

    if((cmd_cnt + sizeof(cmd_on_off)) > sizeof(cmd_buff))
        return false;

    memcpy(&cmd_buff[cmd_cnt], &cmd_on_off, sizeof(cmd_on_off));   // append, don't overwrite pending init
    cmd_cnt += sizeof(cmd_on_off);
    return true;
}

/***************************************************************************//**
\brief  Initialize display
\return true - if display successfully initialized or false in case of error
*******************************************************************************/
void disp_init(void){

    // Init Variables
    int_page = int_col = 0;
    disp_page = disp_col = 0;
    disp_font = disp_font_8;

    spi_drv_dma_init(&spi_drv_dma_dev, &spi_drv_dma_config);

    gpio_init(OLED_RST_PIN);
    gpio_init(OLED_DC_PIN);
    gpio_set_dir(OLED_RST_PIN, GPIO_OUT);
    gpio_set_dir(OLED_DC_PIN, GPIO_OUT);

    // Hardware reset
    OLED_RST_1;
    sleep_ms(100);
    OLED_RST_0;
    sleep_ms(100);
    OLED_RST_1;
    sleep_ms(100);

    cmd_init();
}

/***************************************************************************//**
\brief  Set current active page and column address
\param  page - Page to set
\param  col - Column to set
*******************************************************************************/
static bool send_page_addr(uint8_t page, uint8_t col){

    if((page >= OLED_PAGES) || (col >= OLED_WIDTH))
        return false;

    const uint8_t addr[] = {
        0x21, col,  OLED_WIDTH - 1,   // Column range: column..127
        0x22, page, OLED_PAGES - 1,   // Page range:   page..7
    };

    OLED_DC_0;
    
    if(!spi_drv_dma_send(&spi_drv_dma_dev, addr, sizeof(addr)))
        return false;

    int_page = page;
    int_col = col;
    return true;
}

/***************************************************************************//**
\brief  Send a page to display
\param  page - current active page (from disp_data)
*******************************************************************************/
static bool send_page_data(uint8_t page){

    if(page > (OLED_PAGES - 1))
        return false;

    OLED_DC_1;

    if(!spi_drv_dma_send(&spi_drv_dma_dev, &(disp_data[(uint16_t)page << 7]), DISP_PAGE_SIZE))
        return false;

    // Display pointer auto-advances to the next page (column 0).
    // After page 7 it wraps to the start page of the last 0x22 command -> unknown, force resend.
    if(page < (OLED_PAGES - 1))
        int_page = page + 1;
    else
        int_page = 0xFF;            // invalid -> address will be resent
    int_col = 0;
    return true;
}

/***************************************************************************//**
\brief  Poll display - manages display content. Must be called cyclically.
\return true - if there are pages left to be refreshed
        false - there are no pages left to be refreshed, all refreshed
*******************************************************************************/
bool disp_poll(void){

    // Check if display busy
    if(spi_drv_dma_is_busy(&spi_drv_dma_dev))
        return (refresh_page_mask != 0);

    // Commands to send?
    if(cmd_cnt != 0){
        OLED_DC_0;
        if(spi_drv_dma_send(&spi_drv_dma_dev, cmd_buff, cmd_cnt))
            cmd_cnt = 0;
    }

    // Page to be refreshed?
    else if(refresh_page_mask != 0){

        poll_page_idx &= 7;

        while(refresh_page_mask){

            // Page to be refreshed
            if(refresh_page_mask & (1 << poll_page_idx)){
                // Different current page/address?
                if((int_page != poll_page_idx) || (int_col != 0)){
                    send_page_addr(poll_page_idx, 0);
                }
                else{
                    // Send page data
                    if(send_page_data(poll_page_idx)){
                        refresh_page_mask &= ~(1 << poll_page_idx);
                        poll_page_idx = (poll_page_idx + 1) & 7;
                    }
                }
                break;
            }

            poll_page_idx = (poll_page_idx + 1) & 7;
        }
    }
    
    return (refresh_page_mask != 0);
}

/***************************************************************************//**
\brief  Clear display content
*******************************************************************************/
void disp_clear(void){

    // Clean up display memory
    memset(disp_data, 0, sizeof(disp_data));

    // Mark all pages to be refreshed
    refresh_page_mask = 0xFF;
}

/***************************************************************************//**
\brief  Clear a page with a specific index
\param  page index
*******************************************************************************/
void disp_clr_page(uint8_t page){
    
    memset(&DISP_DATA(page, 0), 0, DISP_PAGE_SIZE);
    REFRESH_PAGE(page);
}

/***************************************************************************//**
\brief  Clear pages based on a mask
\param  page mask
*******************************************************************************/
void disp_clr_page_mask(uint8_t mask){

    uint8_t idx = 0;
    while(idx < 8){
        if((1<<idx) & mask){
            memset(&DISP_DATA(idx, 0), 0, DISP_PAGE_SIZE);
            REFRESH_PAGE(idx);
        }
        ++idx;
    }
}

/***************************************************************************//**
\brief  Display a text using Font 8x6
\param  page - starting page (0...7) where the text must be displayed
\param  col - column (0...127) where the text must be displayed
\param  str - text to be displayed
\return end column of the displayed text
*******************************************************************************/
static uint8_t disp_puts8(uint8_t page, uint8_t col, const char * str){

    uint16_t cnt;
    while((*str != '\0') && (col < DISP_PAGE_SIZE)){
        cnt = ((col + 6) < DISP_PAGE_SIZE) ? 6 : (DISP_PAGE_SIZE - col);
        memcpy(&DISP_DATA(page, col), &F8X6(*str), cnt);
        col += 6;
        ++str;
    }

    REFRESH_PAGE(page);
    return col;
}

/***************************************************************************//**
\brief  Display a text using Font 16x8
\param  page - starting page (0...7) where the text must be displayed
\param  col - column (0...127) where the text must be displayed
\param  str - text to be displayed
\return end column of the displayed text
*******************************************************************************/
static uint8_t disp_puts16(uint8_t page, uint8_t col, const char * str){

    uint16_t cnt;
    while((*str != '\0') && (col < DISP_PAGE_SIZE)){
        cnt = ((col + 8) < DISP_PAGE_SIZE) ? 8 : (DISP_PAGE_SIZE - col);
        memcpy(&DISP_DATA(page,   col), &F16X8_0(*str), cnt);
        memcpy(&DISP_DATA(page+1, col), &F16X8_1(*str), cnt);
        col += 8;
        ++str;
    }

    REFRESH_PAGE(page);
    REFRESH_PAGE(page+1);
    return col;
}

/***************************************************************************//**
\brief  Display a text using Font 48x32
\param  page - starting page (0...7) where the text must be displayed
\param  col - column (0...127) where the text must be displayed
\param  str - text to be displayed
\return end column of the displayed text
*******************************************************************************/
static uint8_t disp_puts48(uint8_t page, uint8_t col, const char * str){

    uint16_t cnt;
    while((*str != '\0') && (col < DISP_PAGE_SIZE)){
        cnt = ((col + 32) < DISP_PAGE_SIZE) ? 32 : (DISP_PAGE_SIZE - col);
        memcpy(&DISP_DATA(page,   col), &F48X32_0(*str), cnt);
        memcpy(&DISP_DATA(page+1, col), &F48X32_1(*str), cnt);
        memcpy(&DISP_DATA(page+2, col), &F48X32_2(*str), cnt);
        memcpy(&DISP_DATA(page+3, col), &F48X32_3(*str), cnt);
        memcpy(&DISP_DATA(page+4, col), &F48X32_4(*str), cnt);
        memcpy(&DISP_DATA(page+5, col), &F48X32_5(*str), cnt);
        col += 32;
        ++str;
    }

    REFRESH_PAGE(page);
    REFRESH_PAGE(page+1);
    REFRESH_PAGE(page+2);
    REFRESH_PAGE(page+3);
    REFRESH_PAGE(page+4);
    REFRESH_PAGE(page+5);

    return col;
}

/***************************************************************************//**
\brief  Display a string at current column and page and using currently selected font.
\param  pointer to string to be displayed
*******************************************************************************/
void disp_puts(const char * str){
    
    if(str == NULL)
        return;
    
    if(disp_font == disp_font_16)
        disp_col = disp_puts16(disp_page, disp_col, str);
    else if(disp_font == disp_font_48)
        disp_col = disp_puts48(disp_page, disp_col, str);
    else
        disp_col = disp_puts8(disp_page, disp_col, str);
}

/***************************************************************************//**
\brief  Set font to be used for disp_puts and printf
\param  font - disp_font_8, disp_font_16 or disp_font_48
*******************************************************************************/
void disp_set_font(disp_font_t font){
    
    disp_font = font;
}

/***************************************************************************//**
\brief  Goto (set as current) a page and column for disp_puts and printf
\param  page - page to set
\param  col - column to set
*******************************************************************************/
void disp_goto(uint8_t page, uint8_t col){
    
    disp_page = page & 0x07;
    disp_col = col;
}

/***************************************************************************//**
\brief  Draw Horizontal line
\param  y, x0, x1 - coordinates
*******************************************************************************/
void disp_h_line(uint8_t y, uint8_t x0, uint8_t x1){

    uint8_t   page = y>>3;
    uint8_t   bit  = 1<<(y - (page<<3));
    uint8_t * ptr  = &DISP_DATA(page, 0);

    while((x0 <= x1) && (x0 < DISP_PAGE_SIZE)) ptr[x0++] |= bit;

    REFRESH_PAGE(page);
}

/***************************************************************************//**
\brief  Draw Vertical line
\param  x, y0, y1 - coordinates
*******************************************************************************/
void disp_v_line(uint8_t x, uint8_t y0, uint8_t y1){

    if(x >= DISP_PAGE_SIZE)
        return;

    uint8_t     page  = y0>>3;
    uint8_t     bit   = y0 - (page<<3);
    uint8_t     val   = 0;

    while((y0 <= y1) && (y0 < 64)){
        val |= (1<<bit);
        ++bit;
        if(bit >= 8){
            DISP_DATA(page, x) |= val;
            REFRESH_PAGE(page);
            val = bit = 0;
            ++page;
        }
        y0 = (page<<3) + bit;
    }

    DISP_DATA(page, x) |= val;
    REFRESH_PAGE(page);
}

/***************************************************************************//**
\brief  Draw image
\param  page, col - page and column from where to start drawing the image
\param  img - image to draw
*******************************************************************************/
void disp_image(uint8_t page, uint8_t col, const disp_img_t * img){

    if(col >= DISP_PAGE_SIZE)
        return;

    uint8_t pages_cnt = img->pages_cnt;
    uint8_t width_pix = img->width_pix;
    const uint8_t * ptr = img->data;

    while(pages_cnt){
        if((col + width_pix) < DISP_PAGE_SIZE)
            memcpy(&DISP_DATA(page, col), ptr, width_pix);
        else
            memcpy(&DISP_DATA(page, col), ptr, DISP_PAGE_SIZE - col);

        ptr += width_pix;
        pages_cnt--;

        REFRESH_PAGE(page);
        ++page;
    }
}

/***************************************************************************//**
\brief  Display uint/int functions
*******************************************************************************/
void disp_uint32(uint32_t val){

    uint8_t idx;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val == 0)
        disp_int_buff[idx--] = '0';

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
    }

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_tab_uint32(uint32_t val, uint8_t tab, char tab_symbol){

    uint8_t idx;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val == 0){
        disp_int_buff[idx--] = '0';
        if(tab) tab--;
    }

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
        if(tab) tab--;
    }

    while(tab && idx){
        disp_int_buff[idx--] = tab_symbol;
        tab--;
    }

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_int32(int32_t val){

    uint8_t idx;
    bool minus = false;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val < 0){
        minus = true;
        val = -val;
    }

    if(val == 0)
        disp_int_buff[idx--] = '0';

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
    };

    if(minus && idx)
        disp_int_buff[idx--] = '-';

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_tab_int32(int32_t val, uint8_t tab, uint8_t tab_symbol){

    uint8_t idx;
    bool minus = false;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val < 0){
        minus = true;
        val = -val;
    }

    if(val == 0){
        disp_int_buff[idx--] = '0';
        if(tab) tab--;
    }

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
        if(tab) tab--;
    };

    if(minus && idx){
        disp_int_buff[idx--] = '-';
        if(tab) tab--;
    }

    while(tab && idx){
        disp_int_buff[idx--] = tab_symbol;
        tab--;
    }

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_uint16(uint16_t val){

    uint8_t idx;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val == 0)
        disp_int_buff[idx--] = '0';

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
    };

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_tab_uint16(uint16_t val, uint8_t tab, uint8_t tab_symbol){

    uint8_t idx;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val == 0){
        disp_int_buff[idx--] = '0';
        if(tab) tab--;
    }

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
        if(tab) tab--;
    }

    while(tab && idx){
        disp_int_buff[idx--] = tab_symbol;
        tab--;
    }

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_int16(int16_t val){

    uint8_t idx;
    bool minus = false;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val < 0){
        minus = true;
        val = -val;
    }

    if(val == 0)
        disp_int_buff[idx--] = '0';

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
    };

    if(minus && idx)
        disp_int_buff[idx--] = '-';

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_tab_int16(int16_t val, uint8_t tab, uint8_t tab_symbol){

    uint8_t idx;
    bool minus = false;

    idx = sizeof(disp_int_buff) - 1;
    disp_int_buff[idx--] = '\0';

    if(val < 0){
        minus = true;
        val = -val;
    }

    if(val == 0){
        disp_int_buff[idx--] = '0';
        if(tab) tab--;
    }

    while(val && idx){
        disp_int_buff[idx--] = (char)(val % 10) + '0';
        val = val / 10;
        if(tab) tab--;
    };

    if(minus && idx){
        disp_int_buff[idx--] = '-';
        if(tab) tab--;
    }

    while(tab && idx){
        disp_int_buff[idx--] = tab_symbol;
        tab--;
    }

    disp_puts(&disp_int_buff[++idx]);
}

//******************************************************************************
void disp_hex8(uint8_t val){

    disp_int_buff[0] = hex_digits_hi[val>>4];
    disp_int_buff[1] = hex_digits_hi[val & 0x0F];
    disp_int_buff[2] = '\0';

    disp_puts(disp_int_buff);
}

//******************************************************************************
void disp_hex16(uint16_t val){

    disp_int_buff[0] = hex_digits_hi[(val>>12) & 0xF];
    disp_int_buff[1] = hex_digits_hi[(val>>8) & 0xF];
    disp_int_buff[2] = hex_digits_hi[(val>>4) & 0xF];
    disp_int_buff[3] = hex_digits_hi[val & 0xF];
    disp_int_buff[4] = '\0';

    disp_puts(disp_int_buff);
}

//******************************************************************************
void disp_hex32(uint32_t val){

    uint16_t i;
    for(i = 0; i < 8; i++){
        disp_int_buff[7 - i] = hex_digits_hi[val & 0xF];
        val = val >> 4;
    }
    disp_int_buff[i] = '\0';

    disp_puts(disp_int_buff);
}

//******************************************************************************
/** @} */
