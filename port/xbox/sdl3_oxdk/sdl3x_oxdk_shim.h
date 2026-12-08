/* Force-included before RXDK-SDL3 C files when compiling with OXDK (MS XDK). */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

long _InterlockedIncrement(long volatile *Addend);
long _InterlockedDecrement(long volatile *Addend);
long _InterlockedExchange(long volatile *Target, long Value);
long _InterlockedExchangeAdd(long volatile *Addend, long Value);
long _InterlockedCompareExchange(long volatile *Destination, long Exchange, long Comparand);
void _ReadWriteBarrier(void);

/* Kernel delay function used by RXDK-SDL3/src/timer/xboxog/SDL_systimer.c */
#ifndef UserMode
#define UserMode 1
#endif
typedef union _LARGE_INTEGER LARGE_INTEGER;
long __stdcall KeDelayExecutionThread(char WaitMode, unsigned char Alertable, LARGE_INTEGER *Interval);

#ifdef __cplusplus
}
#endif

#ifndef InterlockedIncrement
#define InterlockedIncrement _InterlockedIncrement
#endif
#ifndef InterlockedDecrement
#define InterlockedDecrement _InterlockedDecrement
#endif
#ifndef InterlockedExchange
#define InterlockedExchange _InterlockedExchange
#endif
#ifndef InterlockedExchangeAdd
#define InterlockedExchangeAdd _InterlockedExchangeAdd
#endif
#ifndef InterlockedCompareExchange
#define InterlockedCompareExchange _InterlockedCompareExchange
#endif
