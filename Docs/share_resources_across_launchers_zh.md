# 无限暖暖 - 不同启动器共用同一份资源文件

如果你安装了多个《无限暖暖》渠道版本 (官服, B服, Steam, 国际服等), 靠启动器的定位游戏功能是无法定位其他渠道的游戏文件的

[README](../README.md) 中提到, 不同区服仅 `InfinityNikki.exe` 有差别 (用于传递不同区服参数), 其他游戏本体的可执行文件 (如 `X6Game-Win64-Shipping.exe`) 都是完全相同的, 仅国服/海外服存在差异, 但不影响跨区游玩

**如果你不喜欢跨区服共用游戏设置, 或者被账号切换绊脚, 本教程共用资源文件的方法值得考虑**

> 本教程针对 Windows 用户, 如果你是安卓 / MacOS / Linux 玩家, 本文也有参考意义, 但你需要熟悉 `ln` 命令以及拥有 root 权限的手机才可以实现

## 游戏文件结构

先来看看游戏客户端文件的构成:

```
InfinityNikki (也可能是 InfinityNikkiBili 或 InfinityNikkiGlobal)
├───InfinityNikki.exe   游戏初始化程序 (由启动器拉起)
├───Engine      虚幻引擎文件
│   ├───Binaries    Chromium 浏览器内核, Steamworks 等
│   ├───Content
│   ├───Extras
│   ├───Plugins     DLSS, XeSS 等
│   └───Saved
└───X6Game      无限暖暖文件
    ├───Binaries    游戏主程序 X6Game-Win64-Shipping.exe (由 InfinityNikki.exe 拉起)
    ├───Content     部分资源文件, 随启动器分发, 约 3G (Steam 版则包含游戏基础文件, 约 50G)
    ├───Plugins     叠纸 SDK, Discord, 哔哩哔哩 SDK, ffmpeg 等
    ├───Samples
    ├───Saved       游戏客户端管理的文件: 包括游戏资源文件, 游戏设置, 大喵相册照片, 已登录的账号凭据等
    │   ├───Config                  游戏设置, 所有账号共用
    │   ├───DataBase                本地用户数据 (比如各种红点), 各个账号独立
    │   ├───FastPatchPaks           版本补丁包 (约 10G)
    │   ├───GamePlayPhotos          大喵相册原始图片
    │   ├───HotUpdate               版本补丁配置数据
    │   ├───Paks                    游戏资源包 (全量下载后约 150G)
    │   ├───PaperLogs               已登录的账号凭据
    │   └───PersistentDownloadDir   游戏热更新的临时下载文件
    ├───ScreenShot  拍照/截图图片输出文件夹, 删除此处的照片不影响游戏内大喵相册
    └───Video       视频录制输出文件夹
```

**除了 `X6Game\Saved` 文件夹, 其他文件都是由启动器管理的**, 也就是游戏本体程序, 加起来大约 3G, **不可跨启动器共享**

**`X6Game\Saved` 文件夹, 包含进入游戏之后下载的资源文件, 全量下载后约 170G, 这里面的资源文件就是可以跨启动器共享的**

