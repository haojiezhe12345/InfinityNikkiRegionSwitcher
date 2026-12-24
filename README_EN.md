# Infinity Nikki Region Switcher

[中文](README.md) | English

Play on China servers with your international Infinity Nikki client, or vice versa. PC clients only.

Enables you to **play on both servers with only one client**, eliminating double disk space and network traffic.

> Note: It only changes the way you log in, it does not, and cannot change your account's game server region (EU, US, Asia, etc.).

This project aims to log in to different servers in one launcher and client.  
There's an alternative way: [To share the 150GB+ resources across different launchers](Docs/share_resources_across_launchers_en.md).

## Usage

1. [Download `version.dll` from Releases](https://github.com/haojiezhe12345/InfinityNikkiRegionSwitcher/releases/latest/download/version.dll) and **place it in the same directory as `InfinityNikki.exe`**  
   ![](Screenshots/place.png)  
   Note: **Do not** place it under the launcher directory!  
   ![](Screenshots/place_wrong.png)  

2. Then launch the game. A dialog will appear asking you to select a region.  
   ![](Screenshots/dialog.png)

## How it works

How Infinity Nikki launches:

1. The launcher `launcher.exe` starts the bootstrapper `InfinityNikki.exe`
2. `InfinityNikki.exe` then starts the game executable `X6Game-Win64-Shipping.exe`

**At step 2, `InfinityNikki.exe` passes the following region parameter to `X6Game-Win64-Shipping.exe`:**

```
-CurrentPackageArea=CN
```

Possible region values are:

| Value | Region | Account |
| --- | --- | --- |
| CN | China official server | Papergames account (Infold CN) |
| CNB | China (Bilibili) | Bilibili account |
| CNS | China (Steam) | Steam account without Papergames account |
| OS | International (Overseas) official server | Infold Games account (Global) |
| OSS | International Steam | Steam account bound to an Infold account |

> To international users who don't know: Infold Games in China is called Papergames. Unlike international official client that allows you to log in with Google or bind Steam to your Infold account, you can't log in with Papergames account in BiliBili or Steam client because the payment methods are isolated.

**By modifying this region parameter, the same client can log in through different channels or switch between the China and international servers.**

As compared, the `X6Game-Win64-Shipping.exe` binaries from the China official server, Bilibili server, and Steam server are all identical. The `X6Game\Plugins` folder contains the Bilibili SDK in all of them, and `Engine\Binaries\ThirdParty` also includes the Steamworks `steam_api64.dll`. This provides the basis for using different login channels with one client.

Although the `X6Game-Win64-Shipping.exe` binaries between China and international differ, it is tested that passing the CN region parameters to the international client still allows you to login with Papergames or BiliBili account.

## FAQ

- **Why the region select dialog does not appear?**  
  Check whether you've put `version.dll` in the correct directory. It should be placed together with `InfinityNikki.exe`, not `launcher.exe`.  
  If any antivirus software blocks it, unblock it manually.

- **Do I need to download the official-server client to use this?**  
  No. Any channel's client can be used for cross-channel login, or even cross-region login between China and international servers.  
  For example, an official-server client can log in to Bilibili, a Steam client can log in to the official server, a China client can log in to the international server, and even an international client can log in to the China server.

- **Do I need to keep launchers for other channels?**  
  You can remove them. Account login is completed inside the game client (login credentials are stored in `X6Game\Saved\PaperLogs`) and does not depend on the launcher.

- **Will it be overwritten by automatic game updates?**  
  Probably not. This solution does not modify any game files; it only injects `version.dll` into `InfinityNikki.exe`. As long as `version.dll` is not deleted, it will keep working.  
  If a game update does delete `version.dll`, simply place it back.

- **Are game settings shared across regions?**  
  Yes. Game settings are stored in `X6Game\Saved\Config`, and all accounts using this client read the same settings, including graphics quality, keybinds, audio, and language.  
  The experience is the same as logging in to different accounts on the same region.

- **Can photos in Momo's Album be migrated?**  
  Yes. Just merge the `X6Game\Saved\GamePlayPhotos` folders from different clients. Photos from different accounts are stored in separate UID folders and do not interfere with each other.  
  Note: you need to show hidden files to see the `GamePlayPhotos` folder.

- **Will it clear logged-in accounts?**  
  No. When switching between the China and international servers, login may fail, but accounts will not be cleared. See the known issues below.  
  By the way, when logging in to the Bilibili server, you can enter the game directly after the Bilibili account login succeeds. After switching back to the official server, the Infold/Papergames account will still logs in automatically. The same applies to the Steam server.

- **Will I get banned?**  
  The probability is extremely low. The `InfinityNikki.exe` injected by this tool is not inside the anti-cheat protected process. The protected process is `X6Game-Win64-Shipping.exe`, and this plugin does not modify or inject anything into it.  
  In addition, some community players have heavily used `version.dll` or similar files to inject OptiScaler into the protected game process without being blocked or banned by anti-cheat.

- **How do I uninstall it?**  
  Delete `version.dll` from the same directory as `InfinityNikki.exe`.

## Known issues

- **If you switch to China server, your international account will fail to login.**  
  At this point your international account is still in the account list. If you click login again, it will fail again and be removed from your machine. If you switch back to the international server later, you'll need to enter the account and password again.  
  Therefore, when switching between servers, avoid clicking login on the failed accounts. Instead, select `Log in with another account` and log in with the corresponding server's account.  
  As long as the account remains on the list, you won't need to re-enter the account and password when switching the server back.  
  In one line: Do not click login again after login has already failed.

- **If you log in to Steam China server with a non-China Steam account, purchases will not be available**  
  The purchase prices will show `Unknown`, and shows `Data error` when trying to purchase.
  This is probably because Steam doesn't allow you to buy items cross-region, which means you won't be able to purchase on China server with your Steam Wallet.  
  Purchasing on official China server with international client is not affected.
