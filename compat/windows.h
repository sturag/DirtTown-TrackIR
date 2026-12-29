/* Minimal Windows SDK declarations for the GNU PE cross-build only.
   The MSVC build uses Microsoft's Windows SDK. */
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <wchar.h>
#define WINAPI
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define DLL_PROCESS_ATTACH 1
#define DLL_PROCESS_DETACH 0
typedef void *HANDLE,*HMODULE,*HINSTANCE,*HWND,*HKEY,*LPVOID;
typedef const void *LPCVOID;
typedef unsigned int DWORD;
typedef int BOOL;
typedef size_t SIZE_T;
typedef long long LONGLONG;
typedef unsigned long long ULONGLONG;
typedef void (*FARPROC)(void);
#define HKEY_CURRENT_USER ((HKEY)(intptr_t)(int32_t)0x80000001u)
#define RRF_RT_REG_SZ 2
#define RRF_RT_REG_EXPAND_SZ 4
#define RRF_SUBKEY_WOW6464KEY 0x10000
#define RRF_SUBKEY_WOW6432KEY 0x20000
#define LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR 0x100
#define LOAD_LIBRARY_SEARCH_DEFAULT_DIRS 0x1000
DWORD GetModuleFileNameW(HMODULE,wchar_t*,DWORD);
HMODULE GetModuleHandleW(const wchar_t*);
FARPROC GetProcAddress(HMODULE,const char*);
BOOL DisableThreadLibraryCalls(HMODULE);
HMODULE LoadLibraryExW(const wchar_t*,HANDLE,DWORD);
BOOL FreeLibrary(HMODULE);
HANDLE GetCurrentProcess(void);
DWORD GetCurrentProcessId(void);
BOOL ReadProcessMemory(HANDLE,LPCVOID,LPVOID,SIZE_T,SIZE_T*);
BOOL WriteProcessMemory(HANDLE,LPVOID,LPCVOID,SIZE_T,SIZE_T*);
ULONGLONG GetTickCount64(void);
HWND GetForegroundWindow(void);
DWORD GetWindowThreadProcessId(HWND,DWORD*);
int32_t RegGetValueW(HKEY,const wchar_t*,const wchar_t*,DWORD,DWORD*,void*,DWORD*);
