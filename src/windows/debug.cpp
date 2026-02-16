#include <include/windows/debug.h>

VOID DEBUG::easyDebug(LPCWSTR debuggingInformation, DebugType debugType) noexcept {
    std::stringstream contextString;
    contextString
        << "[" << WINUTILS::wideStringToNarrow(CITIME::getCurrentTimeCI()) << "]"
        << "[" << getDebugType(debugType) << "]"
        << WINUTILS::wideStringToNarrow(debuggingInformation)
        << "\n";

    std::string finalLog = contextString.str();
    char easyDebuggingBuffer[1024];
    sprintf_s(easyDebuggingBuffer, sizeof(easyDebuggingBuffer), "%s", finalLog.c_str());
    OutputDebugStringA(easyDebuggingBuffer);
}

VOID DEBUG::easyDebug(LPCWSTR debuggingInformation, DebugType debugType, const std::stringstream& stringStreamDump) noexcept {
    std::stringstream contextString;
    contextString << stringStreamDump.str();
    contextString
        << "[" << WINUTILS::wideStringToNarrow(CITIME::getCurrentTimeCI()) << "]"
        << "[" << getDebugType(debugType) << "]"
        << WINUTILS::wideStringToNarrow(debuggingInformation)
        << "\n";

    std::string finalLog = contextString.str();
    char easyDebuggingBuffer[1024];
    sprintf_s(easyDebuggingBuffer, sizeof(easyDebuggingBuffer), "%s", finalLog.c_str());
    OutputDebugStringA(easyDebuggingBuffer);
}

VOID DEBUG::enableConsoleColors() noexcept {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE) return;

    DWORD dwMode = 0;
    if (GetConsoleMode(hOut, &dwMode)) {
        dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        if (SetConsoleMode(hOut, dwMode)) {
            hasConsoleColors = true;
        }
    }
}

std::wstring DEBUG::getAnsiColor(DebugType context) {
    if (!hasConsoleColors) return L"";

    switch (context) {
    case DebugType::DEBUG_ERROR:    return L"\033[31m";
    case DebugType::DEBUG_WARNING:  return L"\033[33m";
    case DebugType::DEBUG_NOTE:     return L"\033[36m";
    case DebugType::DEBUG_GREENLIT: return L"\033[32m";
    default:                        return L"\033[0m";
    }
}

VOID DEBUG::resetFormattedDebugging() noexcept {
    if (formattedDebugging) {
        free(formattedDebugging);
        formattedDebugging = nullptr;
    }
}

[[nodiscard]] std::string DEBUG::getDebugType(DebugType type) {
    switch (type) {
    case DebugType::DEBUG_NOTE:     return "NOTE";
    case DebugType::DEBUG_GREENLIT: return "GREENLIT";
    case DebugType::DEBUG_WARNING:  return "WARNING";
    case DebugType::DEBUG_ERROR:    return "ERROR";
    default:                        return "UNCATEGORIZED";
    }
}

void ARCH::getMachineArchitecture(STACKFRAME64& stackFrame) {
    machineContext.ContextFlags = CONTEXT_FULL;
    RtlCaptureContext(&machineContext);

#ifdef _M_X64
    machineType = IMAGE_FILE_MACHINE_AMD64;
    stackFrame.AddrPC.Offset = machineContext.Rip;
    stackFrame.AddrFrame.Offset = machineContext.Rbp;
    stackFrame.AddrStack.Offset = machineContext.Rsp;
#else
    machineType = IMAGE_FILE_MACHINE_I386;
    stackFrame.AddrPC.Offset = machineContext.Eip;
    stackFrame.AddrFrame.Offset = machineContext.Ebp;
    stackFrame.AddrStack.Offset = machineContext.Esp;
#endif
}

VOID DEBUG_INFO::storeStackCalls() {
    STACKFRAME64 frame = {};
    frame.AddrPC.Mode = AddrModeFlat;
    frame.AddrFrame.Mode = AddrModeFlat;
    frame.AddrStack.Mode = AddrModeFlat;

    ARCH::getMachineArchitecture(frame);

    SymSetOptions(SYMOPT_DEFERRED_LOADS | SYMOPT_UNDNAME | SYMOPT_LOAD_LINES);
    callStack.clear();

    alignas(SYMBOL_INFO) char symbolBuffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME * sizeof(TCHAR)];
    PSYMBOL_INFO pSymbolLocal = (PSYMBOL_INFO)symbolBuffer;

    while (StackWalk64(
        ARCH::getMachineType(),
        processHandle,
        threadHandle,
        &frame,
        (PVOID) & (ARCH::getMachineContext()),
        NULL,
        SymFunctionTableAccess64,
        SymGetModuleBase64,
        NULL)) {

        if (frame.AddrPC.Offset == 0) break;

        InfoMemoryContext context;
        context.address = frame.AddrPC.Offset;

        pSymbolLocal->SizeOfStruct = sizeof(SYMBOL_INFO);
        pSymbolLocal->MaxNameLen = MAX_SYM_NAME;
        DWORD64 displacement = 0;

        if (SymFromAddr(processHandle, frame.AddrPC.Offset, &displacement, pSymbolLocal)) {
            std::string fullSymbol = pSymbolLocal->Name;
            size_t lastScope = fullSymbol.rfind("::");
            if (lastScope != std::string::npos) {
                context.functionName = fullSymbol.substr(lastScope + 2);
                context.className = fullSymbol.substr(0, lastScope);
            }
            else {
                context.className = "Global";
                context.functionName = fullSymbol;
            }
        }

        IMAGEHLP_LINE64 lineInfo = {};
        lineInfo.SizeOfStruct = sizeof(IMAGEHLP_LINE64);
        DWORD displacementLine = 0;
        if (SymGetLineFromAddr64(processHandle, frame.AddrPC.Offset, &displacementLine, &lineInfo)) {
            context.sourceFileName = lineInfo.FileName;
            context.lineNumber = lineInfo.LineNumber;
            context.displacementLine = displacementLine;
        }

        IMAGEHLP_MODULE64 moduleInfo = {};
        moduleInfo.SizeOfStruct = sizeof(IMAGEHLP_MODULE64);
        if (SymGetModuleInfo64(processHandle, frame.AddrPC.Offset, &moduleInfo)) {
            context.moduleName = moduleInfo.ModuleName;
        }

        callStack.push_back(context);
    }
}

VOID DEBUG_INFO::dumpStackCalls() {
    for (const auto& stackEntry : callStack) {
        std::wstringstream stringStreamline;
        stringStreamline
            << L"[" << std::hex << stackEntry.address << L"]"
            << L" | " << QString::fromStdString(stackEntry.moduleName).toStdWString() << L" - "
            << QString::fromStdString(stackEntry.functionName).toStdWString() << L" - "
            << QString::fromStdString(stackEntry.className).toStdWString() << L" - "
            << L"(" << QString::fromStdString(stackEntry.sourceFileName).toStdWString() << L") "
            << L"line: " << std::dec << stackEntry.lineNumber << L"\n";
        std::wcout << stringStreamline.str() << std::flush;
    }
}

[[maybe_unused]] bool DEBUG_INFO::writeToDebugFile(const std::string& stringContext) {
    CITEXT* lpCitext = new CITEXT("citext_debug_context.txt");

    if (!lpCitext->dumpIntoFile(stringContext)) {
        delete lpCitext;
        return false;
    }
    delete lpCitext;
    return true;
}

inline void DEBUG_INFO::qtDebug(QObject* object, std::string stringContext) noexcept {
    qDebug() << QString::fromStdString(stringContext);
    if (object) object->dumpObjectInfo();
}