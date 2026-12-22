#include "pch.h"

#include <winver.h>

namespace {

HMODULE g_systemVersionModule = nullptr;
INIT_ONCE g_systemVersionInitOnce = INIT_ONCE_STATIC_INIT;

BOOL CALLBACK LoadSystemVersionModule(PINIT_ONCE, PVOID, PVOID*) {
    wchar_t path[MAX_PATH];
    UINT length = GetSystemDirectoryW(path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) {
        return FALSE;
    }
    if (path[length - 1] != L'\\') {
        path[length++] = L'\\';
        path[length] = L'\0';
    }
    if (length + 12 >= MAX_PATH) {
        return FALSE;
    }
    wcscat_s(path, MAX_PATH, L"version.dll");

    // 使用完整路径加载系统原始的 version.dll, 避免递归加载本代理 DLL
    g_systemVersionModule = LoadLibraryExW(path, nullptr, 0);
    return g_systemVersionModule != nullptr;
}

FARPROC ResolveSystemVersionExport(const char* name) {
    if (!InitOnceExecuteOnce(&g_systemVersionInitOnce, LoadSystemVersionModule, nullptr, nullptr)) {
        return nullptr;
    }
    if (g_systemVersionModule == nullptr) {
        return nullptr;
    }
    return GetProcAddress(g_systemVersionModule, name);
}

template <typename FunctionPointer>
FunctionPointer GetSystemFunction(const char* name) {
    return reinterpret_cast<FunctionPointer>(ResolveSystemVersionExport(name));
}

} // namespace

extern "C" DWORD WINAPI ProxyGetFileVersionInfoSizeA(
    LPCSTR lptstrFilename,
    LPDWORD lpdwHandle) {
    using Fn = DWORD (WINAPI*)(LPCSTR, LPDWORD);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoSizeA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(lptstrFilename, lpdwHandle);
}

extern "C" DWORD WINAPI ProxyGetFileVersionInfoSizeW(
    LPCWSTR lptstrFilename,
    LPDWORD lpdwHandle) {
    using Fn = DWORD (WINAPI*)(LPCWSTR, LPDWORD);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoSizeW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(lptstrFilename, lpdwHandle);
}

extern "C" DWORD WINAPI ProxyGetFileVersionInfoSizeExA(
    DWORD dwFlags,
    LPCSTR lpwstrFilename,
    LPDWORD lpdwHandle) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPDWORD);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoSizeExA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(dwFlags, lpwstrFilename, lpdwHandle);
}

extern "C" DWORD WINAPI ProxyGetFileVersionInfoSizeExW(
    DWORD dwFlags,
    LPCWSTR lpwstrFilename,
    LPDWORD lpdwHandle) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPDWORD);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoSizeExW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(dwFlags, lpwstrFilename, lpdwHandle);
}

extern "C" BOOL WINAPI ProxyGetFileVersionInfoA(
    LPCSTR lptstrFilename,
    DWORD dwHandle,
    DWORD dwLen,
    LPVOID lpData) {
    using Fn = BOOL (WINAPI*)(LPCSTR, DWORD, DWORD, LPVOID);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(lptstrFilename, dwHandle, dwLen, lpData);
}

extern "C" BOOL WINAPI ProxyGetFileVersionInfoW(
    LPCWSTR lptstrFilename,
    DWORD dwHandle,
    DWORD dwLen,
    LPVOID lpData) {
    using Fn = BOOL (WINAPI*)(LPCWSTR, DWORD, DWORD, LPVOID);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(lptstrFilename, dwHandle, dwLen, lpData);
}

extern "C" BOOL WINAPI ProxyGetFileVersionInfoExA(
    DWORD dwFlags,
    LPCSTR lpwstrFilename,
    DWORD dwHandle,
    DWORD dwLen,
    LPVOID lpData) {
    using Fn = BOOL (WINAPI*)(DWORD, LPCSTR, DWORD, DWORD, LPVOID);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoExA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(dwFlags, lpwstrFilename, dwHandle, dwLen, lpData);
}

