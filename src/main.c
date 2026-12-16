/*******************************************************************************
 * main - implements the main function and the basic algorithm/logic.
 ******************************************************************************/
//******************************************************************************
// Includes
//******************************************************************************
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "pico/stdlib.h"
#include "pico/aon_timer.h"
#include "hardware/irq.h"
#include "in_out.h"
#include "cli.h"
#include "utils.h"
#include "display.h"
#include "i2c_drv.h"
#include "i2c_rtc.h"
#include "i2c_mem.h"
#include "i2c_bh1750.h"
#include "i2c_manager.h"

#include "digits.h"

//******************************************************************************
// Defines
//******************************************************************************
#define BOLD_RED_TEXT   "\033[1;31m"
#define NORMAL_TEXT     "\033[0m"

//******************************************************************************
// Global variables
//******************************************************************************

// Convert lx value to display intensity
//                      0  1  2   3   4   5   6   7    8    9    10   11   12   13   14   15
const int lx_table[] = {0, 5, 10, 25, 40, 60, 80, 110, 140, 180, 220, 270, 320, 380, 440, 520};
const int lx_table_cnt = sizeof(lx_table) / sizeof(int);
int lx_to_display_intensity(int lx_value);
uint8_t lx_to_display_brightness(int lx_value);

// Display intensity
uint8_t display_brightness = 0;
uint8_t display_bright_new = 0;
int lx_val = 0;

// I2C bus (RTC, EEPROM, BH1750)
static i2c_drv_t i2c_bus;

static const i2c_drv_config_t i2c_bus_cfg = {
    .i2c          = i2c1,
    .baudrate     = 400000ul,
    .pin_sda      = 14,
    .pin_scl      = 15,
    .pull_up      = true,
    .irq_priority = PICO_HIGHEST_IRQ_PRIORITY,
};

/***************************************************************************//**
* @brief Get System Time in us
*        Warning! This is not safe in case of multi-core
* @return System Time in us
*******************************************************************************/
uint32_t get_sys_ustime(void)
{
    uint32_t lr = timer_hw->timelr;
    timer_hw->timehr;
    return lr;
}

/***************************************************************************//**
* @brief Callback when I2C RTC Set finished
* @param result [in] RTC Set result (i2c_err_t converted to int)
*******************************************************************************/
void callback_i2c_rtc_set(int result)
{
    i2c_err_t i2c_err = (i2c_err_t) result;
    if(i2c_err == i2c_success)
    {
        io_printf("callback_i2c_rtc_set success\r\n");
    }
    else{
        io_printf("callback_i2c_rtc_set error(%i)\r\n", i2c_err);
    }
}

/***************************************************************************//**
* @brief Display the list of all commands and their info
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_help(int argc, char ** args)
{
    cli_func_list();
    return true;
}

/***************************************************************************//**
* @brief Display a memdump (in hexadecimal format)
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_memdump(int argc, char ** args)
{
    long addr;
    int len;

    if(argc < 3)
        return false;

    if(!utils_get_long(&addr, args[1], CLI_WORD_SIZE))
        return false;

    if(!utils_get_int(&len, args[2], CLI_WORD_SIZE))
        return false;

    io_printf("memdump %0X %i:\r\n", addr, len);
    io_dump((unsigned char *) addr, len, addr);
    return true;
}

/***************************************************************************//**
* @brief Dummy function, displays the arguments count and their values
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_dummy(int argc, char ** args)
{
    io_printf("Hello from dummy. Arguments count=%i:\r\n", argc);

    int i;
    for(i = 0; i < argc; i++)
    {
        char * ptr = args[i];
        if((ptr != NULL) && (*ptr != '\0'))
            io_printf("Arg[%i] = >%s<\r\n", i, ptr);
        else
            io_printf("Arg[%i] -\r\n", i);
    }

    return true;
}

/***************************************************************************//**
* @brief Display registers
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
void cli_display_reg(unsigned long reg_addr)
{
    uint8_t * ptr_reg = (uint8_t *) reg_addr;
    io_printf("reg[%#x]: %02x %02x %02x %02x\r\n", (unsigned long)ptr_reg, ptr_reg[0], ptr_reg[1], ptr_reg[2], ptr_reg[3]);
}

bool cli_func_regdump(int argc, char ** args)
{
    io_puts("regdump\r\n");
    cli_display_reg(0xe000e100);
    return true;
}

/***************************************************************************//**
* @brief Execute a test
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_test(int argc, char ** args)
{
    long test_idx = 0;

    if(argc > 1){
        if(!utils_get_long(&test_idx, args[1], CLI_WORD_SIZE))
            return false;
    }

    /*
    if(argc > 2){
        if(!utils_get_long(&test_page, args[2], CLI_WORD_SIZE))
            return false;
    }
    */

    io_printf("test idx %i:\r\n", test_idx);

    if(test_idx == 1){

    }
    else {

    }

    return true;
}

