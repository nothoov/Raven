<p align="center"><img src="images/raven.png" width="76" alt=""></p>
<h1 align="center">Raven for Windows</h1>

<p align="center">
  <a href="https://github.com/nothoov/Raven/releases/tag/v1.101.67"><img src="https://img.shields.io/badge/Latest%20Stable-1.101.67-7256C9?style=flat&amp;labelColor=232239" alt="Latest Stable — 1.101.67"></a>
</p>

<p align="center">A browser with a floating music player, built-in ad and tracker blocking, and on-device page translation.</p>

<p align="center">
  <strong><a href="https://github.com/nothoov/Raven/releases/download/v1.101.67/Raven-1.101.67-Setup-x64.exe">Download Raven 1.101.67 for Windows x64</a></strong> ·
  <a href="#install">Installation</a> ·
  <a href="https://github.com/nothoov/Raven/releases">Releases</a> ·
  <a href="https://discord.gg/89YeTh3zgB">Discord</a>
</p>

![Raven Home with the Gaming background, browser toolbar, search box and shortcuts](images/home.png)

## Customize your window

Right-click an empty spot on the tab strip and select **Menu Bar** to show File, Edit, View, History, Bookmarks, Profiles, Tools and Help above your tabs. The menu bar is off by default. To hide it again, choose **View → Menu Bar**.

In **Settings → Appearance**, turn on **OLED black** while using Dark mode to give the toolbar, Settings and Home a black background. Turning it off brings your wallpaper back.

![Raven in OLED black mode with the menu bar above the tabs and the bookmarks toolbar below the address bar](images/oled.png)

## Keep bookmarks in view

Starting in 1.101.64, Raven shows the bookmarks bar below the address bar on every page when it has bookmarks. If you chose to hide the bar or show it only on new tabs, Raven keeps that choice.

- Right-click the tab strip and open **Bookmarks Toolbar** to show bookmarks on every page, on new tabs only, or never.
- Press **Ctrl+Shift+B** to show or hide the bar.
- Press **Ctrl+Shift+O** to open Bookmarks. Move any links or folders you want on the toolbar into **Bookmarks bar**.

## Keep listening while you work

Press **Ctrl+Shift+M** to open **Raven Player** or bring it back to the front. Each profile has one player. **Recently Closed** lists the pages you closed and omits player windows. You can pause, skip tracks on supported playlists, repeat a song or change the volume without switching tabs.

When you close the browser window, choose **Keep playing**. Raven keeps the music tab open in the background. Close the player to send it to the Windows notification area, then click the Raven icon to bring it back. If the browser window is still open, closing the player leaves playback on the page.

Widevine is enabled by default on Windows for services that use protected playback. You can turn it off in **Settings → Extensions**. Raven keeps an existing choice to leave it off.

<table>
  <tr>
    <th width="50%">Raven Player and Tab Search</th>
    <th width="50%">Raven Audio</th>
  </tr>
  <tr>
    <td align="center" valign="top">
      <img src="images/player.png" alt="Floating player with shuffle, playback, repeat and volume controls"><br><br>
      <img src="images/tabs.png" alt="Tab Search with separate lists for playing media, open tabs and recently closed pages">
    </td>
    <td align="center" valign="top">
      <img src="images/audio.png" alt="Raven Audio with the five-band equalizer set to the Bass preset and download options below">
    </td>
  </tr>
</table>

- **Find the tab playing audio.** Press **Ctrl+Shift+A** to see playing media above your other tabs and recently closed pages.
- **Adjust the sound.** Click the waveform in the toolbar to open Raven Audio. The five-band equalizer starts off. Turn it on to try a preset or tune each band. Turning it off preserves your custom settings.
- **Save media.** Choose MP3 or FLAC for audio, or MP4 for video, in Raven Audio or the **Save media** menu. Use this for supported media you have permission to download. Converting a compressed stream to FLAC preserves the decoded sound without restoring lost detail.

## Control what each site can do

