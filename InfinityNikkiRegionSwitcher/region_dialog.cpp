#include "pch.h"
#include "region_switcher.h"

#include <cwctype>
#include <cstring>
#include <vector>

namespace region_switcher {
namespace {

struct RegionOption {
    const wchar_t* code;
    const wchar_t* label;
};

const RegionOption kOptions[] = {
    {L"CN", L"CN (国服官服, 叠纸账号登录)"},
    {L"CNB", L"CNB (国服哔哩哔哩)"},
    {L"CNS", L"CNS (国服 Steam, 不可绑定叠纸账号)"},
    {L"OS", L"OS (海外服, 叠纸海外账号登录)"},
    {L"OSS", L"OSS (海外 Steam, 可绑海外叠纸账号)"},
};

constexpr int kOptionCount = static_cast<int>(sizeof(kOptions) / sizeof(kOptions[0]));
constexpr wchar_t kParamPrefix[] = L"-CurrentPackageArea=";
constexpr size_t kParamPrefixLength = sizeof(kParamPrefix) / sizeof(kParamPrefix[0]) - 1;

constexpr int kIdStaticPrompt = 1000;
constexpr int kIdRadioFirst = 1001;
constexpr int kIdRadioLast = kIdRadioFirst + kOptionCount - 1;

bool EqualsIgnoreCase(const std::wstring& text, size_t start, size_t length, const wchar_t* expected) {
    const size_t expectedLength = wcslen(expected);
    if (length != expectedLength) {
        return false;
    }
    return _wcsnicmp(text.c_str() + start, expected, expectedLength) == 0;
}

bool IsWhitespace(wchar_t ch) {
    return iswspace(ch) != 0;
}

// 将缓冲区指针按 4 字节对齐
BYTE* Align4(BYTE* ptr) {
    return reinterpret_cast<BYTE*>((reinterpret_cast<uintptr_t>(ptr) + 3) & ~static_cast<uintptr_t>(3));
}

void WriteWord(BYTE*& ptr, WORD value) {
    memcpy(ptr, &value, sizeof(value));
    ptr += sizeof(value);
}

void WriteDword(BYTE*& ptr, DWORD value) {
    memcpy(ptr, &value, sizeof(value));
    ptr += sizeof(value);
}

void WriteString(BYTE*& ptr, const wchar_t* value) {
    const size_t bytes = (wcslen(value) + 1) * sizeof(wchar_t);
    memcpy(ptr, value, bytes);
    ptr += bytes;
}

// 向对话框模板追加一个控件
void AddDialogItem(
    BYTE*& ptr,
    DWORD style,
    short x,
    short y,
    short cx,
    short cy,
    WORD id,
    WORD classAtom,
    const wchar_t* text) {
    ptr = Align4(ptr);

    WriteDword(ptr, style);
    WriteDword(ptr, 0); // dwExtendedStyle
    WriteWord(ptr, static_cast<WORD>(x));
    WriteWord(ptr, static_cast<WORD>(y));
    WriteWord(ptr, static_cast<WORD>(cx));
    WriteWord(ptr, static_cast<WORD>(cy));
    WriteWord(ptr, id);

    WriteWord(ptr, 0xFFFF); // 系统类
    WriteWord(ptr, classAtom);
    WriteString(ptr, text);
    WriteWord(ptr, 0); // 无创建数据
}

INT_PTR CALLBACK RegionDialogProc(HWND hwndDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_INITDIALOG: {
        int defaultIndex = static_cast<int>(lParam);
        if (defaultIndex < 0 || defaultIndex >= kOptionCount) {
            defaultIndex = 0;
        }
        CheckRadioButton(hwndDlg, kIdRadioFirst, kIdRadioLast, kIdRadioFirst + defaultIndex);
        SetFocus(GetDlgItem(hwndDlg, kIdRadioFirst + defaultIndex));
        SetForegroundWindow(hwndDlg);
        return FALSE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK: {
            int selected = -1;
            for (int i = 0; i < kOptionCount; ++i) {
                if (IsDlgButtonChecked(hwndDlg, kIdRadioFirst + i) == BST_CHECKED) {
                    selected = i;
                    break;
                }
            }
            if (selected < 0) {
                selected = 0;
            }
            EndDialog(hwndDlg, selected + 1);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        default:
            break;
        }
        break;
    case WM_CLOSE:
        EndDialog(hwndDlg, 0);
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

} // namespace

int ShowRegionDialog(HINSTANCE instance, int defaultIndex) {
    alignas(8) BYTE buffer[4096];
    memset(buffer, 0, sizeof(buffer));
    BYTE* ptr = buffer;

    // DLGTEMPLATE
    constexpr DWORD dialogStyle =
        WS_POPUP | WS_CAPTION | WS_SYSMENU | DS_MODALFRAME | DS_CENTER | DS_SETFONT;
    WriteDword(ptr, dialogStyle);
    WriteDword(ptr, 0); // dwExtendedStyle
    constexpr WORD itemCount = 1 + kOptionCount + 2;
    WriteWord(ptr, itemCount);
    WriteWord(ptr, 0);  // x
    WriteWord(ptr, 0);  // y
    WriteWord(ptr, 260); // cx (dialog units)
    WriteWord(ptr, 128); // cy

    WriteWord(ptr, 0); // 无菜单
    WriteWord(ptr, 0); // 默认对话框类
    WriteString(ptr, kDialogTitle);

    // DS_SETFONT 模板附加字段: 字号 + 字体名
    WriteWord(ptr, 9);
    WriteString(ptr, L"Microsoft YaHei"); // 微软雅黑

    // 提示文本
    AddDialogItem(
        ptr,
        WS_CHILD | WS_VISIBLE,
        10, 8, 240, 12,
        kIdStaticPrompt,
        0x0082, // Static
        L"选择想要游玩的游戏区服:");

    // 四个区服单选项
    for (int i = 0; i < kOptionCount; ++i) {
        DWORD style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTORADIOBUTTON;
        if (i == 0) {
            style |= WS_GROUP;
        }
        AddDialogItem(
            ptr,
            style,
            16, static_cast<short>(24 + i * 14), 232, 12,
            static_cast<WORD>(kIdRadioFirst + i),
            0x0080, // Button
            kOptions[i].label);
    }

    // 确定 / 取消按钮
    AddDialogItem(
        ptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
        136, 102, 52, 14,
        IDOK,
        0x0080,
        L"确定");
    AddDialogItem(
        ptr,
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        194, 102, 52, 14,
        IDCANCEL,
        0x0080,
        L"取消");

    const int result = static_cast<int>(DialogBoxIndirectParamW(
        instance,
        reinterpret_cast<LPCDLGTEMPLATEW>(buffer),
        nullptr,
        RegionDialogProc,
        static_cast<LPARAM>(defaultIndex)));

    if (result <= 0) {
        return -1;
    }
    return result - 1;
}

CommandLineRegionInfo AnalyzeCommandLine(const std::wstring& commandLine) {
    CommandLineRegionInfo info;
    info.defaultIndex = 0;

    const size_t length = commandLine.size();
    for (size_t pos = 0; pos < length; ++pos) {
        if (pos != 0 && !IsWhitespace(commandLine[pos - 1])) {
            continue;
        }
        if (pos + kParamPrefixLength > length) {
            continue;
        }
        if (_wcsnicmp(commandLine.c_str() + pos, kParamPrefix, kParamPrefixLength) != 0) {
            continue;
        }

        size_t valueStart = pos + kParamPrefixLength;
        size_t valueEnd = valueStart;
        wchar_t quote = 0;
        if (valueStart < length && (commandLine[valueStart] == L'"' || commandLine[valueStart] == L'\'')) {
            quote = commandLine[valueStart];
            ++valueStart;
            valueEnd = valueStart;
            while (valueEnd < length && commandLine[valueEnd] != quote) {
                ++valueEnd;
            }
        } else {
            while (valueEnd < length && !IsWhitespace(commandLine[valueEnd])) {
                ++valueEnd;
            }
        }

        info.found = true;
        info.valueStart = valueStart;
        info.valueEnd = valueEnd;
        info.defaultIndex = 0;

        const size_t valueLength = valueEnd - valueStart;
        for (int i = 0; i < kOptionCount; ++i) {
            if (EqualsIgnoreCase(commandLine, valueStart, valueLength, kOptions[i].code)) {
                info.defaultIndex = i;
                break;
            }
        }
        return info;
    }

    return info;
}

std::wstring ReplaceRegionValue(
    const std::wstring& commandLine,
    const CommandLineRegionInfo& info,
    int optionIndex) {
    if (optionIndex < 0 || optionIndex >= kOptionCount) {
        return commandLine;
    }
    const wchar_t* code = kOptions[optionIndex].code;
    if (info.found) {
        std::wstring result;
        result.reserve(commandLine.size() + 4);
        result.append(commandLine, 0, info.valueStart);
        result += code;
        result.append(commandLine, info.valueEnd, std::wstring::npos);
        return result;
    }

    std::wstring result = commandLine;
    if (!result.empty() && !IsWhitespace(result.back())) {
        result += L' ';
    }
    result += L"-CurrentPackageArea=";
    result += code;
    return result;
}

} // namespace region_switcher