对于 Steam 渠道, 部分基础资源文件 (星海地图等, 约 50G) 还存放于 `X6Game\Content`, 由 Steam 负责更新, 需额外关注, 详见: [Steam 渠道资源文件](#steam-x6game-content)

## 需要链接的文件

对于官服/B服/国际服等**非 Steam** 渠道, 只需链接这 4 个文件夹即可:

```
InfinityNikki
└───X6Game
    └───Saved
        ├───FastPatchPaks           补丁包, 约 10 GB
        ├───HotUpdate               热更新配置
        ├───Paks                    资源包, 约 150 GB
        └───PersistentDownloadDir   资源包下载配置
```

### 链接方法

基本原理:

```
mklink /d 文件夹链接名 目标文件夹路径
```

会创建一个文件夹链接 (软链接, symlink), 指向目标文件夹. 这样程序访问软链接时, 操作系统会转发到目标文件夹, 从而实现两个或多个入口指向同一个文件夹

假设我们想要让**B服使用官服的资源文件**, 需要这样链接:

```
B服安装路径\X6Game\Saved\FastPatchPaks         -> 官服安装路径\X6Game\Saved\FastPatchPaks
B服安装路径\X6Game\Saved\HotUpdate             -> 官服安装路径\X6Game\Saved\HotUpdate
B服安装路径\X6Game\Saved\Paks                  -> 官服安装路径\X6Game\Saved\Paks
B服安装路径\X6Game\Saved\PersistentDownloadDir -> 官服安装路径\X6Game\Saved\PersistentDownloadDir
```

接下来实操

假设官服安装在:

```
E:\MyGames\InfinityNikki Launcher\InfinityNikki
```

B服安装在:

```
E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili
```

**先在B服 `E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved` 文件夹打开终端** (注意替换为你的B服安装路径)  
(进入这个文件夹, 右键点击空白处, 选择 `在此处打开终端`, 或者 Shift+右键, 选择 `在此次打开 PowerShell 窗口`)

**先输入 `cmd`**, 因为 mklink 仅在 cmd 下可用, powershell 不识别这个命令

```
Windows PowerShell 5.1
Copyright (C) Microsoft Corporation. All rights reserved.

PS E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved> cmd
Microsoft Windows [Version 10.0.26200.9974]
(c) Microsoft Corporation. All rights reserved.

E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved>
```

然后输入 (注意替换为你的官服安装路径):

```
mklink /d FastPatchPaks "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks"
```

输入完按回车, 就会回显:

```
E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved>mklink /d FastPatchPaks "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks"
symbolic link created for FastPatchPaks <<===>> E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks
```

这样就创建成功一个软链接了  
此时B服的 Saved 文件夹里面就会多出来一个带小箭头图标的 `FastPatchPaks`, 双击进入就是官服的 `FastPatchPaks` 文件夹

然后我们继续链接剩下的 3 个文件夹:

```
mklink /d HotUpdate             "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\HotUpdate"
mklink /d Paks                  "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\Paks"
mklink /d PersistentDownloadDir "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\PersistentDownloadDir"
```

输入完毕后, 输入 `dir` 命令确认结果:

```
E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved>dir
 Volume in drive E has no label.
 Volume Serial Number is 2E90-C2AF

 Directory of E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved

12/23/2026  08:04 AM    <DIR>          .
12/22/2026  07:52 AM    <DIR>          ..
12/22/2026  07:54 AM    <DIR>          Config
12/22/2026  03:10 PM         2,097,152 D3DDriverByteCodeBlob_V4318_D10400_S-1502538408_R161.ushaderprecache
12/23/2026  07:55 AM    <SYMLINKD>     FastPatchPaks [E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks]
12/23/2026  08:04 AM    <SYMLINKD>     HotUpdate [E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\HotUpdate]
12/22/2026  03:09 PM    <DIR>          Logs
12/23/2026  08:04 AM    <SYMLINKD>     Paks [E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\Paks]
12/22/2026  07:54 AM    <DIR>          PaperDb
12/22/2026  07:54 AM    <DIR>          PaperLogs
12/23/2026  08:04 AM    <SYMLINKD>     PersistentDownloadDir [E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\PersistentDownloadDir]
               1 File(s)      2,097,152 bytes
              10 Dir(s)  377,417,371,648 bytes free
```

看到四个 `<SYMLINKD>` 对得上, 就是成功了

**这个时候再进入游戏, B服就会使用国服的资源文件, 包括版本热更新, 也是两边同步的, 只需更新一次**  
在官服里面更新了的资源文件, 会同步到B服, 反过来也一样

由于本方法只链接游戏资源文件, 不链接游戏程序文件, **所以启动器还是要更新两次**

<h3 id="steam-x6game-content">Steam 渠道资源文件</h3>

对于 Steam 渠道, 还需要额外链接 `X6Game\Content` 文件夹, 加上 Saved 里面的, 总共 5 个:

```
InfinityNikki
└───X6Game
    ├───Content     基础资源, 约 50 GB
    └───Saved
        ├───FastPatchPaks           补丁包, 约 10 GB
        ├───HotUpdate               热更新配置
        ├───Paks                    资源包, 约 120 GB
        └───PersistentDownloadDir   资源包下载配置
```

比如我们要让**官服使用 Steam 的文件**, 需要**额外**在官服的 `X6Game` 目录下:

```
E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game
```

执行 (注意替换为你的 Steam / 游戏安装路径):

```
mklink /d Content "E:\Steam\steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Content"
```

最终得到 5 个链接:

```
官服安装路径\X6Game\Content                     -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Content
官服安装路径\X6Game\Saved\FastPatchPaks         -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\FastPatchPaks
官服安装路径\X6Game\Saved\HotUpdate             -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\HotUpdate
官服安装路径\X6Game\Saved\Paks                  -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\Paks
官服安装路径\X6Game\Saved\PersistentDownloadDir -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\PersistentDownloadDir
```

#### 注意事项

官服和 Steam 服的 `X6Game\Content` 文件夹不一样 (官服的比较小, Steam 服的包含基础资源比较大)

Steam 自动更新游戏时会往 `X6Game\Content` 写入约 50G 更新文件, 与此同时官服启动器每次更新客户端时都会清空 `X6Game\Content` 并解压约 3G 文件进去

**因此官服和 Steam 互通文件时稍有不慎就会破坏对方的 `X6Game\Content` 文件夹!**

对此建议的最佳实践是: **让 Steam 保持游戏最新, 官服启动器更新客户端时, 临时重命名官服客户端的 `X6Game\Content` 软链接, 避免破坏 Steam 端文件**:

1. 打开官服启动器
2. 如果右下角显示 `游戏更新` 而不是 `启动游戏`, 先确保 Steam 安装的游戏已是最新 (原因见下面)
3. **将 `InfinityNikki\X6Game\Content` 软链接重命名为 `Content1`**
4. 点击启动器的 `游戏更新`, 进度为 (1/2) 时将会下载解压游戏程序包, 之后会解压出官服的 `Content` 文件夹
5. 如果进入阶段 (2/2), 说明拉起了游戏进程开始下载热更新, 这时要立即退出启动器, 去任务管理器结束游戏进程 `X6Game-Win64-Shipping.exe` (原因见下)
6. **把刚刚官服解压出的 `Content` 文件夹重命名为 `Content2`**
7. **把 `Content1` 软链接重命名回 `Content`**, 指回 Steam 文件

- **为什么要保持 Steam 最新, 还要在下载更新时退出启动器和后台游戏?**  
  Steam 服的 `X6Game\Content` 包含 50G 基础资源, 但官服不含, 如果使用官服 `Content` 进入游戏下载热更新的话, 会检测到缺失基础资源, 从而下载一份重复的 50G 放到 `X6Game\Saved\Paks` 里面, 这样不仅难以清除重复内容, 而且把 `Content` 重新指回 Steam 时可能会引发预期外的行为

**鉴于 Steam 服文件结构不同给维护造成额外麻烦, 强烈建议使用 [Infinity Nikki Steam CN Launch Wrapper](https://github.com/haojiezhe12345/InfinityNikki-SteamCN-LaunchWrapper) 或 [无限暖暖换区工具](https://github.com/haojiezhe12345/InfinityNikkiRegionSwitcher) 直接在 Steam 客户端登录叠纸账号, 这样还能完全让 Steam 维护游戏更新, 无需打开官方启动器**