/***************************************************************************//**
* @brief RTC read
*           rtc read
*
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_rtc_read(int argc, char ** args)
{
    io_printf("cli_func_rtc_read\r\n");
    i2c_err_t err = i2c_rtc_read_blocking();
    if(err == i2c_success){
        io_printf("cli_func_rtc_read success\r\n");
        struct tm * dt_ptr = i2c_rtc_get_datetime();
        if(dt_ptr != NULL)
        {
            io_puts("Ok\r\n");
            //io_printf("%2.2i:%2.2i:%2.2i  ", dt_ptr->hour, dt_ptr->min, dt_ptr->sec);
            //io_printf("%2.2i.%2.2i.%2.2i  ", dt_ptr->day, dt_ptr->month, dt_ptr->year);
            //io_printf("(%i)\r\n", dt_ptr->dotw);
            DATETIME_PRINTF_TIME(io_printf, "", *dt_ptr, " ");
            DATETIME_PRINTF_DATE(io_printf, "", *dt_ptr, "\r\n");
        }
        else{
            io_puts("Error: null\r\n");
        }
    }
    else{
        io_printf("cli_func_rtc_read error %i\r\n", (int) err);
    }
    return true;
}

/***************************************************************************//**
* @brief RTC set
*          rtc set <time> <date> [day] 
*
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_rtc_set(int argc, char ** args)
{
    if(argc < 4)
        return false;

    struct tm dt;
    // Convert time string (arg[2]) to datetime variable
    if(datetime_time_from_text(&dt, args[2], CLI_WORD_SIZE) < 0)
    {
        io_puts("Error: wrong time format, expected: hh:mm:ss\r\n");
        return true;
    }

    // Convert date string (arg[3]) to datetime variable
    dt.tm_wday = 1;
    if(datetime_date_from_text(&dt, args[3], CLI_WORD_SIZE) < 0)
    {
        io_puts("Error: wrong date format, expected: DD.MM.YY\r\n");
        return true;
    }

    // Day also provided?
    if(argc >= 5)
    {
        int val;
        if(!utils_get_int(&val, args[4], CLI_WORD_SIZE) || (val < 1) || (val > 7))
        {
            io_puts("Error: wrong day format, must be 1..7\r\n");
            return true;
        }
        dt.tm_wday = (int8_t) val;
    }

    io_printf("%2.2i:%2.2i:%2.2i  ", dt.tm_hour, dt.tm_min, dt.tm_sec);
    io_printf("%2.2i.%2.2i.%2.2i  ", dt.tm_mday, dt.tm_mon, dt.tm_year);
    io_printf("(%i)\r\n", dt.tm_wday);

    // Write RTC in blocking mode
    /*
    if(i2c_rtc_write_blocking(&dt) == i2c_success){
        io_printf("success\r\n");
    }
    else{
        io_printf("error\r\n");
    }
    */
    i2c_man_req_rtc_set(&dt, callback_i2c_rtc_set);

    return true;
}

/***************************************************************************//**
* @brief Change display brightness
* @param argc [in] - arguments count
* @param args [in] - array with pointers to arguments string
* @return true if function successfully executed, false in case of error
*******************************************************************************/
bool cli_func_contrast(int argc, char ** args)
{
    long val = 0;

    if(argc > 1){
        if(!utils_get_long(&val, args[1], CLI_WORD_SIZE))
            return false;
    }

    // Clamp before the cast so e.g. 300 does not wrap to 44
    if(val < 0)   val = 0;
    if(val > 100) val = 100;

    io_printf("brightness %i\r\n", (int) val);

    return disp_set_brightness((uint8_t) val);
}

/***************************************************************************//**
* @brief Display Time in 7-Segments Digits
*******************************************************************************/
void display_time(struct tm * ptr_time){

    static uint32_t tmr100ms_cnt = 0;
    static uint32_t dot_blink_cnt = 0;

    if(aon_timer_get_time_calendar(ptr_time)){

        disp_clear();

        if(ptr_time->tm_hour >= 10)
            disp_image(0,  0, digits_8x30[ptr_time->tm_hour / 10]);
        disp_image(0, 30, digits_8x30[ptr_time->tm_hour % 10]);

        disp_image(0, 68, digits_8x30[ptr_time->tm_min / 10]);
        disp_image(0, 98, digits_8x30[ptr_time->tm_min % 10]);

        if(++tmr100ms_cnt > 4){
            tmr100ms_cnt = 0;
            dot_blink_cnt++;
        }

        if(dot_blink_cnt & 1){
            disp_image(2, 62, &digits_dot);
            disp_image(5, 61, &digits_dot);
        }

        disp_set_font(disp_font_8);
        disp_goto(1, 0);
        disp_uint32(lx_val);
        disp_goto(2, 0);
        disp_uint32(display_brightness);

        /*
        disp_set_font(disp_font_48);
        disp_goto(0, 0);
        disp_tab_uint32(act_time.tm_hour, 2, '0');
        //disp_puts(":");
        disp_tab_uint32(act_time.tm_min, 2, '0');
        disp_goto(6, 112);
        disp_set_font(disp_font_16);
        //disp_puts(":");
        disp_tab_uint32(act_time.tm_sec, 2, '0');
        disp_v_line(64, 0, 63);
        */
    }
}

