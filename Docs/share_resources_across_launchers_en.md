# Infinity Nikki - Share 150GB+ resources across different launchers

If you have different region versions of Infinity Nikki installed, the Launcher's Locate Game function won't recognize installations from different regions.

As mentioned in [README](../README_EN.md), only `InfinityNikki.exe` differs across regions (it passes the region parameter to the game executable); other game executable files are fully identical, except those between the China and International versions. But this won't stop you from cross-login.

**If you don't like sharing game settings across server regions, or you find account switching troublesome, this tutorial may be a better choice for you.**

> This tutorial targets Windows users. If you play on Android / MacOS / Linux, this may also help you, but only when you are familiar with the `ln` command or have a rooted Android device.

## The structure of game files

Let's take a look at the game files:

```
InfinityNikkiGlobal (may also be InfinityNikki or InfinityNikkiBili)
├───InfinityNikki.exe   The game bootstrapper (launched by the Launcher)
├───Engine          Unreal Engine files
│   ├───Binaries        Chromium Embedded Framework, Steamworks, etc.
│   ├───Content
│   ├───Extras
│   ├───Plugins         DLSS, XeSS, etc.
│   └───Saved
└───X6Game          Infinity Nikki files
    ├───Binaries        Game executable X6Game-Win64-Shipping.exe (launched by InfinityNikki.exe)
    ├───Content         About 3 GB resources distributed by the Launcher (On Steam, it's 50 GB including basic gameplay resources)
    ├───Plugins         Infold SDK, Discord, BiliBili SDK, ffmpeg, etc.
    ├───Samples
    ├───Saved           Files managed by the game client: Including resources, user settings, Momo Album, login credentials
    │   ├───Config                  Game user settings, used across different accounts
    │   ├───DataBase                Local user databases (like unread items), individual to every account
    │   ├───FastPatchPaks           About 10 GB of patches, changed every version
    │   ├───GamePlayPhotos          Momo Album
    │   ├───HotUpdate               Hot patch and update config
    │   ├───Paks                    About 150 GB of game resources (maps, clothes, etc.)
    │   ├───PaperLogs               Login credentials
    │   └───PersistentDownloadDir   Temporary download directory
    ├───ScreenShot      Output folder of photos and screenshots
    └───Video           Output folder of video recordings
```

**All files except `X6Game\Saved` are managed by the launcher**, they're game executables that occupy about 3 GB, **not sharable across launchers.**

**`X6Game\Saved` contains resources that are downloaded inside the game, about 170 GB if you choose to download all, sharable across launchers.**

For Steam installations, there's another 50 GB of basic resources (including the Sea of Stars) saved in `X6Game\Content` and managed by Steam. If you want to share resources between Steam and the official client, you should pay extra attention to [Special requirements for Steam installations](#steam-x6game-content).

## Files to link

For **non-Steam** channels such as the official / Bilibili / global clients, you only need to link these 4 folders:

```
InfinityNikki
└───X6Game
    └───Saved
        ├───FastPatchPaks           Patch packages, about 10 GB
        ├───HotUpdate               Hot update configuration
        ├───Paks                    Resource packs, about 150 GB
        └───PersistentDownloadDir   Resource download configuration
```

### How to link

Basic principle:

```
mklink /d LinkName TargetFolderPath
```

This creates a folder link (symbolic link, symlink) pointing to the target folder. When a program accesses the symlink, Windows redirects it to the target folder, so two or more entry points can refer to the same folder.

Suppose we want the **Bilibili client to use the official client's resources**. We need to link them like this:

```
<Bilibili install path>\X6Game\Saved\FastPatchPaks         -> <Official install path>\X6Game\Saved\FastPatchPaks
<Bilibili install path>\X6Game\Saved\HotUpdate             -> <Official install path>\X6Game\Saved\HotUpdate
<Bilibili install path>\X6Game\Saved\Paks                  -> <Official install path>\X6Game\Saved\Paks
<Bilibili install path>\X6Game\Saved\PersistentDownloadDir -> <Official install path>\X6Game\Saved\PersistentDownloadDir
```

Now let's do it step by step.

Suppose the official client is installed at:

```
E:\MyGames\InfinityNikki Launcher\InfinityNikki
```

and the Bilibili client is installed at:

```
E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili
```

**First, open a terminal in the Bilibili client's `E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved` folder** (remember to replace this with your own Bilibili install path)  
(Enter the folder, right-click on an empty area and select `Open in Terminal`, or Shift+right-click and select `Open PowerShell window here`)

**Type `cmd` first**, because `mklink` is only available in cmd and is not recognized by PowerShell.

```
Windows PowerShell 5.1
Copyright (C) Microsoft Corporation. All rights reserved.

PS E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved> cmd
Microsoft Windows [Version 10.0.26200.9974]
(c) Microsoft Corporation. All rights reserved.

E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved>
```

