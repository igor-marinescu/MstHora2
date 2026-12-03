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
#ifndef DATETIME_UTILS_H
#define DATETIME_UTILS_H

//******************************************************************************
// Includes
//******************************************************************************
#include "time.h"

//******************************************************************************
// Defines
//******************************************************************************

/*
struct tm {
    int tm_sec;    // 0–60 (60 allows for a leap second)
    int tm_min;    // 0–59
    int tm_hour;   // 0–23
    int tm_mday;   // 1–31
    int tm_mon;    // 0–11   (0 = January)
    int tm_year;   // years since 1900  (2026 → 126)
    int tm_wday;   // 0–6    (0 = Sunday)
    int tm_yday;   // 0–365
    int tm_isdst;  // daylight saving flag
};
*/

#define DATETIME_PRINTF_TIME(func,prefix,dt,suffix) \
        (func)(prefix "%2.2i:%2.2i:%2.2i" suffix, (dt).tm_hour, (dt).tm_min, (dt).tm_sec)
#define DATETIME_PRINTF_DATE(func,prefix,dt,suffix) \
        (func)(prefix "%2.2i.%2.2i.%4.4i (%i)" suffix, (dt).tm_mday, (dt).tm_mon, (dt).tm_year, (dt).tm_wday)

//******************************************************************************
// Exported Functions
//******************************************************************************

// Convert Text representing time in format "hh:mm:ss" to struct tm
int datetime_time_from_text(struct tm * out, const char * in_str, int in_max_len);

// Convert Text representing date in format "DD.MM.YY" to struct tm
int datetime_date_from_text(struct tm * out, const char * in_str, int in_max_len);

// Check if in_time contains a valid time
bool datetime_is_valid_time(const struct tm * in_time);

// Check if in_date contains a valid date
bool datetime_is_valid_date(const struct tm * in_date);

// Check if datetime contains valid values
bool datetime_is_valid(const struct tm * in_datetime);

// Clear time structure (set to: 00:00:00)
void datetime_clear_time(struct tm * ptr_time);

// Clear date structure (set to 01.01.2000)
void datetime_clear_date(struct tm * ptr_date);

// Clear datetime variable (set to: 00:00:00 01.01.2000)
void datetime_clear(struct tm * dt);

// Copy source datetime to destination datetime
void datetime_copy(struct tm * out_dt, const struct tm * in_dt);

// Add seconds to time
int datetime_add_sec(struct tm * time, int sec);

// Compare two time variables
int datetime_time_compare(const struct tm * time1, const struct tm * time2);

// Compare two date variables
int datetime_date_compare(const struct tm * date1, const struct tm * date2);

// Compare two datetime variables
int datetime_compare(const struct tm * dt1, const struct tm * dt2);

// Check if two datetime variables are equal
bool datetime_is_equal(const struct tm * dt1, const struct tm * dt2);

//******************************************************************************
#endif /* DATETIME_UTILS_H */
