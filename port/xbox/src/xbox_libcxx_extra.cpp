// Extra libc++ / runtime glue needed by reG2 under OXDK (OXDK_LIBCXX=1).
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <thread>

// C++14 sized array delete (OXDK libcxx_runtime.cpp defines scalar sized delete only).
void __cdecl operator delete[](void* p, std::size_t) noexcept
{
    ::operator delete[](p);
}

// libc++ declares extern template for __sort<__less<float, float>&, float*> expecting libc++.a.
extern "C" void __stdcall xbox_libcxx_sort_float(float* first, float* last, void*)
    asm("??$__sort@AAU?$__less@MM@__1@std@@PAM@__1@std@@YGXPAM0AAU?$__less@MM@01@@Z");

void __stdcall xbox_libcxx_sort_float(float* first, float* last, void*)
{
    const ptrdiff_t n = last - first;
    for (ptrdiff_t gap = n / 2; gap > 0; gap /= 2)
    {
        for (ptrdiff_t i = gap; i < n; i++)
        {
            const float tmp = first[i];
            ptrdiff_t j = i;
            for (; j >= gap && tmp < first[j - gap]; j -= gap)
            {
                first[j] = first[j - gap];
            }
            first[j] = tmp;
        }
    }
}

namespace std {
inline namespace __1 {

namespace chrono {

steady_clock::time_point steady_clock::now() noexcept
{
    static LARGE_INTEGER sFreq = {};
    static LARGE_INTEGER sBase = {};
    if (sFreq.QuadPart == 0)
    {
        QueryPerformanceFrequency(&sFreq);
        QueryPerformanceCounter(&sBase);
    }
    LARGE_INTEGER counter = {};
    QueryPerformanceCounter(&counter);
    if (sFreq.QuadPart > 0)
    {
        // Overflow-safe scaling: Xbox QPC runs at CPU/RDTSC frequency (~733 MHz), so
        // (counter * 1e9) would overflow signed 64-bit after ~12.5 seconds of uptime.
        const unsigned long long delta = static_cast<unsigned long long>(counter.QuadPart - sBase.QuadPart);
        const unsigned long long freq = static_cast<unsigned long long>(sFreq.QuadPart);
        const unsigned long long sec = delta / freq;
        const unsigned long long rem = delta % freq;
        const long long ns = static_cast<long long>(sec * 1000000000ULL + (rem * 1000000000ULL) / freq);
        return time_point(duration(ns));
    }
    return time_point(duration(static_cast<long long>(SDL_GetTicksNS())));
}

} // namespace chrono

namespace this_thread {

void sleep_for(const chrono::nanoseconds& ns)
{
    if (ns.count() > 0)
    {
        SDL_DelayPrecise(static_cast<Uint64>(ns.count()));
    }
}

} // namespace this_thread
} // namespace __1
} // namespace std
