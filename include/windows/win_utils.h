#ifndef WIN_UTILS_H
#define WIN_UTILS_H

#include <include/windows/win.h>
#include <Lmcons.h> 

#include <string> 
#include <cstdint> 

namespace WINUTILS {
    inline static std::wstring getWindowUserName() {
        wchar_t username[UNLEN + 1];
        DWORD username_len = UNLEN + 1;
        if (GetUserNameW(username, &username_len)) {
            return std::wstring(username);
        }
        return L"UnknownUser";
    }

    [[nodiscard]] inline static std::string wideStringToNarrow(const std::wstring& wideString) {
        if (wideString.empty()) return std::string();
        int sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(), (int)wideString.length(), NULL, 0, NULL, NULL);
        std::string result(sizeNeeded, 0);
        WideCharToMultiByte(CP_UTF8, 0, wideString.c_str(), (int)wideString.length(), &result[0], sizeNeeded, NULL, NULL);
        return result;
    }

    [[nodiscard]] inline static std::wstring narrowStringToWide(const std::string& narrowString) {
        if (narrowString.empty()) return std::wstring();
        int sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, narrowString.c_str(), (int)narrowString.size(), NULL, 0);
        std::wstring wideString(sizeNeeded, 0);
        MultiByteToWideChar(CP_UTF8, 0, narrowString.c_str(), (int)narrowString.size(), &wideString[0], sizeNeeded);
        return wideString;
    }
}

#endif