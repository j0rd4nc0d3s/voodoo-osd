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
#endif
