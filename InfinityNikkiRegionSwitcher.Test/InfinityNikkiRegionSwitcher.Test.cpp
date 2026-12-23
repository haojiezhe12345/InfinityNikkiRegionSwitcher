// InfinityNikkiRegionSwitcher.Test.cpp : 测试 version.dll 代理及 CreateProcessW hook
//

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <winver.h>

#include <cstdio>
#include <cwctype>
#include <string>
#include <vector>

#pragma comment(lib, "version.lib")

namespace {

constexpr wchar_t kDialogTitle[] = L"选择想要游玩的游戏区服";
constexpr int kIdRadioFirst = 1001;
constexpr int kIdRadioLast = 1005;

bool g_allPassed = true;
int g_tempFileCounter = 0;

void Check(bool condition, const wchar_t* description) {
    if (condition) {
        wprintf(L"[PASS] %ls\n", description);
    } else {
        g_allPassed = false;
        wprintf(L"[FAIL] %ls (GetLastError=%lu)\n", description, GetLastError());
    }
}

std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return std::wstring();
    }
    const int length = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
    std::wstring result(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], length);
    return result;
}

std::string WideToUtf8(const std::wstring& text) {
    if (text.empty()) {
        return std::string();
    }
    const int length = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    std::string result(length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], length, nullptr, nullptr);
    return result;
}

bool WriteTextFileUtf8(const std::wstring& path, const std::wstring& content) {
    HANDLE file = CreateFileW(
        path.c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        nullptr,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    const std::string utf8 = WideToUtf8(content);
    DWORD written = 0;
    const BOOL ok = WriteFile(file, utf8.data(), static_cast<DWORD>(utf8.size()), &written, nullptr);
    CloseHandle(file);
    return ok != FALSE && written == utf8.size();
}

bool ReadTextFileUtf8(const std::wstring& path, std::wstring& content) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file, &size) || size.QuadPart > 1024 * 1024) {
        CloseHandle(file);
        return false;
    }
    std::string utf8(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    const BOOL ok = ReadFile(file, utf8.empty() ? nullptr : &utf8[0], static_cast<DWORD>(utf8.size()), &read, nullptr);
    CloseHandle(file);
    if (!ok || read != utf8.size()) {
        return false;
    }
    utf8.resize(read);
    content = Utf8ToWide(utf8);
    return true;
}

std::wstring GetExecutablePath() {
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    return std::wstring(path, length);
}

std::wstring GetTempFilePath() {
    wchar_t tempDir[MAX_PATH];
    const DWORD length = GetTempPathW(MAX_PATH, tempDir);
    std::wstring path(tempDir, length);
    if (!path.empty() && path.back() != L'\\') {
        path += L'\\';
    }
    wchar_t name[128];
    swprintf_s(
        name,
        L"InfinityNikkiRegionSwitcherTest_%lu_%d.txt",
        GetCurrentProcessId(),
        ++g_tempFileCounter);
    path += name;
    return path;
}

bool FileContains(const std::wstring& text, const std::wstring& needle) {
    return text.find(needle) != std::wstring::npos;
}

bool HasRegionParameter(const std::wstring& commandLine, const std::wstring& region) {
    const std::wstring needle = L"-CurrentPackageArea=" + region;
    size_t pos = commandLine.find(needle);
    while (pos != std::wstring::npos) {
        const size_t end = pos + needle.size();
        if (end == commandLine.size() || iswspace(commandLine[end]) ||
            commandLine[end] == L'"' || commandLine[end] == L'\x27') {
            return true;
        }
        pos = commandLine.find(needle, pos + 1);
    }
    return false;
}

