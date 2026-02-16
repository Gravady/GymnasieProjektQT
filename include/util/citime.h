#ifndef TIME_H
#define TIME_H

#include <include/windows/win.h>

#include <string>
#include <cstdio>

//Time manager used by some but not all programs
class CITIME
{
public:
    CITIME() = delete;
    CITIME(const CITIME&) = delete;
    CITIME& operator=(const CITIME&) = delete;
private:
    static inline HANDLE threadHandle = nullptr;
    static inline HANDLE processHandle = nullptr;
public:
    static inline void init(HANDLE _threadHandle, HANDLE _processHandle) noexcept {
        threadHandle = _threadHandle;
        processHandle = _processHandle;
    }

    static inline void shutdown() noexcept {
        if (processHandle) {
            SymCleanup(processHandle);
        }
    }

    [[nodiscard]] static inline std::wstring getCurrentTimeCI() {
        wchar_t timeBuffer[32];
        SYSTEMTIME lt;
        GetLocalTime(&lt);
        swprintf_s(timeBuffer, 32, L"%04u-%02u-%02u %02u:%02u:%02u.%03u",
            lt.wYear, lt.wMonth, lt.wDay,
            lt.wHour, lt.wMinute, lt.wSecond, lt.wMilliseconds);
        return std::wstring(timeBuffer);
    }

    [[nodiscard]] static inline TIME_ZONE_INFORMATION getCurrentTimeZoneStruct() {
        TIME_ZONE_INFORMATION tzi;
        SecureZeroMemory(&tzi, sizeof(tzi));
        GetTimeZoneInformation(&tzi);
        return tzi;
    }

    [[nodiscard]] static inline std::wstring getCurrentTimeZoneName() {
        DYNAMIC_TIME_ZONE_INFORMATION dtzi;
        DWORD result = GetDynamicTimeZoneInformation(&dtzi);
        if (result == TIME_ZONE_ID_DAYLIGHT) {
            return std::wstring(dtzi.DaylightName);
        }
        return std::wstring(dtzi.StandardName);
    }

    [[maybe_unused]] static inline double setTimer(LPVOID callBack, HANDLE hThread) {
        LARGE_INTEGER freq, start, end;
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&start);
        if (WaitForSingleObject(hThread, INFINITE) == WAIT_OBJECT_0) {
            auto func = reinterpret_cast<void(WINAPI*)()>(callBack);
            if (func) func();
        }
        QueryPerformanceCounter(&end);
        return static_cast<double>(end.QuadPart - start.QuadPart) / static_cast<double>(freq.QuadPart);
    }
};

#endif