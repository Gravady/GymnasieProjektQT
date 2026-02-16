#ifndef DEBUG_H
#define DEBUG_H
#include <include/windows/win.h>

#include <include/util/compile.h>
#include <include/util/citime.h>
#include <include/bytestream/citext.h>
#include <include/windows/win_utils.h>

#include <QObject>
#include <QMutex>

#include <ios>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <utility>
#include <iostream>

#if defined(_WIN64) || defined(_WIN32) || defined(_WIN32_WCE)
DISPLAYMESSAGE("Windows platform detected, WIN64")
#elif defined(__CYGWIN64__)
DISPLAYMESSAGE("Cygwin platform detected, CYGWIN64")
#elif defined(__CYGWIN__)
DISPLAYWARNING("Cygwin platform detected, compatibility not guaranteed")
#if defined(_MSC_VER) && (_MSC_VER >= 1020)
DISPLAYMESSAGE("Windows platform detected, MSVC compiler detected")
#else
DISPLAYWARNING("Windows platform detected, non-MSVC compiler detected, compatibility not guaranteed")
#if defined(__GNUC__) || defined(__GNUG__)
DISPLAYWARNING("GCC/MinGW compiler detected, compatibility not guaranteed")
#define CUSTOM_COMPILER 0x1
#elif defined(__clang__)
DISPLAYWARNING("Clang compiler detected, compatibility not guaranteed")
#define CUSTOM_COMPILER 0x2
#else
DISPLAYERROR("Unknown compiler, compatibility not guaranteed")
#define CUSTOM_COMPILER 0x0

#endif
#endif
#endif

#if defined(_WIN32_WINNT) && (_WIN32_WINNT == 0x0A00)
DISPLAYMESSAGE("Windows 10 or later detected")
#else
DISPLAYWARNING("Windows 10 or later not detected, compatibility not guaranteed")
#endif

//https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-stackwalk64
class DEBUG
{
public:
	DEBUG() = delete; 

	DEBUG(const DEBUG&) = delete;
	DEBUG& operator=(const DEBUG&) = delete;

	enum class COLORLIST
	{
		RESET = 0x000,
		RED = 0x031,
		GREEN = 0x032,
		YELLOW = 0x033,
		BLUE = 0x036,
		DEFAULT = 0x039,
	};

	enum class DebugType
	{
		UNCATEOGIRZED = 0x0,
		DEBUG_NOTE = 0x1,
		DEBUG_GREENLIT = 0x2,
		DEBUG_WARNING = 0x3,
		DEBUG_ERROR = 0x4
	};

	struct EasyDebuggingContext
	{
		DebugType debygType = DebugType::UNCATEOGIRZED;
		COLORLIST colorList = COLORLIST::DEFAULT;
	};

	static inline LPWSTR formattedDebugging = nullptr;
	static inline DWORD handleMode = 0;
	static inline HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
	static inline BOOL hasConsoleColors = false;

public:
	static VOID easyDebug(
		LPCWSTR debuggingInformation,
		DebugType debugType) noexcept;

	static VOID easyDebug(
		LPCWSTR debuggingInformation,
		DebugType debugType,
		const std::stringstream& stringStreamDump) noexcept;

	static VOID enableConsoleColors() noexcept;
	static std::wstring getAnsiColor(DebugType context);

	static VOID resetFormattedDebugging() noexcept;

	[[nodiscard]] static std::string getDebugType(DebugType type);
};

//Architecture for DEBUG_INFO
class ARCH
{
public:
	ARCH() = delete; 
private:
	static inline CONTEXT machineContext = {};
	static inline DWORD machineType = 0;
public:
	[[nodiscard]] static CONTEXT& getMachineContext() noexcept { return machineContext; }
	[[nodiscard]] static DWORD getMachineType() noexcept { return machineType; }
	static void getMachineArchitecture(STACKFRAME64& stackFrame);
};

//NOTE: More things may be added to this later
//NOTE: Small cleanup of this class is needed
class DEBUG_INFO
{
public:
	DEBUG_INFO() = delete; 

	friend class ARCH;
	friend class DEBUG;

	static void init() {
		processHandle = GetCurrentProcess();
		SymInitialize(processHandle, NULL, TRUE);
		hContinueEvent = CreateEvent(NULL, FALSE, FALSE, NULL);
	}

	static void shutdown() {
		if (hContinueEvent) CloseHandle(hContinueEvent);
		SymCleanup(processHandle);
	}

private:
	//TODO:Needs to be worked on afterwards
	struct InfoMemoryContext
	{
		DWORD64 address = 0;
		std::string moduleName;
		std::string functionName;
		std::string className;
		std::string sourceFileName;
		DWORD lineNumber = 0;
		DWORD displacementLine = 0;
	};

	static inline std::vector<InfoMemoryContext> callStack;
	static inline HANDLE processHandle = nullptr;
	static inline HANDLE threadHandle = nullptr;

	// Note: ARCH is now static, so we don't necessarily need a pointer, 
	// but kept as static member to match original style
	static inline ARCH* arch = nullptr;

	struct SymbolBuffer
	{
		SYMBOL_INFO info;
		TCHAR name[MAX_SYM_NAME];
	};

	static inline QMutex mutexLock; 

	static inline HANDLE hContinueEvent = nullptr;
	static inline PSYMBOL_INFO pSymbol = nullptr;
	static inline MEMORY_BASIC_INFORMATION memoryBasicInformation = {};
	static inline CITEXT debugLogFile = CITEXT::getDefaultDebugDataFile();
	static inline BOOL autoLogging = false;

public:
	[[maybe_unused]] static BOOL enableAutoLogging() { autoLogging = true; return TRUE; }
	//VOID freezeProgram(); Should be implemented if multithreading is added
	static VOID storeStackCalls();
	static VOID dumpStackCalls();

	//NOTE: Firstly needs to be formatted like:
	//| TimeDate | [ERROR/WARNING/NOTE/GREENLIT][Context]
	//<Memory Adress #AH213> : Explanation of debugging context (Code file)
	template <typename T>
	static void displayDebuggingContext(
		LPCWSTR debuggingContextString,
		LPCWSTR explaination,
		DEBUG::DebugType context,
		T& type) {
		auto currentTime = CITIME::getCurrentTimeCI();
		DEBUG::resetFormattedDebugging();
		DEBUG::enableConsoleColors();
		std::wostringstream oss;
		std::string debugContextStr = DEBUG::getDebugType(context);
		std::wstring color = DEBUG::getAnsiColor(context);
		std::wstring reset = L"\033[0m";
		oss << L"| " << currentTime << L" | [" << QString::fromStdString(debugContextStr).toStdWString() << L"] [" << debuggingContextString << L"]\n"
			<< L"<Memory Address #0x" << std::hex << std::uppercase << reinterpret_cast<uintptr_t>(&type) << L"> : "
			<< explaination << L" (" << debuggingContextString << L")\n (" << _CRT_WIDE(__FILE__) << L")\n";
		std::wstring finalStr = oss.str();
		if (autoLogging) {
			writeToDebugFile(WINUTILS::wideStringToNarrow(finalStr));
		}
		std::wcout << finalStr << std::flush;
	}

	[[maybe_unused]] static bool writeToDebugFile(const std::string& stringContext);
	static inline void qtDebug(
		QObject* object,
		std::string stringContext) noexcept;
};

#endif