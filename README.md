<p align="center"><img width="84" alt="Raven wing" src="images/wing.png"></p>
<h1 align="center">Raven for Windows</h1>
<p align="center">Keep a video playing while you work, send music to the tray and let idle tabs sleep.</p>
<p align="center"><b><a href="https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe">Download Raven Setup for Windows x64</a></b> &nbsp; · &nbsp; <a href="https://github.com/nothoov/Raven/releases/latest">Release notes</a> &nbsp; · &nbsp; <a href="https://discord.gg/89YeTh3zgB">Get help on Discord</a></p>

![Raven Home with named tab groups, shortcuts and the Moonrise wallpaper](images/home.png)

## Install Raven

1. On a 64-bit Windows PC with .NET Framework 4.8, [download Raven Setup](https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe).
2. Run **Raven-Setup-x64.exe** and choose whether you want a desktop shortcut. Select **Install Raven**. Setup downloads and verifies the browser for your Windows account. Allow several GB of free space for installation and updates.
3. Choose **Finish** and open Raven from Start. Your default browser stays the same.

**Coming from 0.3.2?** Exit Raven from the tray and run the latest installer to refresh the launcher, updater and browser together. Your profile stays on this PC. Check the installed version at **raven://settings/help**.

<details>
<summary>Setup, offline installation and removal</summary>

![Raven Setup for Windows x64 with an optional desktop shortcut](images/setup.png)

For an offline install, put the matching `Raven-<version>-win64.zip` beside Setup. Leave it zipped. Both files must come from the [same release](https://github.com/nothoov/Raven/releases). To repair an installation, exit Raven from the tray and run Setup again. To remove it, use **Windows Settings → Apps → Installed apps → Raven**. Your profile stays on the PC.
</details>

## Switch between music and video

Open the music note in the toolbar while a regular tab is playing. Adjust the **Volume** slider, or choose **Video** to watch a supported video above the controls. **Compact** returns to the small player. The waveform button opens audio boost and a five-band equalizer. Switch the equalizer off to compare the sound without losing your settings.

<p align="center"><img src="images/player.png" width="366" alt="Compact Raven Player with volume slider"> &nbsp; <img src="images/video.png" width="366" alt="Raven Player showing the same track with video"></p>

Close the browser window and choose **Keep playing** to let other eligible tabs sleep. Close the mini player with **X** to send it to the Windows tray. Click the wing to bring it back or right-click for playback controls and **Exit Raven**.

Keep the source tab open. Closing that tab or exiting Raven ends playback. Private windows and windows capturing the microphone, camera or screen stay out of this mode. Change a remembered choice under **Settings → System → When closing Raven while audio is playing**.

## Protect a site and manage tabs

The shield opens **Raven Guard**. Check how many requests were blocked on the page, pause protection for that site or limit third-party cookies across protected sites. Reload after a change. Some sign-ins need third-party cookies.

![Raven Guard with a per-site switch and a live blocked request count on a demo site](images/guard.png)

Under **Settings → Performance**, choose when eligible background tabs can unload. Balanced waits 15 minutes, Maximum waits 2 minutes and Moderate waits 60 minutes. You can keep selected sites active. Memory use varies with the sites, extensions, video quality and graphics hardware.

## Save media and follow downloads

Right-click supported public media and choose **Save media**. Pick MP3 for audio or MP4 for video. On a YouTube page or link with a playlist ID in the URL, choose **Entire playlist or Mix** and then the format. A Mix uses matching items in the loaded queue, so expand the list first. Only save media you have permission to download.

**Ctrl+J** opens Downloads. Follow the current track, conversion status and verified file count. Raven runs one media export at a time. Canceling leaves completed files in place. Media entries last for this session. The first conversion asks before installing optional media tools. Sign-in-only media, protected streams and live broadcasts are unsupported.

<details>
<summary>See a playlist transfer and the equalizer</summary>

![Raven Downloads showing progress on a sample six-track playlist](images/downloads.png)

<img width="376" src="images/equalizer.png" alt="Equalizer bypass, five frequency controls and audio boost">
</details>

## Bring your bookmarks and history

Open **Settings → Profile and accounts → Import bookmarks and settings**. Choose a detected Brave, Chrome, Edge or Firefox profile and the supported data to copy. If there is no compatible profile, export bookmarks as HTML from the other browser and import that file. Encrypted browser databases may require export. Passwords use the separate password manager import. This process leaves existing sign-in sessions in the original browser.

Use **Customize** on a new tab to choose a wallpaper or local photo, change the clock and shortcuts, or opt into resume for supported videos of at least ten minutes. **Queue** accepts direct file links and runs up to five transfers at once.

## Updates and verification

Launch Raven from Start to check GitHub for engine updates automatically. Downloaded updates install the next time you start Raven after all windows and the tray player have exited. For a manual check, open **raven://settings/help → Raven updates**. Updates to Setup or the launcher require the latest installer.

Raven verifies each update using an embedded RSA public key and a SHA-256 digest. Setup and the browser executables currently lack a Windows Authenticode publisher certificate, so Windows may show **Unknown publisher**. Check the download before running it.

<details>
<summary>How to verify the installer</summary>

Download `SHA256SUMS.txt`, `SHA256SUMS.txt.sig` and `Raven-release.pem` from the same release. In the download folder, compare the installer hash against the matching line in the signed file. PowerShell can calculate it with `Get-FileHash .\Raven-Setup-x64.exe -Algorithm SHA256`.

The SHA-256 of the published public key file is `6223A7EEE31B6970E2C367299B6DE6E36EE54F3763D8610DE658413EEFC240DB`. Keep a trusted copy of that key. To verify the signature with OpenSSL, run `openssl dgst -sha256 -verify Raven-release.pem -signature SHA256SUMS.txt.sig SHA256SUMS.txt`. Expect `Verified OK`.

</details>

## Help and credits

[Join the support Discord](https://discord.gg/89YeTh3zgB) or [report a bug](https://github.com/nothoov/Raven/issues). Include the Raven version, Windows version and steps to reproduce. Remove account details, private URLs and personal files from screenshots.

Raven ships a custom Chromium build. It uses [FFmpeg](https://ffmpeg.org/) under the [LGPL 2.1 or later](https://www.gnu.org/licenses/old-licenses/lgpl-2.1.en.html) and includes data from [HaGeZi](https://github.com/hagezi/dns-blocklists). See **raven://credits** and the installed **Engine/Notices** folder for license texts and attribution. Each release provides its corresponding third-party FFmpeg archive. This repository hosts release information and images. Raven’s development source is private.