Click **Guard** beside the address bar to see what Raven blocked and adjust protections for the current site. In **Settings → Guard**, choose defaults for ads, trackers, cookies, scripts and HTTPS upgrades.

On supported sites, Raven can dismiss a stuck cookie banner once the site records your choice. You still decide whether to accept or decline cookies.

![Raven Guard settings with tracking protection, HTTPS upgrades and cookie controls](images/guard.png)

## Make Raven yours

Use the arrows in the lower-right corner of a new tab to change the background. Choose **Add** to keep a favorite site beside the search box.

| Dusk | Ember |
| --- | --- |
| ![Raven Home with a moonlit mountain landscape](images/dusk.png) | ![Raven Home with the warm sunset colors of Ember](images/ember.png) |

- **Translate pages.** Raven can offer to translate a page when it detects another language. Choose a target language or open **Translate page** in the toolbar. Once the language packs download, translation runs on your device. Switch back to the original text at any time or remove language packs you no longer use.
- **Bring your bookmarks and history.** Open `raven://settings/importData` and choose a browser profile. Available items vary by browser. You’ll need to sign in to websites again.
- **Back up your profile.** In **Settings → Profile backup**, export bookmarks, folders, Home shortcuts, translation choices and other supported settings to a JSON file. Before restoring, review the changes and check for duplicate bookmarks. Keep the file private because it’s unencrypted. Passwords, cookies and signed-in sessions stay out of the backup.
- **Manage inactive tabs.** In **Settings → System**, choose how soon Memory Saver puts idle tabs to sleep and which sites should always stay active.

## Install

Run [Raven-1.101.67-Setup-x64.exe](https://github.com/nothoov/Raven/releases/download/v1.101.67/Raven-1.101.67-Setup-x64.exe) on Windows x64. On a fresh install, choose **Browse** to pick a folder on a local fixed drive or keep the default. Setup shows the full destination and opens Raven when it finishes.

To change the installation folder later, uninstall Raven with the browsing data box unchecked, then run Setup again and choose a new folder.

Windows may list the installer’s publisher as unknown. Raven verifies its own update signature separately.

## Updates

- **Raven 1.101.65 or later** checks for updates at startup. A standard per-user installation downloads and verifies the update in the background. Choose **Restart now** when prompted or finish the update the next time you open Raven. You can skip an update and resume it from **Settings → About Raven**.
- **Raven 1.101.64** updates to 1.101.65 first. Restart Raven to finish that update, then let it check again.
- **Raven 1.101.63 and portable copies** need a manual update. Close Raven and exit Raven Player in the Windows notification area before running [Setup](#install).

Starting with 1.101.67, Raven retries failed update checks when you reconnect. You can also select **Check again** in **Settings → About Raven**.

GitHub’s **Latest** badge stays on 1.101.65 for the older updater. The download button at the top of this page links directly to the newest version.

## Uninstall

Run Setup again and choose **Uninstall Raven**, or open **Settings → Apps → Installed apps → Raven → Uninstall** in Windows. Leave the browsing data box unchecked to keep your profile.

## Support and licensing

Contact [Raven Support on Discord](https://discord.gg/89YeTh3zgB) and include the version shown in **Settings → About Raven**.

Find the source covered by the [Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/) for [Raven 1.101.67](https://github.com/nothoov/Raven/tree/mpl-1.101.67), [Raven 1.101.66](https://github.com/nothoov/Raven/tree/mpl-1.101.66), [Raven 1.101.65](https://github.com/nothoov/Raven/tree/mpl-1.101.65), [Raven 1.101.64](https://github.com/nothoov/Raven/tree/mpl-1.101.64), and [Raven 1.101.63](https://github.com/nothoov/Raven/tree/mpl-1.101.63). For earlier copies of 1.101.63, see the [first build](https://github.com/nothoov/Raven/tree/bc57652e606236e74cce9cf39a36b55b2ca293da) or [source history](https://github.com/nothoov/Raven/commits/mpl-1.101.63/). Each source README lists the matching installer checksum. You can also request the covered source on Discord.
