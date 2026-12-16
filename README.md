<p align="center"><img width="84" alt="Raven wing" src="images/wing.png"></p>
<h1 align="center">Raven for Windows</h1>
<p align="center">Group your tabs, keep music in the tray and let idle pages sleep.</p>
<p align="center"><b><a href="https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe">Download Raven Setup · Windows x64</a></b> &nbsp; · &nbsp; <a href="https://github.com/nothoov/Raven/releases/latest">Release notes</a> &nbsp; · &nbsp; <a href="https://discord.gg/89YeTh3zgB">Discord support</a></p>

![Raven Home with the Space wallpaper, clock, search and shortcuts](images/home.png)

## Install Raven

**Raven 0.1** is the first release. You need 64-bit Windows, .NET Framework 4.8 and several GB of free space for installation and updates.

1. [Download Raven Setup](https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe) and run **Raven-Setup-x64.exe**.
2. Choose whether to add a desktop shortcut, then select **Install Raven**. Setup downloads and verifies the browser for your Windows account.
3. Select **Finish** and open Raven from Start. Your default browser stays the same.

**Already on the original 0.1?** This refresh keeps the same version, so the updater skips it. Exit Raven, including the tray player. Download the new Setup into a folder without the old ZIP, run it and select **Install Raven**. Your profile stays on this PC.

**Already using a preview build?** Exit Raven from the tray and run Setup once to switch to the release channel. Your local browser profile stays on your PC. Open **raven://settings/help** to check the version.

<details>
<summary>Setup, offline installation and removal</summary>

![Raven 0.1 Setup with an optional desktop shortcut](images/setup.png)

To install offline, put **Raven-0.1-win64.zip** beside **Raven-Setup-x64.exe** and leave it zipped. Use both files from [the same release](https://github.com/nothoov/Raven/releases/tag/v0.1). To repair an installation, exit Raven from the tray and run Setup again. To uninstall, use **Windows Settings → Apps → Installed apps → Raven**. Your profile stays on the PC.
</details>

## Keep listening while you work

Open the music note in the toolbar while a regular tab is playing. Adjust **Volume** in the mini player. Choose **Video** for supported videos or **Compact** for controls only.

<p align="center"><img src="images/player.png" width="366" alt="Compact Raven Player showing volume and playback controls"> &nbsp; <img src="images/video.png" width="366" alt="The same track playing in video mode"></p>

Close the browser window and choose **Keep playing**. Other eligible tabs can sleep. Close the player with **X** to move it to the Windows tray. Click the wing to bring it back, or right-click for playback controls and **Exit Raven**.

Keep the source tab open. Closing that tab or exiting Raven ends playback. Private windows and windows sharing a microphone, camera or screen stay out of this mode. Change a remembered choice under **Settings → System → When closing Raven while audio is playing**.

<details>
<summary>Raven Audio and the browser menu</summary>

Select the waveform to adjust audio boost and the five-band equalizer. You can bypass the equalizer while keeping your presets. The grid beside your profile opens Raven’s main menu.

<p align="center"><img src="images/equalizer.png" width="342" alt="Audio boost and equalizer controls for a sample track"> &nbsp; <img src="images/menu.png" width="340" alt="Raven menu with private browsing, library and settings"></p>
</details>

## Protect a site and manage tabs

The shield opens **Raven Guard**. Check blocked requests, pause protection for one site or limit third-party cookies across protected sites. Reload after a change. Some sign-ins need third-party cookies.

![Raven Guard showing per-site controls and blocked requests on a demonstration page](images/guard.png)

Under **Settings → Performance**, choose when eligible idle tabs unload. Balanced waits 15 minutes, Maximum waits 2 minutes and Moderate waits 60 minutes. You can keep selected sites active. Memory use varies with the sites, extensions, video quality and graphics hardware.

## Save media and follow downloads

Right-click supported public media and choose **Save media**. Pick MP3 for audio or MP4 for video. For YouTube pages or links with a playlist ID, choose **Entire playlist or Mix** and then the format. Expand a Mix first so Raven can read the loaded items. Only save media you have permission to download.

![Downloads tracking the second song in a sample six-track playlist](images/downloads.png)

Press **Ctrl+J** to follow the current track, conversion status and file count. Raven runs one media export at a time. Canceling keeps completed files. Media entries last for the session. The first conversion asks before installing optional tools. Protected streams, live broadcasts and media that requires a sign-in are unsupported.

For direct file links, open **Queue** on a new tab. Paste the links, add them to the queue and choose **Start**. You can run up to five transfers at once.

## Make Raven yours

Open **Settings → Profile and accounts → Import bookmarks and settings** to copy supported data from a detected Brave, Chrome, Edge or Firefox profile. You can also import a bookmarks HTML file. Use the separate password manager import for passwords. Existing sign-in sessions stay in the original browser.

Use the arrows in the lower right of a new tab to switch between **Space**, **Carnival**, **Vibes**, **Gaming** and the quieter **Ink** background. The four illustrated scenes feature the Raven wing and work offline.

<p align="center">
  <img width="49%" src="images/carnival.png" alt="Raven Home with the wing lighting a Ferris wheel">
  <img width="49%" src="images/vibes.png" alt="Raven Home with a sunset music studio">
  <img width="49%" src="images/gaming.png" alt="Raven Home with a neon racing scene">
  <img width="49%" src="images/customize.png" alt="The wallpaper picker in Customize Raven">
</p>

Click the wallpaper name to open **Customize Raven**. Choose a local photo, show or hide the clock and shortcuts, or opt into resume for videos of at least ten minutes. Press **/** to focus search on a new tab.

## Updates and verification

Raven checks GitHub when you launch it. After a signed engine update downloads, exit all Raven windows and the tray player, then start Raven again to install it. For a manual check, open **raven://settings/help → Raven updates**. To refresh Setup or the launcher, run the latest installer.

Raven checks the RSA signature on each update manifest and verifies the ZIP against its SHA-256 digest. The Windows executables have no Authenticode certificate, so Windows may show **Unknown publisher**.

<details>
<summary>Verify the installer</summary>

Download `SHA256SUMS.txt`, `SHA256SUMS.txt.sig` and `Raven-release.pem` from the same release. The SHA-256 of the public key file is `6223A7EEE31B6970E2C367299B6DE6E36EE54F3763D8610DE658413EEFC240DB`. Keep a trusted copy of the key.

With OpenSSL installed, run `openssl dgst -sha256 -verify Raven-release.pem -signature SHA256SUMS.txt.sig SHA256SUMS.txt`. Expect `Verified OK`. In PowerShell, compare `Get-FileHash .\Raven-Setup-x64.exe -Algorithm SHA256` with the installer line in the verified file.
</details>

## Help and credits

[Join the support Discord](https://discord.gg/89YeTh3zgB) or [report a bug](https://github.com/nothoov/Raven/issues). Include the Raven version, Windows version and steps to reproduce. Remove personal details from screenshots.

Raven ships a custom Chromium build. It uses [FFmpeg](https://ffmpeg.org/) under the [LGPL 2.1 or later](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.en.html) and includes data from [HaGeZi](https://github.com/hagezi/dns-blocklists). See **raven://credits** and the installed **Engine/Notices** folder for license texts and attribution. The [matching unmodified FFmpeg archive](https://chromium.googlesource.com/chromium/third_party/ffmpeg/+archive/69fcec9338cdd9f1c48ee80851c2edbb337328b7.tar.gz) is available from the upstream project.

This repository contains the public guide and images. GitHub’s automatically generated repository archives contain those same files. Raven’s development source is private.
