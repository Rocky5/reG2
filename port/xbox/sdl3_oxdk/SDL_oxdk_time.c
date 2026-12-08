/*
 * XAPI-backed calendar time for RXDK-SDL3 under OXDK (MS XDK).
 * Replaces src/time/unix/SDL_systime.c.
 */
#include "SDL_internal.h"

#ifdef SDL_TIME_XBOXOG

#include "time/SDL_time_c.h"
#include "core/xboxog/SDL_xboxog.h"

void SDL_GetSystemTimeLocalePreferences(SDL_DateFormat *df, SDL_TimeFormat *tf)
{
    if (df) {
        *df = SDL_DATE_FORMAT_YYYYMMDD;
    }
    if (tf) {
        *tf = SDL_TIME_FORMAT_24HR;
    }
}

bool SDL_GetCurrentTime(SDL_Time *ticks)
{
    FILETIME ft;
    if (!ticks) {
        return SDL_InvalidParamError("ticks");
    }
    GetSystemTimeAsFileTime(&ft);
    *ticks = SDL_TimeFromWindows(ft.dwLowDateTime, ft.dwHighDateTime);
    return true;
}

bool SDL_TimeToDateTime(SDL_Time ticks, SDL_DateTime *dt, bool localTime)
{
    FILETIME ft, lft;
    SYSTEMTIME st;
    Uint32 low = 0, high = 0;

    if (!dt) {
        return SDL_InvalidParamError("dt");
    }
    SDL_TimeToWindows(ticks, &low, &high);
    ft.dwLowDateTime = low;
    ft.dwHighDateTime = high;

    if (localTime && FileTimeToLocalFileTime(&ft, &lft)) {
        FileTimeToSystemTime(&lft, &st);
    } else {
        FileTimeToSystemTime(&ft, &st);
    }

    SDL_zerop(dt);
    dt->year = st.wYear;
    dt->month = st.wMonth;
    dt->day = st.wDay;
    dt->hour = st.wHour;
    dt->minute = st.wMinute;
    dt->second = st.wSecond;
    dt->nanosecond = (int)(ticks % SDL_NS_PER_SECOND);
    if (dt->nanosecond < 0) {
        dt->nanosecond += SDL_NS_PER_SECOND;
    }
    dt->day_of_week = st.wDayOfWeek;
    dt->utc_offset = 0;
    return true;
}

#endif /* SDL_TIME_XBOXOG */