bool TestVersionProxy() {
    wprintf(L"=== Testing version.dll proxy ===\n");

    // 确认加载的是测试目录下的代理 version.dll, 而不是系统 version.dll
    HMODULE versionModule = GetModuleHandleW(L"version.dll");
    wchar_t modulePath[MAX_PATH] = {};
    if (versionModule != nullptr) {
        GetModuleFileNameW(versionModule, modulePath, MAX_PATH);
    }
    const std::wstring exePath = GetExecutablePath();
    const size_t slash = exePath.find_last_of(L"\\/");
    const std::wstring expectedProxyPath = exePath.substr(0, slash + 1) + L"version.dll";
    Check(
        versionModule != nullptr && _wcsicmp(modulePath, expectedProxyPath.c_str()) == 0,
        L"proxy version.dll is loaded from the executable directory");

    const wchar_t* targetFile = L"C:\\Windows\\System32\\kernel32.dll";

    DWORD handleW = 0;
    const DWORD sizeW = GetFileVersionInfoSizeW(targetFile, &handleW);
    Check(sizeW > 0, L"GetFileVersionInfoSizeW returns version info size");

    DWORD handleA = 0;
    const DWORD sizeA = GetFileVersionInfoSizeA("C:\\Windows\\System32\\kernel32.dll", &handleA);
    Check(sizeA > 0 && sizeA == sizeW, L"GetFileVersionInfoSizeA matches W variant");

    DWORD exHandle = 0;
    const DWORD exSize = GetFileVersionInfoSizeExW(0, targetFile, &exHandle);
    Check(exSize > 0 && exSize == sizeW, L"GetFileVersionInfoSizeExW matches normal variant");

    std::vector<BYTE> versionData(sizeW);
    const BOOL gotInfo = GetFileVersionInfoW(targetFile, 0, sizeW, versionData.data());
    Check(gotInfo != FALSE, L"GetFileVersionInfoW succeeds");

    std::vector<BYTE> versionDataEx(sizeW);
    const BOOL gotInfoEx = GetFileVersionInfoExW(0, targetFile, 0, sizeW, versionDataEx.data());
    Check(gotInfoEx != FALSE, L"GetFileVersionInfoExW succeeds");

    LPVOID translation = nullptr;
    UINT translationLength = 0;
    const BOOL queryW = VerQueryValueW(versionData.data(), L"\\VarFileInfo\\Translation", &translation, &translationLength);
    Check(queryW != FALSE && translationLength >= 4 && translation != nullptr, L"VerQueryValueW can read translation table");

    LPVOID translationA = nullptr;
    UINT translationLengthA = 0;
    const BOOL queryA = VerQueryValueA(versionData.data(), "\\VarFileInfo\\Translation", &translationA, &translationLengthA);
    Check(queryA != FALSE && translationLengthA == translationLength, L"VerQueryValueA can read translation table");

    wchar_t languageName[128] = {};
    const DWORD languageNameLength = VerLanguageNameW(0x0409, languageName, 128);
    Check(languageNameLength > 0 && languageName[0] != L'\0', L"VerLanguageNameW returns a language name");

    // 与直接加载系统原始 version.dll 的结果比较
    wchar_t systemVersionPath[MAX_PATH] = L"C:\\Windows\\System32\\version.dll";
    HMODULE systemVersion = LoadLibraryExW(systemVersionPath, nullptr, 0);
    if (systemVersion != nullptr) {
        using SizeFn = DWORD (WINAPI*)(LPCWSTR, LPDWORD);
        auto systemSizeFn = reinterpret_cast<SizeFn>(GetProcAddress(systemVersion, "GetFileVersionInfoSizeW"));
        DWORD systemHandle = 0;
        const DWORD systemSize = systemSizeFn ? systemSizeFn(targetFile, &systemHandle) : 0;
        Check(systemSize == sizeW, L"proxy result matches system version.dll result");
    } else {
        Check(false, L"could load system version.dll for comparison");
    }

    return g_allPassed;
}

struct DialogActionResult {
    int expectedDefault = 0;
    int selectIndex = -1; // <0 表示点击取消
    bool expectNoDialog = false;
    volatile LONG done = 0;
    bool dialogFound = false;
    bool defaultMatched = false;
    bool actionSent = false;
};

BOOL CALLBACK FindOwnDialogProc(HWND window, LPARAM parameter) {
    DWORD windowPid = 0;
    GetWindowThreadProcessId(window, &windowPid);
    if (windowPid != GetCurrentProcessId()) {
        return TRUE;
    }
    wchar_t className[64] = {};
    wchar_t title[128] = {};
    if (GetClassNameW(window, className, 64) == 0 || wcscmp(className, L"#32770") != 0) {
        return TRUE;
    }
    if (GetWindowTextW(window, title, 128) == 0 || wcscmp(title, kDialogTitle) != 0) {
        return TRUE;
    }
    *reinterpret_cast<HWND*>(parameter) = window;
    return FALSE;
}