/***************************************************************************//**
* @brief Main function
*******************************************************************************/
int main(void)
{
    stdio_init_all();

    const uint LED_PIN = PICO_DEFAULT_LED_PIN;   // not on Pico W, see note below
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);

    gpio_init(TP1_PIN);
    gpio_init(TP2_PIN);
    gpio_init(TP3_PIN);
    gpio_set_dir(TP1_PIN, GPIO_OUT);
    gpio_set_dir(TP2_PIN, GPIO_OUT);
    gpio_set_dir(TP3_PIN, GPIO_OUT);
    gpio_put(TP1_PIN, 0);
    gpio_put(TP2_PIN, 0);
    gpio_put(TP3_PIN, 0);

    io_init();
    
    cli_init();
    io_puts("Hello world, " BOLD_RED_TEXT "how are you" NORMAL_TEXT " today!\r\n");

    cli_add_func("?",        NULL,  cli_func_help,          "?");
    cli_add_func("help",     NULL,  cli_func_help,          "help");
    cli_add_func("memdump",  NULL,  cli_func_memdump,       "memdump <addr> <len>");
    cli_add_func("regdump",  NULL,  cli_func_regdump,       "regdump");
    cli_add_func("dummy",    NULL,  cli_func_dummy,         "dummy");
    cli_add_func("test",     NULL,  cli_func_test,          "test <nr>");
    cli_add_func("rtc",    "read",  cli_func_rtc_read,      "rtc_read");
    cli_add_func("rtc",     "set",  cli_func_rtc_set,       "rtc set <time> <date>");  
    cli_add_func("contrast", NULL,  cli_func_contrast,      "contrast <contast> <vcomh> <precharge>");

    disp_init();
    if(!i2c_drv_init(&i2c_bus, &i2c_bus_cfg))
        io_puts("Error: i2c_drv_init failed\r\n");
    i2c_rtc_init(&i2c_bus);
    i2c_mem_init(&i2c_bus);
    i2c_bh1750_init(&i2c_bus);
    i2c_man_init();

    struct tm act_time;

    // Read RTC Time
    if(i2c_rtc_read_blocking() == i2c_success){

        struct tm * t = i2c_rtc_get_datetime();
        memcpy(&act_time, t, sizeof(act_time));

        // Normalize fields and fills in tm_wday
        mktime(&act_time);

        // Start the AON timer
        if(!aon_timer_start_calendar(&act_time)) {
            //!!! Failed to start AON timer
            io_puts(BOLD_RED_TEXT "Failed to start AON timer, " NORMAL_TEXT "\r\n");
            //return 1;
        }
    }

    uint32_t new_time = get_sys_ustime();
    uint32_t sys_time_100ms = new_time;

    uint32_t rtc_rd_cnt = 0;
    uint32_t min_cnt = 0;

    while (true) {

        TP_TGL(TP1_PIN); //!!! to be deleted

        new_time = get_sys_ustime();

        // I2C RTC, BH1750, memory poll
        i2c_man_update_t updated_val = i2c_man_poll(new_time);
        if(updated_val == i2c_man_update_rtc){
            struct tm * t = i2c_rtc_get_datetime();
            memcpy(&act_time, t, sizeof(act_time));

            // Normalize fields and fills in tm_wday
            mktime(&act_time);

            // Set the AON timer
            aon_timer_set_time_calendar(&act_time);
        }
        else if(updated_val == i2c_man_update_bh1750){

            lx_val = i2c_bh1750_get_val();
            display_bright_new = lx_to_display_brightness(lx_val);
            if(display_bright_new != display_brightness){
                if(display_bright_new > display_brightness)
                    display_brightness++;
                else
                    display_brightness--;
                disp_set_brightness(display_brightness);
            }
        }
            
        // Get 100ms difference
        if(get_diff_ustime(new_time, sys_time_100ms) >= 100000){
            sys_time_100ms = new_time;
            display_time(&act_time);
        }

        cli_poll();
        disp_poll();
    }
}

/***************************************************************************//**
* @brief Convert lx value to display intensity
* @param lx_value [in] lx value
* @return new display intensity based on lx
*******************************************************************************/
int lx_to_display_intensity(int lx_value)
{
    int idx;
    for(idx = 1; idx < lx_table_cnt; idx++)
    {
        if(lx_value < lx_table[idx])
            break;
    }
    return (idx - 1);
}

uint8_t lx_to_display_brightness(int lx_value)
{
    int brightness = 100;
    for(int idx = 1; idx < lx_table_cnt; idx++)
    {
        if(lx_value < lx_table[idx]){
            brightness = ((idx - 1) * 100) / lx_table_cnt;
            break;
        }
    }
    if(brightness > 100)
        brightness = 100;
    return (uint8_t) brightness;
}
