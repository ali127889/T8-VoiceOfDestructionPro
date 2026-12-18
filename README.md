# T8-VoiceOfDestruction Pro

A plug-in (`.asi`) for **Tekken 8 on PC**. It adds an overlay on top of the game (press **F1**): Steam voice chat, camera sharing, frame data, match history, tournament tools, movesets, graphics and frame-rate switches, and a research lab. It does not change your game files. Everything new is **OFF** until you switch it on.

> Unofficial fan project. Not affiliated with or endorsed by Bandai Namco. Use it at your own risk.

---

## Download

Go to the **[latest release](https://github.com/ali127889/T8-VoiceOfDestructionPro/releases/latest)**. These are the files in it:

| File | What it is |
|---|---|
| `T8-FrameOfDestruction-<version>-restricted_online_use-build.zip` | **Recommended for online play.** Everything, with frame data that follows the online rule below. |
| `T8-FrameOfDestruction-<version>-offline_frames_only-build.zip` | Frame data and the research lab work **offline only**, in every online match, whether or not your opponent has the mod. This is built into the package: no setting, file or command can change it. Everything else works online as normal. |
| `T8-VoiceOfDestructionPro-<version>-no_frames-build.zip` | Voice chat, camera, tournament tools, movesets, graphics, engine switches. **No frame data at all.** Built into the package: nothing can turn it on. |
| `T8-Frame_and_VoiceOfDestructionPro-<version>-source.zip` | The full source code of that build, and the build script. |
| `HOW-TO-INSTALL.txt` | Install steps and the credits. |
| `SHA256SUMS.txt` | Check codes for the zips, so you can verify your download. |

`<version>` is the release number, for example `v0.68_222`. The ending of each file name never changes.

### Online play: download the restricted_online_use zip

For example: **`T8-FrameOfDestruction-v0.68_222-restricted_online_use-build.zip`**

This is the build to use if you play online. **Frame data only works in an online match when your opponent has frame data on too**: the original T8-FrameOfDestruction mod, or this mod with its frame data switched on. If your opponent has neither, the frame data stays off for you in that match, and a short message on the loading screen tells you. **Offline, frame data works fully, with no limits.** These rules are built into this zip and no setting, settings file or console command can switch them off. Voice chat, camera, tournament tools and the other chapters work online as normal. The research lab works offline only.

---

## Install

1. Install the [Visual C++ Redistributable (x64)](https://aka.ms/vc14/vc_redist.x64.exe) once.
2. Close the game.
3. Open the zip and copy **everything** in it into the folder that holds `Polaris-Win64-Shipping.exe`. For Steam this is usually
   `C:\Program Files (x86)\Steam\steamapps\common\TEKKEN 8\Polaris\Binaries\Win64\`
   Keep the folder structure. `dinput8.dll` and the `plugins` folder must end up next to `Polaris-Win64-Shipping.exe`.
4. Start the game normally. The plug-in loads by itself.
5. Press **F1** in the game to open the overlay. If F1 is used for something else, change the menu key in **VOICE, TEXT, CAMERA** (Voice tab, "Change menu key").

**Updating:** close the game and copy the new files over the old ones (overwrite). Your settings are kept in your settings folder, not in the zip, so they stay.

**Manual:** every package comes with a PDF manual with every chapter explained. The docs panel at the top of RESEARCH LAB and of UPDATES & DIAGNOSTICS > Diagnostics opens it.

If nothing appears in the game, check that the Visual C++ package is installed and that `dinput8.dll` sits next to the game `.exe`.

---

## What it can do

Each item is a chapter in the list on the left of the overlay. Some chapters need the other players to have this mod too; the hover help in the overlay says which.

- **Voice chat.** Steam voice chat in matches, the Fight Lounge and Player Match custom rooms, with several speakers at once. Volume and mute per player, microphone choice and gain, push-to-talk, noise reduction and filters, effects, and a participant list with Steam pictures and ping. Speaking and microphone indicators above players and at the fighter positions in a match.
- **Text chat.** In-game text chat between players who have the mod.
- **Camera sharing.** A small live camera picture between players who have the mod. The picture size, frame rate and upload limit can be changed.
- **Frame data (TRAINING).** Frame advantage on hit and block as floating numbers, hit rings, the throw-break timeline, and big numbers in the middle of the screen. Not in the no_frames package. Online it follows the rule above.
- **Matches and history.** Records your matches (who, when, result, notes), opponent labels, a searchable list you can export.
- **Tournament tools.** Score and round tiles, point keys, and a sets log with your picture and the opponent's picture for each set.
- **Movesets.** A moveset selector: pick a moveset for player 1 or player 2, presets, recording, and an optional small label that shows what each side is using. Playing movesets online is experimental and needs this mod on both sides.
- **Graphics.** Look changes for the picture: effects, presets, screenshots.
- **Windows.** Browser and other windows shown inside the overlay.
- **FPS and engine.** Frame-rate unlock and limit, smooth motion, camera and field of view, quality and upscaler, lights, show flags, input delay and the matchmaking fix. Everything is off until you tick it, and "when the game starts" decides what comes back after a restart.
- **Research lab.** Finds values in the game's memory step by step (a number on screen, an on/off state, a counter), with a watch list and a result file. For modders and researchers. It works offline only in the two restricted packages.
- **Master save.** Save your whole setup under a name, switch setups in one click, import setups from friends.
- **Updates and diagnostics.** An update check against this page, a check of every chapter after a game update, log switches (all off by default), and a diagnostics zip you can send when something is wrong.

---

## Updates

The UPDATES tab can ask this page for the newest release. It reads only the version number (`v0.68`), downloads nothing, and opens the release page in your browser. You download and install the new zip yourself, as described above. A new revision such as `_215` does not trigger the prompt; a new version such as `v0.69` does.

---

## Build it yourself

You need Windows PowerShell 5.1 or newer and Visual Studio or Build Tools with MSVC v143 and the Windows 10/11 SDK.

1. Unzip the source (or clone this repository) into a new folder, not inside the game folder.
2. Double-click `Build.bat`. Every step and every error stays visible in the window.
3. When it finishes, the `artifacts` folder opens. `artifacts\public\T8-VoiceOfDestructionPro-<version>` holds the three packages, the source zip, the documents and the licences.

Optional: copy `build-release.example.psd1` to `build-release.psd1` and set `GameDirectory` to your TEKKEN 8 folder if the build should be installed into the game by itself. `HOW-TO-BUILD.txt` has the details and what to do if a step fails.

---

## Credits and licences

- Built on **T8-FrameOfDestruction** by nullentrypoint (MIT): https://github.com/nullentrypoint/T8-FrameOfDestruction
- Ultimate ASI Loader by ThirteenAG (MIT): https://github.com/ThirteenAG/Ultimate-ASI-Loader
- Moveset engine: TKMovesets2 by Kiloutre, included with permission: https://github.com/Kiloutre/TKMovesets2
- The moveset reading and live-swap method comes from the public Polaris TKData Mod Editor (UMIN, Ali, dawc17), used with permission.
- The FPS and engine part is derived from the open-source "tekken-overlay-rebuild" (GPLv3) by parsaes80, itself a rebuild of TekkenOverlay by KulaGGin. Used with permission. The GPLv3 text applies to the files in `dll/Engine`.
- Dear ImGui by Omar Cornut and contributors (MIT). Browser windows use Microsoft Edge WebView2.
- Frame data idea and the first overlay: [TekkenBot](https://github.com/dcep93/TekkenBot); ImGui hook: [Universal-Dear-ImGui-Hook](https://github.com/Sh0ckFR/Universal-Dear-ImGui-Hook).

The licence texts are in the `LICENSES` folder and in every zip. All credit to the authors.