extern "C" BOOL WINAPI ProxyGetFileVersionInfoExW(
    DWORD dwFlags,
    LPCWSTR lpwstrFilename,
    DWORD dwHandle,
    DWORD dwLen,
    LPVOID lpData) {
    using Fn = BOOL (WINAPI*)(DWORD, LPCWSTR, DWORD, DWORD, LPVOID);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoExW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(dwFlags, lpwstrFilename, dwHandle, dwLen, lpData);
}

extern "C" BOOL WINAPI ProxyGetFileVersionInfoByHandle(
    DWORD dwFlags,
    HANDLE hFile,
    LPVOID lpData) {
    using Fn = BOOL (WINAPI*)(DWORD, HANDLE, LPVOID);
    static Fn fn = GetSystemFunction<Fn>("GetFileVersionInfoByHandle");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(dwFlags, hFile, lpData);
}

extern "C" BOOL WINAPI ProxyVerQueryValueA(
    LPCVOID pBlock,
    LPCSTR lpSubBlock,
    LPVOID* lplpBuffer,
    PUINT puLen) {
    using Fn = BOOL (WINAPI*)(LPCVOID, LPCSTR, LPVOID*, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerQueryValueA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(pBlock, lpSubBlock, lplpBuffer, puLen);
}

extern "C" BOOL WINAPI ProxyVerQueryValueW(
    LPCVOID pBlock,
    LPCWSTR lpSubBlock,
    LPVOID* lplpBuffer,
    PUINT puLen) {
    using Fn = BOOL (WINAPI*)(LPCVOID, LPCWSTR, LPVOID*, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerQueryValueW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return FALSE;
    }
    return fn(pBlock, lpSubBlock, lplpBuffer, puLen);
}

extern "C" DWORD WINAPI ProxyVerFindFileA(
    DWORD uFlags,
    LPCSTR szFileName,
    LPCSTR szWinDir,
    LPCSTR szAppDir,
    LPSTR szCurDir,
    PUINT lpuCurDirLen,
    LPSTR szDestDir,
    PUINT lpuDestDirLen) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT, LPSTR, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerFindFileA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(uFlags, szFileName, szWinDir, szAppDir, szCurDir, lpuCurDirLen, szDestDir, lpuDestDirLen);
}

extern "C" DWORD WINAPI ProxyVerFindFileW(
    DWORD uFlags,
    LPCWSTR szFileName,
    LPCWSTR szWinDir,
    LPCWSTR szAppDir,
    LPWSTR szCurDir,
    PUINT lpuCurDirLen,
    LPWSTR szDestDir,
    PUINT lpuDestDirLen) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT, LPWSTR, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerFindFileW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(uFlags, szFileName, szWinDir, szAppDir, szCurDir, lpuCurDirLen, szDestDir, lpuDestDirLen);
}

extern "C" DWORD WINAPI ProxyVerInstallFileA(
    DWORD uFlags,
    LPCSTR szSrcFileName,
    LPCSTR szDestFileName,
    LPCSTR szSrcDir,
    LPCSTR szDestDir,
    LPCSTR szCurDir,
    LPSTR szTmpFile,
    PUINT lpuTmpFileLen) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPCSTR, LPSTR, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerInstallFileA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(uFlags, szSrcFileName, szDestFileName, szSrcDir, szDestDir, szCurDir, szTmpFile, lpuTmpFileLen);
}