HWND FindOwnDialog() {
    HWND result = nullptr;
    EnumWindows(FindOwnDialogProc, reinterpret_cast<LPARAM>(&result));
    return result;
}

DWORD WINAPI DialogWatcherThread(LPVOID parameter) {
    DialogActionResult* action = static_cast<DialogActionResult*>(parameter);
    const ULONGLONG start = GetTickCount64();
    const ULONGLONG waitLimit = action->expectNoDialog ? 1000 : 15000;
    while (GetTickCount64() - start < waitLimit) {
        HWND dialog = FindOwnDialog();
        if (dialog != nullptr) {
            DWORD windowPid = 0;
            GetWindowThreadProcessId(dialog, &windowPid);
            if (windowPid == GetCurrentProcessId()) {
                // 顶层窗口先于子控件创建, 等待控件就绪后再操作
                const ULONGLONG controlWaitStart = GetTickCount64();
                while (GetTickCount64() - controlWaitStart < 5000) {
                    if (GetDlgItem(dialog, kIdRadioFirst) != nullptr &&
                        GetDlgItem(dialog, IDOK) != nullptr) {
                        break;
                    }
                    if (!IsWindow(dialog)) {
                        break;
                    }
                    Sleep(10);
                }
                if (!IsWindow(dialog) || GetDlgItem(dialog, kIdRadioFirst) == nullptr) {
                    Sleep(10);
                    continue;
                }

                action->dialogFound = true;

                if (action->expectNoDialog) {
                    HWND cancelButton = GetDlgItem(dialog, IDCANCEL);
                    if (cancelButton != nullptr) {
                        SendMessageW(cancelButton, BM_CLICK, 0, 0);
                    }
                    InterlockedExchange(&action->done, 1);
                    return 0;
                }

                int checkedId = 0;
                for (int i = kIdRadioFirst; i <= kIdRadioLast; ++i) {
                    if (IsDlgButtonChecked(dialog, i) == BST_CHECKED) {
                        checkedId = i;
                        break;
                    }
                }
                action->defaultMatched = (checkedId == kIdRadioFirst + action->expectedDefault);

                if (action->selectIndex >= 0 && action->selectIndex < 5) {
                    const int radioId = kIdRadioFirst + action->selectIndex;
                    HWND radio = GetDlgItem(dialog, radioId);
                    if (radio != nullptr) {
                        SendMessageW(radio, BM_CLICK, 0, 0);
                    }
                    // 确保选择生效(双击/消息时序不同下也保持确定状态)
                    CheckRadioButton(dialog, kIdRadioFirst, kIdRadioLast, radioId);
                    HWND okButton = GetDlgItem(dialog, IDOK);
                    if (okButton != nullptr) {
                        SendMessageW(okButton, BM_CLICK, 0, 0);
                        action->actionSent = true;
                    }
                } else {
                    HWND cancelButton = GetDlgItem(dialog, IDCANCEL);
                    if (cancelButton != nullptr) {
                        SendMessageW(cancelButton, BM_CLICK, 0, 0);
                        action->actionSent = true;
                    }
                }

                InterlockedExchange(&action->done, 1);
                return 0;
            }
        }
        Sleep(10);
    }
    InterlockedExchange(&action->done, 1);
    return 0;
}

