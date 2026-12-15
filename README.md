<p align="center"><img width="86" alt="Raven wing" src="images/wing.png"></p>
<h1 align="center">Raven for Windows</h1>
<p align="center">A desktop browser with a tray player, a built-in blocker and tabs that sleep when you step away.</p>
<p align="center"><b><a href="https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe">Download Raven Setup for Windows x64</a></b> &nbsp; · &nbsp; <a href="https://github.com/nothoov/Raven/releases/latest">Release notes</a> &nbsp; · &nbsp; <a href="https://discord.gg/89YeTh3zgB">Get help on Discord</a></p>

![Raven Home with horizontal tabs, a Moonrise background and shortcut tiles](images/home.png)

## Install Raven

1. On a 64-bit Windows PC with .NET Framework 4.8, [download Raven-Setup-x64.exe](https://github.com/nothoov/Raven/releases/latest/download/Raven-Setup-x64.exe).
2. Run Setup and choose whether you want a desktop shortcut. **Install Raven** downloads the browser, verifies the signed package and installs it for your Windows account. Allow several GB of free space for installation and updates.
3. Choose **Finish** and open Raven from Start. Setup leaves your default browser unchanged.

For an offline install, put the matching `Raven-<version>-win64.zip` beside the setup file. Leave it zipped. Both files must come from the [same release](https://github.com/nothoov/Raven/releases). To repair Raven, exit it from the tray and run the current installer again. To remove it, use **Windows Settings → Apps → Installed apps → Raven**. Your browsing profile stays on the PC.

## Listen with the window closed

Play something in a regular window. Close the window and choose **Keep playing**. The mini player controls the audio tab while other eligible tabs sleep. Close the player with **X** to send it to the Windows tray. Click the wing to bring it back, or right-click for playback controls and **Exit**.

<p align="center"><img src="images/keep-playing.png" width="443" alt="Choose whether to keep playing and remember your choice"> &nbsp; <img src="images/player.png" width="361" alt="Raven Player with previous, pause, next and open browser controls"></p>

**Remember my choice** skips the prompt next time. To change your mind, open **Settings → System → When closing Raven while audio is playing**. Keep the music tab open. Closing that tab or choosing Exit stops playback. Private windows and windows sharing a microphone, camera or screen stay out of this mode.

## Make it yours

| Control | What you can do |
| --- | --- |
| **New tab → Customize** | Pick a landscape or a photo on your PC. Set your theme, clock and shortcuts. Opt into resume for supported videos of 10 minutes or more. |
| **Settings → Performance** | Choose when inactive tabs can unload. Balanced waits 15 minutes, Maximum 2 minutes and Moderate 60 minutes. Add sites that should always stay active. |
| **Shield** | See what Raven Guard blocked, pause it for a site or limit third-party cookies. Some sign-ins depend on these cookies. Reload after changing the setting. |
| **Waveform** | Adjust playback gain and five equalizer bands on supported media. The music note opens the mini player. |
| **Queue** | Paste direct file links and start up to five transfers at once. Open Downloads with **Ctrl+J**. |
| **Right-click → Save media with Raven** | Save permitted public videos or supported playlists as MP4 or MP3. The first conversion asks before downloading optional tools. Access restrictions and changing site layouts can limit availability. |

<details>
<summary>See the wallpaper picker, equalizer and Windows installer</summary>

![Choose a wallpaper, shortcuts, clock and video preferences](images/customize.png)
<p align="center"><img src="images/equalizer.png" width="300" alt="Raven audio controls and equalizer"> &nbsp; <img src="images/setup.png" width="494" alt="Raven Setup with an optional desktop shortcut"></p>
</details>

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
