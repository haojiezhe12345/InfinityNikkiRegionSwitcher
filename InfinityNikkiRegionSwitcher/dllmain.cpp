// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include "region_switcher.h"

namespace {
HINSTANCE g_moduleHandle = nullptr;
}

BOOL APIENTRY DllMain(HMODULE hModule,
                      DWORD ul_reason_for_call,
                      LPVOID lpReserved) {
    UNREFERENCED_PARAMETER(lpReserved);

    switch (ul_reason_for_call) {
    case DLL_PROCESS_ATTACH:
        g_moduleHandle = hModule;
        DisableThreadLibraryCalls(hModule);
        region_switcher::InstallCreateProcessHook(g_moduleHandle);
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}
