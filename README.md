# T8-VoiceOfDestruction Pro

A plug-in (`.asi`) for **Tekken 8 on PC**. It adds an overlay on top of the game (press **F1**): Steam voice chat, camera sharing, frame data, match history, tournament tools, movesets, and graphics and frame-rate switches. It does not change your game files. Everything new is **OFF** until you switch it on.

> Unofficial fan project. Not affiliated with or endorsed by Bandai Namco. Use it at your own risk.

---

## Download

Go to the **[latest release](https://github.com/ali127889/T8-VoiceOfDestructionPro/releases/latest)**. These are the files in it:

| File | What it is |
|---|---|
| `T8-FrameOfDestructionPro-RESTRICTED_FD-<version>.zip` | **Recommended for online play.** Everything, with frame data that follows the online rule below. The rule is built in. |
| `T8-FrameOfDestructionPro-FULL_FD-<version>.zip` | Everything, with frame data. Online, frame data is used only when the opponent uses it too, as in RESTRICTED_FD. You can untick that after reading a warning window. Please use this option responsibly. |
| `T8-VoiceOfDestructionPro-STANDARD-<version>.zip` | Voice chat, camera, tournament tools, movesets, graphics, engine switches. **Everything except frame data.** Built into the package: nothing can turn frame data on. |
| `T8-Frame_and_VoiceOfDestructionPro-SOURCE-<version>.zip` | The full source code of that build, and the build script. |
| `HOW-TO-INSTALL.txt` | Install steps and the credits. |
| `SHA256SUMS.txt` | Check codes for the zips, so you can verify your download. |

**FD** means frame data. `FULL_FD` and `RESTRICTED_FD` have it; `STANDARD` does not.

`<version>` is the release number, for example `v0.69_291`. The words before it never change.

### Online play: download the RESTRICTED_FD zip

For example: **`T8-FrameOfDestructionPro-RESTRICTED_FD-v0.69_291.zip`**

This is the build to use if you play online. **Frame data only works in an online match when your opponent has frame data on too**: the original T8-FrameOfDestruction mod, or this mod with its frame data switched on. If your opponent has neither, the frame data stays off for you in that match, and a short message on the loading screen tells you. **Offline, frame data works fully, with no limits.** These rules are built into this zip and no setting, settings file or console command can switch them off. Voice chat, camera, tournament tools and the other chapters work online as normal.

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

**Manual:** every package comes with a PDF manual with every chapter explained. The docs panel at the top of UPDATES & DIAGNOSTICS > Diagnostics opens it.

If nothing appears in the game, check that the Visual C++ package is installed and that `dinput8.dll` sits next to the game `.exe`.

---

## What it can do

Each item is a chapter in the list on the left of the overlay. Some chapters need the other players to have this mod too; the hover help in the overlay says which.

- **Voice chat.** Steam voice chat in matches, the Fight Lounge and Player Match custom rooms, with several speakers at once. Volume and mute per player, microphone choice and gain, push-to-talk, noise reduction and filters, effects, and a participant list with Steam pictures and ping. Speaking and microphone indicators above players and at the fighter positions in a match.
- **Text chat.** In-game text chat between players who have the mod.
- **Camera sharing.** A small live camera picture between players who have the mod. The picture size, frame rate and upload limit can be changed.
- **Frame data (TRAINING).** Frame advantage on hit and block as floating numbers, hit rings, the throw-break timeline, and big numbers in the middle of the screen. Only in the RESTRICTED_FD and FULL_FD packages. Online it follows the rule above.
- **Match logs and history.** Records your matches (who, when, result, notes), opponent labels, a searchable list you can export.
- **Tournament overlays.** Score and round tiles, point keys, and a sets log with your picture and the opponent's picture for each set.
- **Movesets.** A moveset selector: pick a moveset for player 1 or player 2, presets, recording, and an optional small label that shows what each side is using. Playing movesets online is experimental and needs this mod on both sides.
- **Graphics editor.** Look changes for the picture: effects, presets, screenshots.
- **Hit and visual effects.** Change the hit effects and the visual effects in a fight.
- **HUD elements.** Hide parts of the game's HUD: life bars, timer, heat, rage, round lights, names, ranks, character icons, wins, the button hints at the bottom and the matchmaking banners. Each part has its own switch, and there are presets.
- **Stage editor.** Change how a stage looks: lights, effects and its settings.
- **Windows.** Browser and other windows shown inside the overlay.
- **FPS, DLSS, FOV and engine.** Frame-rate unlock and limit, smooth motion, camera and field of view (FOV), DLSS and other upscalers, quality, lights, show flags, input delay and the matchmaking fix. Everything is off until you tick it, and "when the game starts" decides what comes back after a restart.
- **Master save.** Save your whole setup under a name, switch setups in one click, import setups from friends.
- **Updates and diagnostics.** An update check against this page, a check of every chapter after a game update, log switches (all off by default), and a diagnostics zip you can send when something is wrong.

---

## Updates

The UPDATES tab can ask this page for the newest release. It reads only the version number (`v0.69`), downloads nothing, and opens the release page in your browser. You download and install the new zip yourself, as described above. A new revision such as `_215` does not trigger the prompt; a new version such as `v0.69` does.

---

## Build it yourself

You need Windows PowerShell 5.1 or newer and Visual Studio or Build Tools with MSVC v143 and the Windows 10/11 SDK.

1. Unzip the source (or clone this repository) into a new folder, not inside the game folder.
2. Double-click `Build.bat`. Every step and every error stays visible in the window.
3. When it finishes, the `artifacts` folder opens. `artifacts\T8-VoiceOfDestructionPro-<version>` holds the packages, the source zip, the documents and the licences.

Optional: copy `build-release.example.psd1` to `build-release.psd1` and set `GameDirectory` to your TEKKEN 8 folder if the build should be installed into the game by itself. `HOW-TO-BUILD.txt` has the details and what to do if a step fails.

---

## Credits and licences

- T8-FrameOfDestruction by nullentrypoint (MIT): https://github.com/nullentrypoint/T8-FrameOfDestruction
- Ultimate ASI Loader by ThirteenAG (MIT): https://github.com/ThirteenAG/Ultimate-ASI-Loader
- TKMovesets2 by Kiloutre: https://github.com/Kiloutre/TKMovesets2
- Polaris TKData Mod Editor by UMIN, Ali, dawc17
- tekken-overlay-rebuild by parsaes80 (GPLv3), a rebuild of TekkenOverlay by KulaGGin
- Dear ImGui by Omar Cornut and contributors (MIT)
- Microsoft Edge WebView2
- TekkenBot: https://github.com/dcep93/TekkenBot
- Universal-Dear-ImGui-Hook: https://github.com/Sh0ckFR/Universal-Dear-ImGui-Hook

The licence texts and a full list of credits (`credits.txt`) are in the `LICENSES` folder and in every zip. All credit to the authors.

---

To support this project: https://ko-fi.com/ali1278
