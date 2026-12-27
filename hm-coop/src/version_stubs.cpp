// Manual proxy stubs for the 8 version.dll exports (the only functions GOG games
// import from version.dll). Deliberately free of SDK headers: MSVC/mingw both
// declare these names (dllimport) inside windows.h's chain, so redefining them
// would collide (C2375 / clang -Wdll-attribute-on-redeclaration). Everything we
// need is declared by hand — sizes match the Windows ABI on x86 and x64.

typedef unsigned long DWORD;      // 4 bytes on Windows
typedef int            BOOL;
typedef unsigned int   UINT;
typedef const char*    LPCSTR;
typedef char*          LPSTR;
typedef const wchar_t* LPCWSTR;
typedef wchar_t*       LPWSTR;
typedef void*          LPVOID;
typedef const void*    LPCVOID;
typedef DWORD*         LPDWORD;
typedef UINT*          PUINT;
typedef void*          HMODULE;

#ifndef NULL
#define NULL 0
#endif

extern "C" __declspec(dllimport) HMODULE __stdcall LoadLibraryA(LPCSTR lpLibFileName);
extern "C" __declspec(dllimport) LPVOID __stdcall GetProcAddress(HMODULE hModule, LPCSTR lpProcName);

template <typename Fn>
static Fn Resolve(const char* name) {
    static HMODULE orig = LoadLibraryA("version_orig.dll");
    if (!orig) return (Fn)0;
    return (Fn)GetProcAddress(orig, name);
}

extern "C" __declspec(dllexport) DWORD __stdcall GetFileVersionInfoSizeA(LPCSTR lptstrFilename, LPDWORD lpdwHandle) {
    typedef DWORD(__stdcall* Fn)(LPCSTR, LPDWORD);
    Fn fn = Resolve<Fn>("GetFileVersionInfoSizeA");
    return fn ? fn(lptstrFilename, lpdwHandle) : 0;
}
extern "C" __declspec(dllexport) DWORD __stdcall GetFileVersionInfoSizeW(LPCWSTR lptstrFilename, LPDWORD lpdwHandle) {
    typedef DWORD(__stdcall* Fn)(LPCWSTR, LPDWORD);
    Fn fn = Resolve<Fn>("GetFileVersionInfoSizeW");
    return fn ? fn(lptstrFilename, lpdwHandle) : 0;
}
extern "C" __declspec(dllexport) BOOL __stdcall GetFileVersionInfoA(LPCSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    typedef BOOL(__stdcall* Fn)(LPCSTR, DWORD, DWORD, LPVOID);
    Fn fn = Resolve<Fn>("GetFileVersionInfoA");
    return fn ? fn(lptstrFilename, dwHandle, dwLen, lpData) : 0;
}
extern "C" __declspec(dllexport) BOOL __stdcall GetFileVersionInfoW(LPCWSTR lptstrFilename, DWORD dwHandle, DWORD dwLen, LPVOID lpData) {
    typedef BOOL(__stdcall* Fn)(LPCWSTR, DWORD, DWORD, LPVOID);
    Fn fn = Resolve<Fn>("GetFileVersionInfoW");
    return fn ? fn(lptstrFilename, dwHandle, dwLen, lpData) : 0;
}
extern "C" __declspec(dllexport) BOOL __stdcall VerQueryValueA(LPCVOID pBlock, LPCSTR lpSubBlock, LPVOID* lplpBuffer, PUINT puLen) {
    typedef BOOL(__stdcall* Fn)(LPCVOID, LPCSTR, LPVOID*, PUINT);
    Fn fn = Resolve<Fn>("VerQueryValueA");
    return fn ? fn(pBlock, lpSubBlock, lplpBuffer, puLen) : 0;
}
extern "C" __declspec(dllexport) BOOL __stdcall VerQueryValueW(LPCVOID pBlock, LPCWSTR lpSubBlock, LPVOID* lplpBuffer, PUINT puLen) {
    typedef BOOL(__stdcall* Fn)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    Fn fn = Resolve<Fn>("VerQueryValueW");
    return fn ? fn(pBlock, lpSubBlock, lplpBuffer, puLen) : 0;
}
extern "C" __declspec(dllexport) DWORD __stdcall VerLanguageNameA(DWORD wLang, LPSTR szLang, DWORD nSize) {
    typedef DWORD(__stdcall* Fn)(DWORD, LPSTR, DWORD);
    Fn fn = Resolve<Fn>("VerLanguageNameA");
    return fn ? fn(wLang, szLang, nSize) : 0;
}
extern "C" __declspec(dllexport) DWORD __stdcall VerLanguageNameW(DWORD wLang, LPWSTR szLang, DWORD nSize) {
    typedef DWORD(__stdcall* Fn)(DWORD, LPWSTR, DWORD);
    Fn fn = Resolve<Fn>("VerLanguageNameW");
    return fn ? fn(wLang, szLang, nSize) : 0;
}
