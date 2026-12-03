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
 * datetime_utils - the module implements useful functions to work with the
 * tm data structure.
 ******************************************************************************/

//******************************************************************************
// Includes
//******************************************************************************
#include <stdint.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h> // memcpy

#include "datetime_utils.h"
#include "utils.h"

//******************************************************************************
// Function Prototypes
//******************************************************************************

//******************************************************************************
// Global Variables
//******************************************************************************

/***************************************************************************//**
* @brief Convert Text representing time in format "hh:mm:ss" to struct tm
* @param out [out] pointer to struct tm where the converted date and time is stored
* @param in_str [in] text containing the time
* @param in_max_len [in] maximal length of the text
* @return End position in in_str of the extracted time or -1 in case of error
*******************************************************************************/
int datetime_time_from_text(struct tm * out, const char * in_str, int in_max_len)
{
    int val, res, pos;
 
    if(!out || !in_str || (in_max_len <= 0))
        return -1;

    // Extract hours (valid values: 0..23)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 0) || (val > 23))
        return -1;

    out->tm_hour = val;

    // Check ':' symbol
    if((res >= in_max_len) || (in_str[res] != ':'))
        return -1;

    res++;
    in_max_len -= res;
    in_str += res;
    pos = res;

    // Extract minutes (valid values: 0..59)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 0) || (val > 59))
        return -1;

    out->tm_min = val;

    // Check ':' symbol
    if((res >= in_max_len) || (in_str[res] != ':'))
        return -1;

    res++;
    in_max_len -= res;
    in_str += res;
    pos += res;

    // Extract seconds (valid values: 0..59)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 0) || (val > 59))
        return -1;

    out->tm_sec = val;
    in_max_len -= res;
    pos += res;

    // If there are symbols left in string, check the next symbol
    // only space (' ', '\t') or null ('\0') is allowed to follow
    if((in_max_len > 0) && (in_str[res] != ' ') && (in_str[res] != '\t') && (in_str[res] != '\0'))
        return -1;

    return pos;
}

/***************************************************************************//**
* @brief Convert Text representing date in format "DD.MM.YY" to struct tm
* @param out [out] pointer to struct tm variable where the converted date is stored
* @param in_str [in] text containing the date
* @param in_max_len [in] maximal length of the text
* @return End position in in_str of the extracted date or -1 in case of error
*******************************************************************************/
int datetime_date_from_text(struct tm * out, const char * in_str, int in_max_len)
{
    int val, res, pos;

    if(!out || !in_str || (in_max_len <= 0))
        return -1;

    // Extract day (valid values: 1..31)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 1) || (val > 31))
        return -1;

    out->tm_mday = val;

    // Check '.' symbol
    if((res >= in_max_len) || (in_str[res] != '.'))
        return -1;

    res++;
    in_max_len -= res;
    in_str += res;
    pos = res;

    // Extract month (valid values: 1..12)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 1) || (val > 12))
        return -1;

    out->tm_mon = val;

    // Check '.' symbol
    if((res >= in_max_len) || (in_str[res] != '.'))
        return -1;

    res++;
    in_max_len -= res;
    in_str += res;
    pos += res;

    // Extract year (valid values 0..4095)
    res = utils_extract_int(&val, in_str, in_max_len);
    if((res < 0) || (val < 0) || (val > 4095))
        return -1;

    out->tm_year = val;
    in_max_len -= res;
    pos += res;

    // If there are symbols left in string, check the next symbol
    // only space (' ', '\t') or null ('\0') is allowed to follow
    if((in_max_len > 0) && (in_str[res] != ' ') && (in_str[res] != '\t') && (in_str[res] != '\0'))
        return -1;

    return pos;
}

/***************************************************************************//**
* @brief Check if in_time contains a valid time
* @param in_time [in] pointer to time variable to check
* @return true - in_time contains a valid time, or false in case if not
*******************************************************************************/
bool datetime_is_valid_time(const struct tm * in_time)
{
    if(!in_time)
        return false;
    if((in_time->tm_sec < 0) || (in_time->tm_sec > 59))
        return false;
    if((in_time->tm_min < 0) || (in_time->tm_min > 59)) 
        return false;
    if((in_time->tm_hour < 0) || (in_time->tm_hour > 23))
        return false;
    return true;
}

/***************************************************************************//**
* @brief Check if in_date contains a valid date
* @param in_date [in] pointer to date variable to check
* @return true - in_date contains a valid date, or false in case if not
*******************************************************************************/
bool datetime_is_valid_date(const struct tm * in_date)
{
    if(!in_date)
        return false;
    if((in_date->tm_mday < 1) || (in_date->tm_mday > 31))
        return false;
    if((in_date->tm_mon < 1) || (in_date->tm_mon > 12))
        return false;
    if((in_date->tm_year < 0) || (in_date->tm_year > 4095))
        return false;
    if((in_date->tm_wday < 0) || (in_date->tm_wday > 6))
        return false;
    return true;
}

