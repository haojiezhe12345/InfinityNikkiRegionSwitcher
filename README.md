# Infinity Nikki Region Switcher

中文 | [English](README_EN.md)

无限暖暖换区工具 (PC端)

在**同一个游戏客户端**登录 **国服, B服, Steam服, 甚至海外服**  
使多渠道玩家仅需**保留一份游戏客户端**, 节省磁盘空间和更新时消耗的网络流量

本项目实现同一启动器, 同一客户端登录不同区服账号  
另有方案: [在不同启动器共用同一份资源文件的方法](Docs/share_resources_across_launchers_zh.md)

## 使用方法

1. [在 Releases 中下载 `version.dll`](https://github.com/haojiezhe12345/InfinityNikkiRegionSwitcher/releases/latest/download/version.dll)，**放置在与 `InfinityNikki.exe` 同目录下**  
   ![](Screenshots/place.png)  
   注意: **不是**放在启动器目录下!  
   ![](Screenshots/place_wrong.png)  

2. 然后启动游戏, 就会弹窗询问选择区服  
   ![](Screenshots/dialog.png)

## 工作原理

无限暖暖启动流程:

1. 启动器 `launcher.exe` 拉起 Bootstrapper `InfinityNikki.exe`
2. `InfinityNikki.exe` 再拉起游戏本体 `X6Game-Win64-Shipping.exe`

**其中, `InfinityNikki.exe` 会向 `X6Game-Win64-Shipping.exe` 传递区服参数:**

```
-CurrentPackageArea=CN
```

区服参数解释:

| 参数 | 区服 | 账号 |
| --- | --- | --- |
| CN | 国服官服 | 叠纸账号 |
| CNB | 国服 (哔哩哔哩) | 哔哩哔哩账号 |
| CNS | 国服 (Steam) | Steam 账号 (不可绑定国服叠纸账号) |
| OS | 海外官服 | 叠纸海外账号 (与国服不互通) |
| OSS | 海外 Steam 服 | Steam 账号 (可绑定海外叠纸账号) |

**通过修改此区服参数, 就可以实现同一个客户端使用不同渠道登录, 或切换国服和海外服**

经对比: 国服官服, B服, Steam服的 `X6Game-Win64-Shipping.exe` 完全相同, 且 `X6Game\Plugins` 文件夹都同时存在哔哩哔哩SDK, `Engine\Binaries\ThirdParty` 也包含 Steamworks `steam_api64.dll`, 为一个客户端使用不同登录渠道奠定了理论基础

虽然海外服 `X6Game-Win64-Shipping.exe` 与国服存在差异, 但经测试, 国服端传入海外启动参数也可以实现海外叠纸账号和谷歌等第三方渠道登录

## 常见问题

- **为什么没有弹出区服选择窗口?**  
  请检查 `version.dll` 是否放在正确的文件夹, 应该和 `InfinityNikki.exe` 放在一起, 而不是 `launcher.exe`  
  留意是否有杀毒软件拦截提示, 如有, 请放行

- **需要下载官服客户端才能使用吗?**  
  不需要, 只要有任意渠道的客户端, 都可以实现跨渠道登录, 甚至跨国服/海外服登录  
  比如: 官服端可以登B服, Steam端可以登官服, 国服端可以登海外服, 甚至海外端也可以登国服

- **需要保留其他渠道的启动器吗?**  
  可以不留, 账号登录是在游戏客户端内完成的 (登录凭据存放于 `X6Game\Saved\PaperLogs`), 与启动器无关

- **会被游戏自动更新覆盖吗?**  
  应该不会. 本方案不修改任何游戏文件, 仅通过 `version.dll` 注入 `InfinityNikki.exe`. 只要保证 `version.dll` 不被删除即可工作  
  如果游戏更新确实会删除 `version.dll`, 只需重新放回即可

- **游戏设置会跨区服同步吗?**  
  是的, 游戏设置存放于 `X6Game\Saved\Config`, 所有使用此客户端的账号都会读取此设置, 包括画质, 键位, 声音, 语言设置等  
  和同一区服登录不同账号的体验是一样的

- **大喵相册里面的照片可以迁移吗?**  
  可以, 只需把不同客户端的 `X6Game\Saved\GamePlayPhotos` 文件夹合并在一起即可, 不同账号的照片存放在不同的 UID 文件夹, 不同账号之间不会互相干扰  
  注意: `GamePlayPhotos` 文件夹需要显示隐藏文件才能看见

- **会清空已登录账号吗?**  
  不会. 在使用B服登录时, B站账号登录成功后直接可以开始游戏. 切回官服后仍会自动登录叠纸账号. Steam服同理  
  在国服和国际服之间切换时, 会登录失败, 但不会清除账号. 详见下方已知问题

- **会封号吗?**  
  概率极小. 本工具注入的 `InfinityNikki.exe` 不在反作弊保护进程内. 受保护的是 `X6Game-Win64-Shipping.exe`, 本插件不对其进行任何修改注入操作  
  另有社区玩家高强度使用 `version.dll` 等注入 OptiScaler 到受保护的游戏本体进程, 也没有被反作弊拦截或封禁

- **如何卸载?**  
  删除 `InfinityNikki.exe` 同目录下的 `version.dll` 即可

## 已知问题

- **如果已有国服账号登录, 在切换到海外服后, 会提示登录失败**  
  此时账号列表里面仍存在你的国服账号, 如果再次点击登录, 就会再次失败, 导致已登录账号从本机清除. 后续切回国服需要重新输入账号密码  
  因此, 切到海外服的时候, 不要再次登录你的国服账号, 直接选择 `其他账号登录`, 登海外叠纸账号/谷歌等第三方账号即可  
  只要账号还在列表内, 切回国服的时候就不用重新输入账号密码  
  从海外服切回国内同理, 不要在已经登录失败的情况下再次点击登录

- **Steam 国区账号启动到海外 Steam 渠道时, 无法正常充值**  
  商品价格会显示 `价格未知`, 点击购买会弹出错误 `商品数据异常, 无法购买`  
  推测可能是国区账号购买外区内容时受限, 因此无法使用国区 Steam 钱包充值海外账号  
  国服客户端登录海外官服不受影响
