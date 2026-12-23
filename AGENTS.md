# 需求

编译一个 `version.dll` proxy, 随 `InfinityNikki.exe` 加载

hook `CreateProcessW`, 当此函数被调用时, 显示一个窗口:

```
选择想要游玩的游戏区服:

- CN (国服官服, 叠纸账号登录)
- CNB (国服哔哩哔哩)
- CNS (国服 Steam, 不可绑定叠纸账号)
- OS (海外服, 叠纸海外账号登录)
- OSS (海外 Steam, 可绑海外叠纸账号)

[确定] [取消]
```

上面四个选项的默认值, 随传入的启动参数而定

游戏传入的启动参数为: `"E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Binaries\Win64\X6Game-Win64-Shipping.exe" X6Game  -CurrentPackageArea=CNB -NotInstalled -SkipLauncherTokenCheck -PaperStartupToken=ed747b60c1d0e54299e3c078c3bd6a3bbe9ebb1f1f940925ea6dc61e48eb3292-1d2b0acc0d258f332e6945a32bd73f948a698561b89a0afb29ad5f855bd94d57`

其中 `-CurrentPackageArea=CNB` 就是区服参数, 比如此条启动参数就要默认选择 `CNB` 选项

用户按下确定后, 根据用户选择修改 `-CurrentPackageArea` 参数的值, 然后调用真实 `CreateProcessW` 启动游戏, 并将返回值返回给调用者

若用户选择取消, 则不改变命令行启动

# 测试

`InfinityNikkiRegionSwitcher.Test` 是测试项目, 编译出一个 exe 用于测试 `version.dll` 是否预期工作:
- 确保对系统原始 `version.dll` 的调用是正确的
- 确保 `CreateProcessW` 可以被正常 hook 并且能正确修改启动参数, 并且能正确获得返回值和 `lpProcessInformation`
- 边界条件:
  - 如果 `CreateProcessW` 不包含 `-CurrentPackageArea` 参数, 则不弹窗询问, 直接传递原命令行
  - 传入的 `-CurrentPackageArea` 未命中任何一个已知区服参数时, 是否会选择默认值兜底

如果 `ida-pro` MCP 可用, 可以看一下 `InfinityNikki.exe` 拉起进程的实现, 并尝试使用真实程序进行测试验证

# 注意事项

hook `CreateProcessW` 之后显示主窗口时, 注意主线程阻塞可能导致未响应
