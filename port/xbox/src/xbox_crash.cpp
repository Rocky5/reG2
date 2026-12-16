// What went wrong, in reG2.log: the Xbox shows nothing when a game crashes or hangs.
// The addresses are the link map's (build/app_obj/reG2.map of the same build), function by function.
#undef CloseHandle
#include <xtl.h>
#include "port_platform.hpp"
#include "reg2_commit.h"
#include "reg2_version.h"
#include <stdio.h>

extern "C" void* __stdcall KeGetCurrentThread(void);
extern "C" BOOLEAN __stdcall MmIsAddressValid(void* pAddress);

// Counted at every present (xbox_d3d8_renderer.cpp)
volatile unsigned gXboxPresents;

namespace
{
const DWORD kImageBase = 0x10000;
const DWORD kHangMs = 30000; // longer than any load
const int kMaxFrames = 40;

// The start of the kernel's KTHREAD
struct ThreadStart
{
    BYTE mHeader[0x1C];
    DWORD mStackBase;
    DWORD mStackLimit;
    DWORD mStackPointer; // where it stopped, while another thread runs
};

ThreadStart* sMainThread;

void Write(const char* format, ...)
{
    char line[256];
    va_list args;
    va_start(args, format);
    const int n = _vsnprintf(line, sizeof(line) - 1, format, args);
    va_end(args);
    const size_t size = n < 0 ? sizeof(line) - 1 : static_cast<size_t>(n);
    line[size] = 0;
    OutputDebugStringA(line);
    port_LogWrite(line, size);
}

// Whether a call instruction ends right before this address
bool AfterCall(DWORD address)
{
    const DWORD imageEnd = kImageBase + *reinterpret_cast<const DWORD*>(kImageBase + 0x10C);
    if (address < kImageBase + 0x1000 || address >= imageEnd || !MmIsAddressValid(reinterpret_cast<void*>(address - 7)) ||
        !MmIsAddressValid(reinterpret_cast<void*>(address)))
    {
        return false;
    }
    const BYTE* p = reinterpret_cast<const BYTE*>(address);
    return p[-5] == 0xE8 || (p[-2] == 0xFF && (p[-1] & 0x38) == 0x10) || (p[-3] == 0xFF && (p[-2] & 0x38) == 0x10) ||
        (p[-6] == 0xFF && (p[-5] & 0x38) == 0x10) || (p[-7] == 0xFF && (p[-6] & 0x38) == 0x10);
}

// Return addresses on the stack, the latest call first. Stale ones may be among them.
void WriteStack(DWORD pointer, DWORD limit, DWORD base)
{
    Write("Stack: %lu KB used of %lu KB\r\n", (base - pointer) / 1024, (base - limit) / 1024);
    int count = 0;
    for (DWORD at = pointer & ~3u; at + 4 <= base && count < kMaxFrames; at += 4)
    {
        if (!MmIsAddressValid(reinterpret_cast<void*>(at)))
        {
            break;
        }
        const DWORD value = *reinterpret_cast<const DWORD*>(at);
        if (AfterCall(value))
        {
            Write("  #%02d %08lx\r\n", count++, value);
        }
    }
}

void WriteMemory()
{
    MEMORYSTATUS ms = {};
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatus(&ms);
    Write("reG2 %s %s, RAM free: %lu KB of %lu MB, %u frames presented\r\n", GTA2_VERSION, GTA2_COMMIT, ms.dwAvailPhys / 1024,
          ms.dwTotalPhys / (1024 * 1024), gXboxPresents);
}

LONG WINAPI OnException(EXCEPTION_POINTERS* pInfo)
{
    static LONG sReported;
    if (_InterlockedExchange(&sReported, 1))
    {
        return EXCEPTION_CONTINUE_SEARCH;
    }
    const EXCEPTION_RECORD& record = *pInfo->ExceptionRecord;
    const CONTEXT& c = *pInfo->ContextRecord;
    Write("CRASH: exception %08lx at %08lx\r\n", record.ExceptionCode, reinterpret_cast<DWORD>(record.ExceptionAddress));
    if (record.ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record.NumberParameters >= 2)
    {
        Write("%s address %08lx\r\n", record.ExceptionInformation[0] ? "Writing" : "Reading",
              static_cast<DWORD>(record.ExceptionInformation[1]));
    }
    WriteMemory();
    Write("eax %08lx ebx %08lx ecx %08lx edx %08lx esi %08lx edi %08lx ebp %08lx esp %08lx eip %08lx\r\n", c.Eax, c.Ebx, c.Ecx,
          c.Edx, c.Esi, c.Edi, c.Ebp, c.Esp, c.Eip);
    const ThreadStart* pThread = static_cast<const ThreadStart*>(KeGetCurrentThread());
    Write("%s thread\r\n", pThread == sMainThread ? "Game" : "Another");
    WriteStack(c.Esp, pThread->mStackLimit, pThread->mStackBase);
    Write("End of the crash report\r\n");
    return EXCEPTION_CONTINUE_SEARCH;
}

// Above the game's priority: while this runs the game's thread has stopped, its stack pointer saved
DWORD WINAPI WatchForHang(void*)
{
    unsigned last = 0;
    DWORD since = GetTickCount();
    bool reported = false;
    for (;;)
    {
        Sleep(500);
        const unsigned presents = gXboxPresents;
        const DWORD now = GetTickCount();
        if (presents != last || !presents)
        {
            last = presents;
            since = now;
            reported = false;
        }
        else if (!reported && now - since >= kHangMs)
        {
            reported = true;
            const ThreadStart t = *sMainThread;
            Write("HANG: no frame for %lu seconds\r\n", kHangMs / 1000);
            WriteMemory();
            if (t.mStackPointer >= t.mStackLimit && t.mStackPointer < t.mStackBase)
            {
                WriteStack(t.mStackPointer, t.mStackLimit, t.mStackBase);
            }
            Write("End of the hang report\r\n");
        }
    }
}
} // namespace

void port_InstallCrashHandler()
{
    sMainThread = static_cast<ThreadStart*>(KeGetCurrentThread());
    SetUnhandledExceptionFilter(OnException);
    HANDLE thread = CreateThread(NULL, 16 * 1024, WatchForHang, NULL, CREATE_SUSPENDED, NULL);
    if (thread)
    {
        SetThreadPriority(thread, THREAD_PRIORITY_HIGHEST);
        ResumeThread(thread);
        CloseHandle(thread);
    }
}

void port_InstallCrashReport()
{
}
