<p align="center"><img width="84" alt="Raven" src="images/raven.png"></p>
<h1 align="center">Raven for Windows</h1>
<p align="center">Group your tabs, keep music playing in the tray and let idle pages sleep.</p>
<p align="center"><b><a href="https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe">Download Raven Setup · Windows x64</a></b> &nbsp; · &nbsp; <a href="https://github.com/nothoov/Raven/releases/latest">Release notes</a> &nbsp; · &nbsp; <a href="https://discord.gg/89YeTh3zgB">Discord support</a></p>

![Raven Home with the Space wallpaper, grouped tabs and shortcuts](images/home.png)

## Install Raven

**Raven 0.1** runs on 64-bit Windows with .NET Framework 4.8. Allow several GB of free space for installation and updates.

1. [Download Raven Setup](https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe) and run **Raven-Setup-x64.exe**.
2. Choose whether to add a desktop shortcut, then select **Install Raven**. Setup downloads and verifies the browser for your Windows account.
3. Select **Finish** and open Raven from Start. Your default browser stays the same.

**Already running 0.1?** The new raven head, updated stream picker and taskbar icon fix are in a replacement build of 0.1. Automatic updates skip equal versions. Exit Raven completely, including the tray player. Download the current Setup into a folder without an older Raven ZIP and run it once. Your local profile stays in place. Preview users can follow the same steps to join the stable channel.

<details>
<summary>Setup, offline installation and removal</summary>

![Raven 0.1 Setup with the optional desktop shortcut](images/setup.png)

For offline installation, download **Raven-0.1-win64.zip** and **Raven-Setup-x64.exe** together from [the release page](https://github.com/nothoov/Raven/releases/tag/v0.1). Keep them in the same folder and leave the ZIP compressed. To repair an installation, exit Raven from the tray and run Setup again. To uninstall, use **Windows Settings → Apps → Installed apps → Raven**. Your profile stays on the PC.
</details>

## Keep listening while you work

Open the music note in the toolbar while a regular tab is playing. Use the volume slider in Raven Player. Choose **Video** for supported videos or **Compact** for controls only.

<p align="center"><img src="images/player.png" width="366" alt="Compact Raven Player with volume and playback controls"> &nbsp; <img src="images/video.png" width="366" alt="Raven Player in video mode with the same sample track"></p>

Close the browser window and choose **Keep playing**. Other eligible tabs can sleep. Close the player with **X** to move it to the Windows tray. Click the Raven icon to bring it back, or right-click for playback controls and **Exit Raven**.

Keep the source tab open. Closing that tab or exiting Raven ends playback. Private windows and windows sharing a microphone, camera or screen stay out of this mode. Change a remembered choice under **Settings → System → When closing Raven while audio is playing**.

<details>
<summary>Raven Audio and the browser menu</summary>

Select the waveform to adjust audio boost and the five-band equalizer. Switch off the equalizer to bypass it while keeping your preset. Open the grid beside your profile for Raven’s main menu.

<p align="center"><img src="images/equalizer.png" width="342" alt="Raven Audio with the Voice preset and equalizer toggle"> &nbsp; <img src="images/menu.png" width="340" alt="Raven menu with private browsing, library and settings"></p>
</details>

## Save media and follow downloads

Open the **waveform** while a supported stream is playing. Select **Download stream**, then choose a source, format, quality and audio track. Available choices depend on the stream. Save the file and keep the source tab open until the transfer finishes.

<p align="center"><img src="images/transfer.png" width="360" alt="Download stream and progress in the audio panel"> &nbsp; <img src="images/stream.png" width="360" alt="Stream picker with two video qualities, audio selection and estimated size"></p>

For supported public media, right-click and choose **Save media** to save MP3 audio or MP4 video. For a YouTube playlist, expand the list first, then choose **Entire playlist or Mix** and the format. Raven can read the items loaded on the page.

Press **Ctrl+J** or open **Downloads** to follow progress and cancel a transfer. Canceling a playlist keeps completed files. Media entries last for the session. The first conversion asks before installing optional tools.

![Download history tracking the second song in a six-track sample playlist](images/downloads.png)

Only save media you have permission to download. Live broadcasts and copy-protected streams are unsupported. For direct file links, open **Queue** from Raven Home, paste the links and choose **Start**. Up to five direct transfers can run at once.

## Protect a site and manage tabs

Select the shield to open **Raven Guard**. Check blocked requests, pause protection for one site or limit third-party cookies across protected sites. Reload after a change. Some sign-ins need third-party cookies.

![Raven Guard with per-site controls and a blocked request count on a demonstration page](images/guard.png)

Under **Settings → Performance**, choose when eligible idle tabs unload. Balanced waits 15 minutes, Maximum waits 2 minutes and Moderate waits 60 minutes. You can keep selected sites active.

## Make Raven yours

Open **Settings → Profile and accounts → Import bookmarks and settings** to copy supported data from a detected Brave, Chrome, Edge or Firefox profile. You can also import a bookmarks HTML file. Use the separate password manager import for passwords. Existing sign-in sessions stay in the original browser.

Use the arrows at the lower right of Raven Home to switch between **Space**, **Carnival**, **Vibes**, **Gaming** and **Ink**. The built-in scenes work offline.

<p align="center">
  <img width="49%" src="images/carnival.png" alt="Carnival with the raven head lighting a Ferris wheel">
  <img width="49%" src="images/vibes.png" alt="Vibes with a sunset music studio">
  <img width="49%" src="images/gaming.png" alt="Gaming with a neon city and sports car">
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