bool RunHookCase(
    const std::wstring& exePath,
    const wchar_t* inputRegion,
    int expectedDefaultIndex,
    int selectIndex,
    const wchar_t* expectedOutputRegion) {
    const std::wstring logPath = GetTempFilePath();
    DeleteFileW(logPath.c_str());

    std::wstring commandLine;
    commandLine += L"\"";
    commandLine += exePath;
    commandLine += L"\" --child \"";
    commandLine += logPath;
    commandLine += L"\" -CurrentPackageArea=";
    commandLine += inputRegion;
    commandLine += L" -NotInstalled -SkipLauncherTokenCheck -PaperStartupToken=ed747b60c1d0e54299e3c078c3bd6a3bbe9ebb1f1f940925ea6dc61e48eb3292-1d2b0acc0d258f332e6945a32bd73f948a698561b89a0afb29ad5f855bd94d57";

    std::vector<wchar_t> commandLineBuffer(commandLine.begin(), commandLine.end());
    commandLineBuffer.push_back(L'\0');

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo{};

    DialogActionResult action;
    action.expectedDefault = expectedDefaultIndex;
    action.selectIndex = selectIndex;

    HANDLE watcherThread = CreateThread(nullptr, 0, DialogWatcherThread, &action, 0, nullptr);
    if (watcherThread == nullptr) {
        Check(false, L"create dialog watcher thread");
        return false;
    }

    const BOOL created = CreateProcessW(
        nullptr,
        commandLineBuffer.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo);

    const DWORD watcherWait = WaitForSingleObject(watcherThread, 20000);
    CloseHandle(watcherThread);

    wchar_t caseDescription[256];
    swprintf_s(
        caseDescription,
        L"case default=%ls select=%d (%ls -> %ls)",
        inputRegion,
        selectIndex,
        inputRegion,
        expectedOutputRegion);
    wprintf(L"--- %ls ---\n", caseDescription);

    Check(created != FALSE, L"CreateProcessW returns TRUE");
    if (!created) {
        DeleteFileW(logPath.c_str());
        return false;
    }

    Check(watcherWait == WAIT_OBJECT_0, L"dialog watcher finished");
    Check(action.dialogFound, L"region dialog was displayed");
    Check(action.defaultMatched, L"dialog default option matches -CurrentPackageArea");
    Check(action.actionSent, L"dialog action was sent");

    Check(
        processInfo.hProcess != nullptr && processInfo.hProcess != INVALID_HANDLE_VALUE &&
            processInfo.hThread != nullptr && processInfo.hThread != INVALID_HANDLE_VALUE,
        L"PROCESS_INFORMATION handles are valid");
    Check(
        processInfo.dwProcessId != 0 &&
            GetProcessId(processInfo.hProcess) == processInfo.dwProcessId,
        L"PROCESS_INFORMATION process id is valid");

    const DWORD waitResult = WaitForSingleObject(processInfo.hProcess, 15000);
    DWORD exitCode = 1;
    if (waitResult == WAIT_OBJECT_0) {
        GetExitCodeProcess(processInfo.hProcess, &exitCode);
    }
    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    Check(waitResult == WAIT_OBJECT_0 && exitCode == 0, L"child process finished successfully");

    std::wstring childCommandLine;
    const bool readOk = ReadTextFileUtf8(logPath, childCommandLine);
    DeleteFileW(logPath.c_str());
    Check(readOk, L"child recorded its command line");

    if (readOk) {
        Check(HasRegionParameter(childCommandLine, expectedOutputRegion), L"child command line has the expected region parameter");

        if (selectIndex < 0) {
            Check(HasRegionParameter(childCommandLine, inputRegion), L"cancel keeps the original region parameter");
        } else if (wcscmp(inputRegion, expectedOutputRegion) != 0) {
            Check(!HasRegionParameter(childCommandLine, inputRegion), L"old region parameter was replaced");
        }

        Check(
            FileContains(childCommandLine, L"-NotInstalled") &&
                FileContains(childCommandLine, L"-SkipLauncherTokenCheck") &&
                FileContains(childCommandLine, L"-PaperStartupToken=ed747b60c1d0e54299e3c078c3bd6a3bbe9ebb1f1f940925ea6dc61e48eb3292-1d2b0acc0d258f332e6945a32bd73f948a698561b89a0afb29ad5f855bd94d57"),
            L"other command line arguments are preserved");
    }

    return g_allPassed;
}