Then enter the following (remember to replace the path with your official install path):

```
mklink /d FastPatchPaks "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks"
```

Press Enter, and you will see:

```
E:\MyGames\InfinityNikkiBili Launcher\InfinityNikkiBili\X6Game\Saved>mklink /d FastPatchPaks "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks"
symbolic link created for FastPatchPaks <<===>> E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\FastPatchPaks
```

One symlink is now created. The Bilibili client's `Saved` folder will now contain a `FastPatchPaks` with a small shortcut arrow icon; double-clicking it opens the official client's `FastPatchPaks` folder.

Next, link the remaining 3 folders:

```
mklink /d HotUpdate             "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\HotUpdate"
mklink /d Paks                  "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\Paks"
mklink /d PersistentDownloadDir "E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game\Saved\PersistentDownloadDir"
```

After entering them, run `dir` to confirm the result:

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

If all four entries show `<SYMLINKD>`, it worked.

**Now launch the game again. The Bilibili client will use the official client's resources, and version hot updates will also stay in sync, so you only need to update once.** Resources updated from the official client will sync to the Bilibili client, and vice versa.

Since this method only links game resource files and does not link game program files, **you still need to update twice through the launchers.**

<h3 id="steam-x6game-content">Special requirements for Steam</h3>

For Steam installations, you need to link an extra `X6Game\Content` folder. Together with the folders inside `Saved`, that makes 5 in total:

```
InfinityNikki
└───X6Game
    ├───Content         Basic resources, about 50 GB
    └───Saved
        ├───FastPatchPaks           Patch packages, about 10 GB
        ├───HotUpdate               Hot update configuration
        ├───Paks                    Resource packs, about 120 GB
        └───PersistentDownloadDir   Resource download configuration
```

For example, if we want the **official client to use Steam's files**, we additionally need to create a link in the official client's `X6Game` directory:

```
E:\MyGames\InfinityNikki Launcher\InfinityNikki\X6Game
```

Run the following (replace with your own Steam / game install path):

```
mklink /d Content "E:\Steam\steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Content"
```

In the end you will have 5 links:

```
<Official install path>\X6Game\Content                     -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Content
<Official install path>\X6Game\Saved\FastPatchPaks         -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\FastPatchPaks
<Official install path>\X6Game\Saved\HotUpdate             -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\HotUpdate
<Official install path>\X6Game\Saved\Paks                  -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\Paks
<Official install path>\X6Game\Saved\PersistentDownloadDir -> steamapps\common\Infinity Nikki\InfinityNikki\X6Game\Saved\PersistentDownloadDir
```

#### Notes

The official client's and Steam client's `X6Game\Content` folders are different (the official one is smaller, while Steam's includes the larger basic resources).

When Steam automatically updates the game, it writes about 50 GB of update files into `X6Game\Content`. At the same time, every time the official launcher updates the client, it clears `X6Game\Content` and extracts about 3 GB of files into it.

**Therefore, sharing files between the official client and Steam can easily damage the other side's `X6Game\Content` folder if you are not careful!**

The recommended best practice is: **keep Steam's game up to date; when the official launcher updates the client, temporarily rename the official client's `X6Game\Content` symlink to avoid damaging Steam's files**:

1. Open the official launcher.
2. If the bottom-right corner shows `Update Game` instead of `Launch Game`, first make sure the game installed in Steam is already up to date (see below for why).
3. **Rename the `InfinityNikki\X6Game\Content` symlink to `Content1`**.
4. Click `Update Game` in the launcher. At progress (1/2), it will download and extract the game program package, and then extract the official client's `Content` folder.
5. If it reaches stage (2/2), it means the game process has been launched to download hot updates. Immediately exit the launcher and end `X6Game-Win64-Shipping.exe` in Task Manager (see below for why).
6. **Rename the `Content` folder just extracted by the official client to `Content2`**.
7. **Rename the `Content1` symlink back to `Content`**, pointing to Steam's files again.

- **Why do we need to keep Steam up to date, and why must we exit the launcher and background game during updates?**  
  Steam's `X6Game\Content` contains 50 GB of basic resources, but the official client does not. If you enter the game using the official client's `Content` to download hot updates, it will detect the missing basic resources and download a duplicate 50 GB into `X6Game\Saved\Paks`. That not only makes the duplicate content hard to remove, but may also cause unexpected behavior when you point `Content` back to Steam.

**Because the different file structure of the Steam client creates extra maintenance hassle, it is strongly recommended to use [Infinity Nikki Steam CN Launch Wrapper](https://github.com/haojiezhe12345/InfinityNikki-SteamCN-LaunchWrapper) or [Infinity Nikki Region Switcher](https://github.com/haojiezhe12345/InfinityNikkiRegionSwitcher) to log in with an Infold account directly in the Steam client. This also lets Steam fully manage game updates, without opening the official launcher at all.**
