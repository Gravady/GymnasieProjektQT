#ifndef WIN_H
#define WIN_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif


#include <include/util/compile.h>

#if defined(_WIN64) || defined(_WIN32) || defined(_WIN32_WCE)

#elif defined(__CYGWIN__)
#pragma message("Warning: Cygwin platform detected, compatibility not guaranteed")
#endif

#if defined(_MSC_VER)
#if _MSC_VER < 1900
#pragma message("Warning: Old MSVC compiler detected.")
#endif
#endif


#include <windows.h>

#include <objbase.h>
#include <unknwn.h>
#include <wrl/client.h> 

#include <mmsystem.h>
#include <mmreg.h>

#include <shlobj_core.h> 
#include <shellapi.h>
#include <Lmcons.h>      
#include <sysinfoapi.h>  
#include <timezoneapi.h> 
#include <dbghelp.h>     

#ifdef min
#undef min
#endif

#ifdef max
#undef max
#endif

#ifdef near
#undef near
#endif

#ifdef far
#undef far
#endif

#ifdef ERROR
#undef ERROR 
#endif

#ifdef GetObject
#undef GetObject 
#endif

#ifdef PlaySound
#undef PlaySound 
#endif

#ifdef small
#undef small
#endif

#ifdef DELETE
#undef DELETE
#endif


#pragma comment(lib, "user32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "dbghelp.lib")
#pragma comment(lib, "shell32.lib")

#endif