bool RunNoRegionCase(const std::wstring& exePath) {
    wprintf(L"--- case without -CurrentPackageArea parameter ---\n");
    const std::wstring logPath = GetTempFilePath();
    DeleteFileW(logPath.c_str());

    std::wstring commandLine;
    commandLine += L"\"";
    commandLine += exePath;
    commandLine += L"\" --child \"";
    commandLine += logPath;
    commandLine += L"\" -NotInstalled -SkipLauncherTokenCheck";

    std::vector<wchar_t> commandLineBuffer(commandLine.begin(), commandLine.end());
    commandLineBuffer.push_back(L'\0');

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(startupInfo);
    PROCESS_INFORMATION processInfo{};

    DialogActionResult action;
    action.expectNoDialog = true;

    HANDLE watcherThread = CreateThread(nullptr, 0, DialogWatcherThread, &action, 0, nullptr);
    if (watcherThread == nullptr) {
        Check(false, L"create dialog watcher thread");
        return false;
    }

    const BOOL created = CreateProcessW(
        nullptr,
        commandLineBuffer.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &startupInfo,
        &processInfo);

    const DWORD watcherWait = WaitForSingleObject(watcherThread, 5000);
    CloseHandle(watcherThread);

    Check(created != FALSE, L"CreateProcessW returns TRUE");
    if (!created) {
        DeleteFileW(logPath.c_str());
        return false;
    }

    Check(watcherWait == WAIT_OBJECT_0, L"dialog watcher finished");
    Check(!action.dialogFound, L"no region dialog is displayed without -CurrentPackageArea");

    Check(
        processInfo.hProcess != nullptr && processInfo.hProcess != INVALID_HANDLE_VALUE &&
            processInfo.hThread != nullptr && processInfo.hThread != INVALID_HANDLE_VALUE,
        L"PROCESS_INFORMATION handles are valid");
    Check(
        processInfo.dwProcessId != 0 &&
            GetProcessId(processInfo.hProcess) == processInfo.dwProcessId,
        L"PROCESS_INFORMATION process id is valid");

    const DWORD waitResult = WaitForSingleObject(processInfo.hProcess, 15000);
    DWORD exitCode = 1;
    if (waitResult == WAIT_OBJECT_0) {
        GetExitCodeProcess(processInfo.hProcess, &exitCode);
    }
    CloseHandle(processInfo.hThread);
    CloseHandle(processInfo.hProcess);

    Check(waitResult == WAIT_OBJECT_0 && exitCode == 0, L"child process finished successfully");

    std::wstring childCommandLine;
    const bool readOk = ReadTextFileUtf8(logPath, childCommandLine);
    DeleteFileW(logPath.c_str());
    Check(readOk, L"child recorded its command line");

    if (readOk) {
        Check(
            childCommandLine.find(L"-CurrentPackageArea") == std::wstring::npos,
            L"child command line has no region parameter added");
        Check(
            FileContains(childCommandLine, L"--child") &&
                FileContains(childCommandLine, L"-NotInstalled") &&
                FileContains(childCommandLine, L"-SkipLauncherTokenCheck"),
            L"original command line is passed through unchanged");
    }

    return g_allPassed;
}

bool TestCreateProcessHook(const std::wstring& exePath) {
    wprintf(L"=== Testing CreateProcessW hook ===\n");

    const bool r1 = RunHookCase(exePath, L"CN", 0, 2, L"CNS");
    const bool r2 = RunHookCase(exePath, L"CNB", 1, -1, L"CNB");
    const bool r3 = RunHookCase(exePath, L"CNS", 2, 3, L"OS");
    const bool r4 = RunHookCase(exePath, L"OS", 3, 0, L"CN");
    const bool r5 = RunHookCase(exePath, L"OSS", 4, 3, L"OS");
    const bool r6 = RunHookCase(exePath, L"UNKNOWN", 0, 1, L"CNB");
    const bool r7 = RunNoRegionCase(exePath);
    return r1 && r2 && r3 && r4 && r5 && r6 && r7;
}

int RunChildMode(const wchar_t* logPath) {
    const wchar_t* commandLine = GetCommandLineW();
    return WriteTextFileUtf8(logPath, commandLine ? commandLine : L"") ? 0 : 1;
}

} // namespace

int wmain(int argc, wchar_t** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc >= 3 && wcscmp(argv[1], L"--child") == 0) {
        return RunChildMode(argv[2]);
    }

    wchar_t* originalCommandLine = GetCommandLineW();
    if (originalCommandLine != nullptr && wcsstr(originalCommandLine, L"--child ") != nullptr) {
        // 兜底: 如果参数解析失败也支持子进程模式
        for (int i = 1; i + 1 < argc; ++i) {
            if (wcscmp(argv[i], L"--child") == 0) {
                return RunChildMode(argv[i + 1]);
            }
        }
    }

    if (!TestVersionProxy()) {
        wprintf(L"version.dll proxy tests failed.\n");
        return 1;
    }

    const std::wstring exePath = GetExecutablePath();
    if (!TestCreateProcessHook(exePath)) {
        wprintf(L"CreateProcessW hook tests failed.\n");
        return 1;
    }

    wprintf(L"All tests passed.\n");
    return 0;
}
