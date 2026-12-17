<p align="center"><img src="images/raven.png" width="76" alt=""></p>
<h1 align="center">Raven for Windows</h1>

<p align="center">A browser with a floating music player, built-in ad and tracker blocking, and on-device page translation.</p>

<p align="center">
  <strong><a href="https://github.com/nothoov/Raven/releases/download/v1.101.63/Raven-1.101.63-Setup-x64.exe">Download Raven 1.101.63 for Windows x64</a></strong> ·
  <a href="#install">Installation</a> ·
  <a href="https://github.com/nothoov/Raven/releases">Releases</a> ·
  <a href="https://discord.gg/89YeTh3zgB">Discord</a>
</p>

![Raven 1.101.63 with the Gaming background, browser toolbar, search box and shortcuts](images/home.png)

## Keep listening while you work

Press **Ctrl+Shift+M** to open **Raven Player** or bring it back to the front. Each profile has one player. **Recently Closed** lists the pages you closed and omits player windows. You can pause, skip tracks on supported playlists, repeat a song or change the volume without switching tabs.

When you close the browser window, choose **Keep playing**. Raven keeps the music tab open in the background. Close the player to send it to the Windows notification area, then click the Raven icon to bring it back. If the browser window is still open, closing the player leaves playback on the page.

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
- **Adjust the sound.** Click the waveform in the toolbar to open Raven Audio. The five-band equalizer starts off. Turn it on to try a preset or tune each band.
- **Save media.** Choose MP3 or FLAC for audio, or MP4 for video, in Raven Audio or the **Save media** menu. Use this for supported media you have permission to download. Converting a compressed stream to FLAC preserves the decoded sound without restoring lost detail.

## Control what each site can do

Click **Guard** beside the address bar to see what Raven blocked and adjust protections for the current site. In **Settings → Guard**, choose defaults for ads, trackers, cookies, scripts and HTTPS upgrades.

![Raven Guard settings with tracking protection, HTTPS upgrades and cookie controls](images/guard.png)

## Make Raven yours

Use the arrows in the lower-right corner of a new tab to change the background. Choose **Add** to keep a favorite site beside the search box.

| Dusk | Ember |
| --- | --- |
| ![Raven Home with a moonlit mountain landscape](images/dusk.png) | ![Raven Home with the warm sunset colors of Ember](images/ember.png) |

- **Translate pages.** Raven can offer to translate a page when it detects another language. Choose a target language or open **Translate page** in the toolbar. Once the language packs download, translation runs on your device. You can switch back to the original text.
- **Bring your bookmarks and history.** Open `raven://settings/importData` and choose a browser profile. Available items vary by browser. You’ll need to sign in to websites again.
- **Back up your profile.** In **Settings → Profile backup**, export bookmarks, folders and supported settings to a JSON file. Import it on another Raven installation. Keep the file private because it’s unencrypted. Passwords, cookies and signed-in sessions stay out of the backup.
- **Manage inactive tabs.** In **Settings → System**, choose how soon Memory Saver puts idle tabs to sleep and which sites should always stay active.

## Install

Run [Raven-1.101.63-Setup-x64.exe](https://github.com/nothoov/Raven/releases/download/v1.101.63/Raven-1.101.63-Setup-x64.exe). On a fresh install, choose a folder on a local fixed drive or keep the default. Setup shows the full destination and opens Raven when installation finishes.

If Raven is already installed, close its windows and exit any player in the notification area before choosing **Reinstall and open Raven**. Setup keeps your existing folder, bookmarks, passwords and settings. To move Raven, uninstall it with the browsing data box unchecked, then run Setup again and choose the new location.

The Windows installer is unsigned. Windows may show an unknown publisher warning.

## Updates

When you open the first regular window after starting Raven, it checks [GitHub Releases](https://github.com/nothoov/Raven/releases) once. If there’s a newer version, choose **Download** to get the installer or **Skip** to dismiss that version. A skipped update stays available under **Settings → About Raven**. You decide when to run the installer.

If you installed an earlier copy of 1.101.63, run the [latest Setup](https://github.com/nothoov/Raven/releases/tag/v1.101.63) once. The startup check looks for a higher version number, so it skips replacements with the same number.

## Uninstall

Run Setup again and choose **Uninstall Raven**, or open **Settings → Apps → Installed apps → Raven → Uninstall** in Windows. Leave the browsing data box unchecked to keep your profile.

## Support and licensing

Contact [Raven Support on Discord](https://discord.gg/89YeTh3zgB) and include the version shown in **Settings → About Raven**.

The [MPL-covered source for this release](https://github.com/nothoov/Raven/tree/mpl-1.101.63) is available at no charge under the [Mozilla Public License 2.0](https://www.mozilla.org/MPL/2.0/). [Source for the first 1.101.63 build](https://github.com/nothoov/Raven/tree/bc57652e606236e74cce9cf39a36b55b2ca293da) is also available. For other copies of 1.101.63, use the [source history](https://github.com/nothoov/Raven/commits/mpl-1.101.63/). Each source README lists the matching Setup checksum. You can also request the covered source on Discord.
