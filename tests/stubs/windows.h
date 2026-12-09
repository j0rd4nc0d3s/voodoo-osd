/* Minimal stand-in for <windows.h>, ONLY for the host-side unit tests (tests/). */
#ifndef VO_TEST_WINDOWS_H
#define VO_TEST_WINDOWS_H
#include <stddef.h>
typedef unsigned int DWORD;
typedef unsigned int UINT;
typedef unsigned short WORD;
typedef int BOOL;
typedef void *HANDLE;
typedef void *LPVOID;
typedef char *LPSTR;
typedef void *HINSTANCE;
#define MAX_PATH 260
#define TRUE 1
#define FALSE 0
#define HIWORD(x) (((x) >> 16) & 0xFFFF)
#define LOWORD(x) ((x) & 0xFFFF)
typedef union { struct { DWORD LowPart; int HighPart; }; long long QuadPart; } LARGE_INTEGER;
typedef struct { DWORD dwLength, dwMemoryLoad, dwTotalPhys, dwAvailPhys, dwTotalPageFile, dwAvailPageFile, dwTotalVirtual, dwAvailVirtual; } MEMORYSTATUS;
#define VK_SHIFT 0x10
#define VK_MENU 0x12
#define VK_LMENU 0xA4
#define VK_F1 0x70
typedef short SHORT;
BOOL QueryPerformanceCounter(LARGE_INTEGER *);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *);
void GlobalMemoryStatus(MEMORYSTATUS *);
SHORT GetAsyncKeyState(int);
DWORD GetPrivateProfileStringA(const char *, const char *, const char *, char *, DWORD, const char *);
typedef struct {
    DWORD dwSignature, dwStrucVersion, dwFileVersionMS, dwFileVersionLS;
} VS_FIXEDFILEINFO;
DWORD GetTickCount(void);
DWORD GetEnvironmentVariableA(const char *, char *, DWORD);
UINT GetPrivateProfileIntA(const char *, const char *, int, const char *);
DWORD GetFileVersionInfoSizeA(LPSTR, DWORD *);
BOOL GetFileVersionInfoA(LPSTR, DWORD, DWORD, void *);
BOOL VerQueryValueA(void *, const char *, void **, UINT *);
/* src/output.c */
typedef unsigned long long ULONGLONG;
typedef union { struct { DWORD LowPart; DWORD HighPart; }; ULONGLONG QuadPart; } ULARGE_INTEGER;
typedef struct { WORD wYear, wMonth, wDayOfWeek, wDay, wHour, wMinute, wSecond, wMilliseconds; } SYSTEMTIME;
typedef void *HMODULE;
typedef void (*FARPROC)(void);
#define INVALID_HANDLE_VALUE ((HANDLE)-1)
#define INVALID_FILE_ATTRIBUTES 0xFFFFFFFFU
#define FILE_ATTRIBUTE_DIRECTORY 0x10U
#define FILE_ATTRIBUTE_NORMAL 0x80U
#define GENERIC_WRITE 0x40000000U
#define CREATE_NEW 1
#define ERROR_ACCESS_DENIED 5U
#define ERROR_FILE_EXISTS 80U
#define ERROR_ALREADY_EXISTS 183U
#define DRIVE_FIXED 3
#define DRIVE_REMOTE 4
#define DRIVE_CDROM 5
#define SEM_FAILCRITICALERRORS 1U
#define WINAPI
UINT SetErrorMode(UINT);
DWORD GetLastError(void);
UINT GetWindowsDirectoryA(char *, UINT);
UINT GetSystemDirectoryA(char *, UINT);
DWORD GetShortPathNameA(const char *, char *, DWORD);
UINT GetDriveTypeA(const char *);
DWORD GetFileAttributesA(const char *);
BOOL CreateDirectoryA(const char *, void *);
UINT GetTempFileNameA(const char *, const char *, UINT, char *);
BOOL DeleteFileA(const char *);
HANDLE CreateFileA(const char *, DWORD, DWORD, void *, DWORD, DWORD, HANDLE);
HMODULE GetModuleHandleA(const char *);
FARPROC GetProcAddress(HMODULE, const char *);
BOOL GetDiskFreeSpaceA(const char *, DWORD *, DWORD *, DWORD *, DWORD *);
DWORD GetModuleFileNameA(HINSTANCE, char *, DWORD);
typedef struct { char cFileName[MAX_PATH]; } WIN32_FIND_DATAA;
HANDLE FindFirstFileA(const char *, WIN32_FIND_DATAA *);
BOOL FindNextFileA(HANDLE, WIN32_FIND_DATAA *);
BOOL FindClose(HANDLE);
/* src/bench.c */
#define VK_F11 0x7A
#define MEM_COMMIT 0x1000U
#define MEM_RESERVE 0x2000U
#define PAGE_READWRITE 0x04U
#define VER_PLATFORM_WIN32_WINDOWS 1U
#define VER_PLATFORM_WIN32_NT 2U
typedef struct {
    DWORD dwOSVersionInfoSize, dwMajorVersion, dwMinorVersion, dwBuildNumber, dwPlatformId;
    char szCSDVersion[128];
} OSVERSIONINFOA;
void *VirtualAlloc(void *, size_t, DWORD, DWORD);
void GetLocalTime(SYSTEMTIME *);
BOOL GetVersionExA(OSVERSIONINFOA *);
BOOL WriteFile(HANDLE, const void *, DWORD, DWORD *, void *);
BOOL CloseHandle(HANDLE);
/* src/shot.c */
typedef long LONG;
typedef void *HKEY;
typedef unsigned char *LPBYTE;
#define KEY_READ 0x20019U
#define ERROR_SUCCESS 0L
LONG RegOpenKeyExA(HKEY, const char *, DWORD, DWORD, HKEY *);
LONG RegQueryValueExA(HKEY, const char *, DWORD *, DWORD *, LPBYTE, DWORD *);
LONG RegCloseKey(HKEY);
#define HKEY_LOCAL_MACHINE ((HKEY)2)
#define HKEY_CURRENT_USER ((HKEY)1)
#define REG_SZ 1U
#define MEM_RELEASE 0x8000U
BOOL VirtualFree(void *, size_t, DWORD);
typedef DWORD (*LPTHREAD_START_ROUTINE)(LPVOID);
HANDLE CreateThread(void *, size_t, LPTHREAD_START_ROUTINE, LPVOID, DWORD, DWORD *);
DWORD WaitForSingleObject(HANDLE, DWORD);
#define WAIT_OBJECT_0 0U
#endif
