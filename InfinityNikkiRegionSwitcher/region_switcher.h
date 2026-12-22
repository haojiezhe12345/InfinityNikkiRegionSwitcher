#pragma once

#include <cstddef>
#include <string>

namespace region_switcher {

// 窗口标题, 也用于自动化测试查找对话框
static constexpr wchar_t kDialogTitle[] = L"选择想要游玩的游戏区服";

// 显示区服选择对话框. 返回值:
//   0..3: 选中的区服选项下标 (CN/CNB/CNS/OS)
//   -1:   用户取消或对话框创建失败
int ShowRegionDialog(HINSTANCE instance, int defaultIndex);

// 命令行中 -CurrentPackageArea= 参数的位置及默认区服下标
struct CommandLineRegionInfo {
    bool found = false;
    size_t valueStart = 0;
    size_t valueEnd = 0;
    int defaultIndex = 0;
};

CommandLineRegionInfo AnalyzeCommandLine(const std::wstring& commandLine);

// 使用 optionIndex 对应的区服代码替换(或追加) -CurrentPackageArea 参数
std::wstring ReplaceRegionValue(
    const std::wstring& commandLine,
    const CommandLineRegionInfo& info,
    int optionIndex);

// 安装 CreateProcessW 内联 hook
bool InstallCreateProcessHook(HINSTANCE instance);

} // namespace region_switcher
