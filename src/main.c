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
#include "in_out.h"
#include "cli.h"
#include "utils.h"
#include "display.h"
#include "i2c_drv.h"
#include "i2c_rtc.h"

#include "digits.h"

//******************************************************************************
// Defines
//******************************************************************************
#define BOLD_RED_TEXT   "\033[1;31m"
#define NORMAL_TEXT     "\033[0m"
#define TP1_PIN         22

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
    long test_page = 0;
    long test_idx = 0;

    if(argc > 1){
        if(!utils_get_long(&test_idx, args[1], CLI_WORD_SIZE))
            return false;
    }

    if(argc > 2){
        if(!utils_get_long(&test_page, args[2], CLI_WORD_SIZE))
            return false;
    }

    io_printf("test page %i idx %i:\r\n", test_page, test_idx);

    if(test_idx == 1){
        disp_set_font(disp_font_8);
        disp_goto(2, 20);
        disp_puts("Hello World!");
    }
    else if(test_idx == 2){
        disp_set_font(disp_font_16);
        disp_goto(4, 30);
        disp_puts("Igoras");
    }
    else {
        disp_clear();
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
    if(i2c_rtc_write_blocking(&dt) == i2c_success){
        io_printf("success\r\n");
    }
    else{
        io_printf("error\r\n");
    }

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

    uint8_t contrast = 0;
    uint8_t vcomh = 0;
    uint8_t precharge = 0;

    if(argc > 1){
        if(!utils_get_long(&val, args[1], CLI_WORD_SIZE))
            return false;
    }

    contrast = (uint8_t) val;

    if(argc > 2){
        if(!utils_get_long(&val, args[2], CLI_WORD_SIZE))
            return false;
    }

    vcomh = (uint8_t) val;

    if(argc > 3){
        if(!utils_get_long(&val, args[3], CLI_WORD_SIZE))
            return false;
    }

    precharge = (uint8_t) val;

    io_printf("contrast %i %i %i\r\n", contrast, vcomh, precharge);

    disp_set_brightness(contrast, vcomh, precharge);
    return true;
}

/***************************************************************************//**
* @brief Display Time in 7-Segments Digits
*******************************************************************************/
void display_time(struct tm * ptr_time){

    static uint32_t tmr100ms_cnt = 0;
    static uint32_t dot_blink_cnt = 0;

    disp_clear();

    if(aon_timer_get_time_calendar(ptr_time)){
        disp_clear();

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
    gpio_set_dir(TP1_PIN, GPIO_OUT);
    gpio_put(TP1_PIN, 0);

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
    i2c_drv_init();
    i2c_drv_set_utime_func(get_sys_ustime);
    i2c_rtc_init();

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

    uint32_t sys_time = get_sys_ustime();
    uint32_t new_time;
    uint32_t sys_cycle = 0;
    uint32_t rtc_rd_cnt = 0;
    uint32_t min_cnt = 0;

    while (true) {
        //gpio_put(LED_PIN, 1);
        //printf("Hello from my project!\n");
        //sleep_ms(500);
        //gpio_put(LED_PIN, 0);
        //sleep_ms(500);

        //char buf[32];
        //strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
        //printf("%s\n", buf);

        // Get 100ms difference
        new_time = get_sys_ustime();
        if(get_diff_ustime(new_time, sys_time) >= 100000){

            sys_time = new_time;
            sys_cycle++;
            //gpio_put(TP1_PIN, (sys_cycle & 1) ? 1 : 0);

            display_time(&act_time);

            // Every 1 min re-read RTC (1min = 60sec = 60000ms -> 60.000ms/100ms = 600)
            // and adjust display contrast
            rtc_rd_cnt++;
            if(rtc_rd_cnt >= 600){
                rtc_rd_cnt = 0;

                min_cnt++;
                //gpio_put(TP1_PIN, (min_cnt & 1) ? 1 : 0);

                // Read RTC Time
                if(i2c_rtc_read_blocking() == i2c_success){

                    struct tm * t = i2c_rtc_get_datetime();
                    memcpy(&act_time, t, sizeof(act_time));

                    // Normalize fields and fills in tm_wday
                    mktime(&act_time);

                    // Set the AON timer
                    aon_timer_set_time_calendar(&act_time);
                }

                // Set display contrast
                if((act_time.tm_hour >= 16) && (act_time.tm_hour <= 5)){
                    // Minimal contrast
                    disp_set_brightness(0, 0, 0x11);
                }
                else {
                    // Medium contrast
                    disp_set_brightness(0x7F, 0x34, 0x82);
                }
            }
        }

        cli_poll();
        disp_poll();
    }
}