extern "C" DWORD WINAPI ProxyVerInstallFileW(
    DWORD uFlags,
    LPCWSTR szSrcFileName,
    LPCWSTR szDestFileName,
    LPCWSTR szSrcDir,
    LPCWSTR szDestDir,
    LPCWSTR szCurDir,
    LPWSTR szTmpFile,
    PUINT lpuTmpFileLen) {
    using Fn = DWORD (WINAPI*)(DWORD, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, LPWSTR, PUINT);
    static Fn fn = GetSystemFunction<Fn>("VerInstallFileW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(uFlags, szSrcFileName, szDestFileName, szSrcDir, szDestDir, szCurDir, szTmpFile, lpuTmpFileLen);
}

extern "C" DWORD WINAPI ProxyVerLanguageNameA(
    UINT wLang,
    LPSTR szLang,
    DWORD cchLang) {
    using Fn = DWORD (WINAPI*)(UINT, LPSTR, DWORD);
    static Fn fn = GetSystemFunction<Fn>("VerLanguageNameA");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(wLang, szLang, cchLang);
}

extern "C" DWORD WINAPI ProxyVerLanguageNameW(
    UINT wLang,
    LPWSTR szLang,
    DWORD cchLang) {
    using Fn = DWORD (WINAPI*)(UINT, LPWSTR, DWORD);
    static Fn fn = GetSystemFunction<Fn>("VerLanguageNameW");
    if (fn == nullptr) {
        SetLastError(ERROR_PROC_NOT_FOUND);
        return 0;
    }
    return fn(wLang, szLang, cchLang);
}

// 导出原始 version.dll 的全部函数名, 转发到内部代理实现
#if defined(_M_IX86)
#pragma comment(linker, "/export:GetFileVersionInfoSizeA=_ProxyGetFileVersionInfoSizeA@8")
#pragma comment(linker, "/export:GetFileVersionInfoSizeW=_ProxyGetFileVersionInfoSizeW@8")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExA=_ProxyGetFileVersionInfoSizeExA@12")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExW=_ProxyGetFileVersionInfoSizeExW@12")
#pragma comment(linker, "/export:GetFileVersionInfoA=_ProxyGetFileVersionInfoA@16")
#pragma comment(linker, "/export:GetFileVersionInfoW=_ProxyGetFileVersionInfoW@16")
#pragma comment(linker, "/export:GetFileVersionInfoExA=_ProxyGetFileVersionInfoExA@20")
#pragma comment(linker, "/export:GetFileVersionInfoExW=_ProxyGetFileVersionInfoExW@20")
#pragma comment(linker, "/export:GetFileVersionInfoByHandle=_ProxyGetFileVersionInfoByHandle@12")
#pragma comment(linker, "/export:VerQueryValueA=_ProxyVerQueryValueA@16")
#pragma comment(linker, "/export:VerQueryValueW=_ProxyVerQueryValueW@16")
#pragma comment(linker, "/export:VerFindFileA=_ProxyVerFindFileA@32")
#pragma comment(linker, "/export:VerFindFileW=_ProxyVerFindFileW@32")
#pragma comment(linker, "/export:VerInstallFileA=_ProxyVerInstallFileA@32")
#pragma comment(linker, "/export:VerInstallFileW=_ProxyVerInstallFileW@32")
#pragma comment(linker, "/export:VerLanguageNameA=_ProxyVerLanguageNameA@12")
#pragma comment(linker, "/export:VerLanguageNameW=_ProxyVerLanguageNameW@12")
#else
#pragma comment(linker, "/export:GetFileVersionInfoSizeA=ProxyGetFileVersionInfoSizeA")
#pragma comment(linker, "/export:GetFileVersionInfoSizeW=ProxyGetFileVersionInfoSizeW")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExA=ProxyGetFileVersionInfoSizeExA")
#pragma comment(linker, "/export:GetFileVersionInfoSizeExW=ProxyGetFileVersionInfoSizeExW")
#pragma comment(linker, "/export:GetFileVersionInfoA=ProxyGetFileVersionInfoA")
#pragma comment(linker, "/export:GetFileVersionInfoW=ProxyGetFileVersionInfoW")
#pragma comment(linker, "/export:GetFileVersionInfoExA=ProxyGetFileVersionInfoExA")
#pragma comment(linker, "/export:GetFileVersionInfoExW=ProxyGetFileVersionInfoExW")
#pragma comment(linker, "/export:GetFileVersionInfoByHandle=ProxyGetFileVersionInfoByHandle")
#pragma comment(linker, "/export:VerQueryValueA=ProxyVerQueryValueA")
#pragma comment(linker, "/export:VerQueryValueW=ProxyVerQueryValueW")
#pragma comment(linker, "/export:VerFindFileA=ProxyVerFindFileA")
#pragma comment(linker, "/export:VerFindFileW=ProxyVerFindFileW")
#pragma comment(linker, "/export:VerInstallFileA=ProxyVerInstallFileA")
#pragma comment(linker, "/export:VerInstallFileW=ProxyVerInstallFileW")
#pragma comment(linker, "/export:VerLanguageNameA=ProxyVerLanguageNameA")
#pragma comment(linker, "/export:VerLanguageNameW=ProxyVerLanguageNameW")
#endif
