#ifndef STARTUP_H
#define STARTUP_H

#include <include/windows/win.h>
#include <include/bytestream/citext.h>

#include <tlhelp32.h>

namespace STARTUP {
    //Flushes old data on startup
	static inline void checkFile() {
		qDebug() << "Flushing old data" << Qt::endl;
		CIJSON storage(CIJSON::getDefaultValuePath());
		storage.flushBiWeeklyData(QDate::currentDate().toString("yyyy-MM-dd").toStdString());
	}

    //ProcessTracker.exe needs to run on startup
    static inline void checkProcess() {
        const wchar_t* processName = L"ProcessTracker.exe";
        bool isRunning = false;

        HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnapshot != INVALID_HANDLE_VALUE) {
            PROCESSENTRY32W pe32;
            pe32.dwSize = sizeof(PROCESSENTRY32W);

            if (Process32FirstW(hSnapshot, &pe32)) {
                do {
                    if (_wcsicmp(pe32.szExeFile, processName) == 0) {
                        isRunning = true;
                        break;
                    }
                } while (Process32NextW(hSnapshot, &pe32));
            }
            CloseHandle(hSnapshot);
        }

        if (!isRunning) {
            ShellExecuteW(NULL, L"open", processName, NULL, NULL, SW_SHOWNORMAL);
        }
    }
    //Need to be below
    static inline void init() {
        checkFile();
        checkProcess();
    }
}

#endif