/***************************************************************************//**
* @brief Check if struct tm contains valid values
* @param in_datetime [in] pointer to struct tm variable to check
* @return true - in_datetime contains valid data, or false in case if not
*******************************************************************************/
bool datetime_is_valid(const struct tm * in_datetime)
{
    return (datetime_is_valid_time(in_datetime) && datetime_is_valid_date(in_datetime));
}

/***************************************************************************//**
* @brief Clear time (set to: 00:00:00)
* @param ptr_time [in/out] pointer to struct tm structure to clear time
*******************************************************************************/
void datetime_clear_time(struct tm * ptr_time)
{
    if(ptr_time)
    {
        ptr_time->tm_hour = 0;
        ptr_time->tm_min = 0;
        ptr_time->tm_sec = 0;
    }
}

/***************************************************************************//**
* @brief Clear date structure (set to 01.01.2000)
* @param ptr_date [in/out] pointer to struct tm to clear
*******************************************************************************/
void datetime_clear_date(struct tm * ptr_date)
{
    if(ptr_date)
    {
        ptr_date->tm_wday = 0;
        ptr_date->tm_mday = 1;
        ptr_date->tm_mon = 1;
        ptr_date->tm_year = 2000;
    }
}

/***************************************************************************//**
* @brief Clear struct tm (set to: 00:00:00 01.01.2000)
* @param dt [in/out] pointer to struct tm to clear
*******************************************************************************/
void datetime_clear(struct tm * dt)
{
    datetime_clear_time(dt);
    datetime_clear_date(dt);
}

/***************************************************************************//**
* @brief Copy source struct tm to destination struct tm
* @param in_dt [in] pointer to source struct tm
* @param out_dt [out] pointer to destination struct tm
*******************************************************************************/
void datetime_copy(struct tm * out_dt, const struct tm * in_dt)
{
    if(out_dt && in_dt)
    {
        memcpy(out_dt, in_dt, sizeof(*out_dt));
    }
}

/***************************************************************************//**
* @brief Add seconds to time (doesn't work with negative values for sec)
* @param time [in/out] pointer to time variable to add seconds to
* @param sec [in] secnds to add to time (only positive values)
* @return days
*******************************************************************************/
int datetime_add_sec(struct tm * time, int sec)
{
    if(!time)
        return 0;

    int sec_new = sec + time->tm_sec;
    time->tm_sec = (sec_new % 60);

    int min_new = time->tm_min + (sec_new / 60);
    time->tm_min = (min_new % 60);

    int hr_new = time->tm_hour + (min_new / 60);
    time->tm_hour = (hr_new % 24);

    return (hr_new / 24);
}

/***************************************************************************//**
* @brief Compare two time variables
* @param time1 [in] time variable 1 to compare
* @param time2 [in] time variable 2 to compare
* @return  0: time1 == time2
*         -1: time1 < time 2
*         +1: time1 > time 2
*******************************************************************************/
int datetime_time_compare(const struct tm * time1, const struct tm * time2)
{
    if(time1->tm_hour < time2->tm_hour)
        return -1;
    else if(time1->tm_hour > time2->tm_hour)
        return 1;

    if(time1->tm_min < time2->tm_min)
        return -1;
    else if(time1->tm_min > time2->tm_min)
        return 1;

    if(time1->tm_sec < time2->tm_sec)
        return -1;
    else if(time1->tm_sec > time2->tm_sec)
        return 1;

    return 0;
}

/***************************************************************************//**
* @brief Compare two date variables
* @param date1 [in] date variable 1
* @param date2 [in] date variable 2
* @return  0: date1 == date2
*         -1: date1 < date 2
*         +1: date1 > date 2
*******************************************************************************/
int datetime_date_compare(const struct tm * date1, const struct tm * date2)
{
    if(date1->tm_year < date2->tm_year)
        return -1;
    else if(date1->tm_year > date2->tm_year)
        return 1;

    if(date1->tm_mon < date2->tm_mon)
        return -1;
    else if(date1->tm_mon > date2->tm_mon)
        return 1;

    if(date1->tm_mday < date2->tm_mday)
        return -1;
    else if(date1->tm_mday > date2->tm_mday)
        return 1;

    return 0;
}

/***************************************************************************//**
* @brief Compare two struct tm variables
* @param dt1 [in] pointer to struct tm variable 1
* @param dt2 [in] pointer to struct tm variable 2
* @return  0: datetime1 == datetime2
*         -1: datetime 1 < datetime 2
*         +1: datetime 1 > datetime 2
*******************************************************************************/
int datetime_compare(const struct tm * dt1, const struct tm * dt2)
{
    int res = datetime_date_compare(dt1, dt2);
    if(!res)
        return datetime_time_compare(dt1, dt2);
    return res;
}

/***************************************************************************//**
* @brief Check if two struct tm variables are equal
* @param dt1 [in] pointer to struct tm variable 1
* @param dt2 [in] pointer to struct tm variable 2
* @return true if both struct tm variables are the same or false if not
*******************************************************************************/
bool datetime_is_equal(const struct tm * dt1, const struct tm * dt2)
{
    return (memcmp(dt1, dt2, sizeof(*dt1)) == 0);
}
