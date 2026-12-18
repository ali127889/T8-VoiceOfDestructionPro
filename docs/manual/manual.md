# {{PRODUCT}} - Manual

Build {{BUILD}}

This is the manual for the mod. It explains every chapter, how to use the RESEARCH LAB, how to switch on the logs, how to make and send the diagnostics zip, and how to get a new build. It is not an update log: what changed in each build is in UPDATE-LOG.txt. How to install is in HOW-TO-INSTALL.txt.

The manual is part of every build and every source zip, and it is kept up to date with the mod. It lives in the **docs folder**: by default a folder called `docs` inside your settings folder (nothing to choose, no window opens). The panel "MANUAL, TEXT FILES AND CLAUDE MESSAGES" at the top of RESEARCH LAB and at the top of UPDATES & DIAGNOSTICS > Diagnostics shows the folder and lists the manual PDF, HOW-TO-INSTALL.txt, UPDATE-LOG.txt and the two Claude start messages (as text files, ready to open, select all, copy and paste). Each file has an Open button. "Open the folder" shows them in Windows Explorer, "Change folder..." picks another folder (remembered), "Use the default folder" goes back, and "Copy the folder's path" copies the path. The folder is filled again by itself after every update of the mod (once per game start), so the files always match your build. If the manual is not found, press "Find the manual file..." and choose the PDF from the zip once.

**Contents**

1. What this mod is
2. Install and first start
3. Using the overlay
4. The chapters, one by one
5. RESEARCH LAB, step by step
6. Logs: what they are and how to switch them on
7. The diagnostics zip: make it and send it
8. Getting a new build and building it yourself
9. Using Claude with this mod (messages to paste)
10. The files that come with the mod

# 1. What this mod is

A plug-in (an .asi file) for Tekken 8 on PC. It adds an overlay on top of the game. You open and close the overlay with a key (F1 by default). It does not change your game files. Its features are grouped in "chapters" in the list on the left of the overlay.

Everything new is OFF until you switch it on, unless its hover help says otherwise. Switching a feature off puts the game back as it normally is.

## The packages

| Package (name in the zip) | Frame data online | Research Lab online |
|---|---|---|
| voice (T8-VoiceOfDestructionPro) | No frame data at all, fixed: built into this package, nothing can turn it on. Voice chat, text chat and the other chapters work online as normal. | Your choice (default: paused online) |
<!--PKG_FULL-->| full_unrestricted | Yes. The tickbox "Only use frame data online when my opponent uses it too" is ON by default and you can turn it off. | Your choice (default: paused online) |<!--/PKG_FULL-->
| offline_frames_only | Held back in every online match, whether or not the opponent has the mod. Frame data and the other combat hints work offline only. Fixed: built into this package, no menu setting, settings file, text file or console command can change it. Voice, text chat and the other chapters work online as normal. | Offline only, fixed |
| restricted_online_use | Online, frame data only works when your opponent uses it too (the original mod or this mod). Offline it works fully, with no limits. Fixed, no setting can change it. | Offline only, fixed |

Which package you have is shown in Diagnostics ("Mode" line) and in the messages the Claude buttons copy. The voice, offline_frames_only and restricted_online_use packages are built differently on purpose: each has its rule compiled in, and nothing in the menu, the settings file, a text file or the console can switch it off.

## This (Pro) build and the original mod

This mod is the Pro build. It works on its own and also next to players who have the original mod, but some things need the Pro build on both sides:

- Voice chat and text chat features of this build are for players who have it. The original voice mod is recognised, but its settings cannot be read.
<!--FRAME-->- When a match loads, the two mods tell each other (a few bytes, nothing else) whether frame data is on. An opponent with the original mod counts as "using frame data". An opponent with this Pro build counts as using it only when their frame data is switched on, or when they allow it. A Pro build without frame data (the voice package) counts as "not using it". The loading screen and the "Opponent found" screen show what applies.
<!--PKG_ALLOW-->- "Allow my opponent..." and the short messages about it need the Pro build on both sides. The original mod cannot read them.<!--/PKG_ALLOW-->
<!--/FRAME-->- The Research Lab, the movesets chapter, engine switches, the diagnostics zip and the docs folder exist only in the Pro build.



# 2. Install and first start

1. Install the Microsoft Visual C++ Redistributable (x64) once: https://aka.ms/vc14/vc_redist.x64.exe
2. Close the game.
3. Open the zip and copy everything in it into the folder that contains Polaris-Win64-Shipping.exe. For Steam that is usually C:\Program Files (x86)\Steam\steamapps\common\TEKKEN 8\Polaris\Binaries\Win64\ . Keep the folder structure. dinput8.dll and the "plugins" folder must end up next to Polaris-Win64-Shipping.exe.
4. Start the game normally. The plug-in loads by itself.
5. Press F1 in the game to open the overlay. If F1 is used for something else, change the menu key in VOICE, TEXT, CAMERA (Voice tab, "Change menu key").

When a new build arrives, close the game and copy the new files over the old ones (overwrite). Your settings are kept in your settings folder, not in the zip, so they stay.

If nothing appears in the game: check that the Visual C++ package is installed, check that dinput8.dll sits next to the game .exe, and look for t8_blackbox_log.txt or any .log file in your settings folder (see sections 6 and 7).

# 3. Using the overlay

**Opening and closing:** the menu key (F1 by default).

**Chapters:** the list is on the left. Click one to open its page. Chapters with tabs show the tabs along the top of the page.

**Hover help:** point at any option and wait a moment. The text says what it does, what the default is and whether it matters online.

**Defaults and Reset:** new options start OFF or at a safe value. Most sections have a Reset button that puts only that section back to its default. For everything at once, MASTER SAVE and UPDATES & DIAGNOSTICS > Diagnostics have "Reset settings to defaults (choose what)": tick the groups (hotkeys, logs, look, voice, camera, graphics, movesets, matches, tournament, Training / frame data and more), press the button, and "Undo last reset" brings your settings back.

**Hotkeys (the "Assign" buttons)**

1. Click Assign. The button changes to "press a key".
2. Press the key. To include Ctrl, Alt or Shift, HOLD them first and then press the key, for example Ctrl + F7 or Ctrl + Alt + F8.
3. Esc cancels. Backspace clears the key.
4. If the key is already used by another action, a window asks what to do.

Keys that are not assigned do nothing.

**Previews:** many boxes that appear in the game (prompts, icons, numbers) have a Preview button (usually 10 seconds) and a "Keep the preview on" tickbox. A preview that is kept on disappears by itself when a real match starts, so it never stays in the way.

**Saving:** changes are saved by themselves. MASTER SAVE keeps named setups you can switch between and share.

If a setting looks wrong, use its Reset button first, then the chapter's Reset, and only then ask for help.

# 4. The chapters, one by one

The names below are the buttons in the list on the left of the overlay.

<!--FRAME-->
## TRAINING

Numbers and rings that help you study the game: how many frames a move is plus or minus on hit and on block, the throw-break timeline, and the big numbers in the middle of the screen. (This chapter used to be called FRAME DATA.)

- **Frame data ON (master switch):** turns all of it on or off.
<!--PKG_FULL-->- **Only use frame data online when my opponent uses it too:** at the top of the chapter. Online, frame data is only used when the opponent has frame data switched on too. It is checked on the loading screen and at a rematch, never in the middle of a match. An opponent with the original mod counts as using it. Not shown in the two restricted packages (in restricted_online_use it is fixed on).
<!--/PKG_FULL-->
<!--PKG_ALLOW-->- **Allow my opponent to use frame data and training help, even when mine is off** (not in the voice package and not in offline_frames_only): OFF by default and separate from the master switch. Use it when you want these numbers off for yourself but do not mind your opponent having them. Your own frame data stays off; your opponent is told they may use theirs, so a version that needs the other player to have frame data (the restricted_online_use package) lets them. Both of you see a short message on the loading screen and on the "Opponent found" screen (with previews). It is read on the loading screen and at a rematch, never in the middle of a match, and both of you need this build or newer.
<!--/PKG_ALLOW-->
- **HOTKEYS:** one key each for frame data on/off, the big middle numbers on/off, the middle detail list on/off<!--PKG_ALLOW--> and "allow my opponent training help" on/off<!--/PKG_ALLOW-->. Ctrl, Alt and Shift can be part of a key. None is assigned by default.
- **The look:** presets or your own for the flying numbers; the big numbers in the middle (position, size, colours, how long they stay, whether they carry over from the last match); the list of the latest moves; the throw break timeline; the frame advantage colours; the hit rings.
- **ONLINE: OPPONENT CHECK:** a short message on the loading screen (and on the "Opponent found" screen before you accept) that says whether the opponent has frame data on. It has Preview buttons.
- **FRAME DATA LOG:** our own log file t8framedata.log for this chapter.
<!--/FRAME-->

## CONSOLE

The mod's own message list (not the game's ~ console). Reader problems, address problems and answers to its commands show here. "Console on" keeps it collecting. "Save the CONSOLE text to our own log file" writes t8console.log.

## VOICE, TEXT, CAMERA

Tabs: Voice, Effects & Text, Latency & Diagnostics, Extras, Camera, Network. Steam voice chat in matches and lounges (volume, mute, microphone, push-to-talk, noise reduction and filters, effects), text chat, the opponent check on the "Opponent found" screen, live camera sharing between players who have this mod, and network settings. Pro features only work with players who have the Pro build too.

## MATCHES & HISTORY

Records your matches (who, when, result, notes), opponent labels, and a list you can search and export.

## TOURNAMENT & TOOLS

Score and round tiles, point keys and tournament helpers.

The Sets log tab has two picture columns: **You** (your own Steam picture) and **Opponent** (their Steam picture). Online sets remember both; older sets are matched by name and never show your own picture as the opponent. Right-click a set: "Me (the left picture)" has the commands for you (use my name as player 1, copy my name, Steam ID or profile link, open my Steam profile), and the rest is for the opponent:  edit, move between the Online and Offline lists, show only that opponent's sets, use them as player 2, all the PEOPLE list commands (friend, note, blocks, copy IDs, open the Steam profile, Matches & History) and the tournament commands. The picture is hidden in streamer mode.

## GRAPHICS

Look changes for the picture (effects, presets, screenshots). It has its own logs for testing.

## WINDOWS

Browser and other windows shown inside the overlay.

## MOVESETS

The moveset selector: pick a moveset, apply it to Player 1 or Player 2, presets, recording, and what happens online. The moveset engine is bundled in the zip. It writes t8moveset.log when its log is on.

At the top of the offline section and of the Online practice tab is the **match label**: "Show a small label in the match: what each side is using" (OFF by default), its "Label size" slider (default 170%, with a Reset size button) and "Show characters as a number only (hide the names)" (OFF by default). It is one setting for both places.

## RESEARCH LAB

For finding things in the game's memory. See section 5.

## FPS & ENGINE

Switches that change the game itself: frame rate unlock and limit, smooth motion, camera / field of view, quality and upscaler, lights, show flags, tweaks, input delay and the matchmaking fix. Everything is OFF until you tick it.

"When the game starts" decides what comes back after a restart:

- Start with everything OFF (default)
- Bring back everything as I left it (done quietly, nothing to open or confirm)
- Bring back only frame rate and smooth motion

Some switches can cause problems online: the hover help says which. Settings are saved as x_gfx_en_* lines in your settings file.

## MASTER SAVE

Save your whole setup under a name, switch setups in one click, import setups from friends.

## UPDATES & DIAGNOSTICS

The Updates tab and the Diagnostics tab. The Diagnostics tab holds the two log drop-downs, the docs panel (open this manual, the text files and the Claude messages, open or change the docs folder, copy the Claude messages), the log list and the diagnostics zip (sections 6 and 7).


**UPDATE CHECK (Diagnostics tab, a closed section: click its title to open it).** After a Tekken 8 update some of the places the mod reads can move. This section lists every chapter that depends on the game version (VOICE, MATCHES, TOURNAMENT, MOVESET SELECTOR, RESEARCH LAB, FPS & ENGINE, and the mod itself) and says for each one: fine (green), needs attention (amber !) or not checked yet (grey). "Show" opens what is wrong, where it is and what to press. "Check everything now" runs the checks again (the Research Lab's offset check, the moveset engine's comparison with the game, the address list, the online player list, and once whether a newer mod version exists; nothing is downloaded). "Fix what can be fixed" starts the safe fixes: the moveset engine finds its addresses again, saved watch rows are moved, the online player list is searched for, old addresses are allowed (read-only, checked) and the engine functions are searched again. It never writes to the game and never rebuilds your movesets (that has its own button in MOVESETS > Get movesets). The tickbox "Also check by itself 25 seconds after the game starts" is OFF by default and needs no network. The amber ! on a chapter button and the banner at the top of a chapter work by themselves all the time; UPDATES & DIAGNOSTICS shows the total.

**FPS & ENGINE, "Search again":** next to the Status line. It searches the game for the engine part's functions once more (reads only, low priority). Whatever it finds is used after the next game start. If a game update really changed that code, a newer mod version is needed; no search can invent it.

# 5. RESEARCH LAB, step by step

**What it is:** a set of tools to find and understand values in the running game (for example "is the fighter crouching", "the heat timer", "the round number"). It only READS the game's memory. It never writes unless you press a Write button on a Watch list row yourself. It does nothing until you allow it and it never runs in the background.

<!--FRAME-->
**Online:** in the packages offline_frames_only and restricted_online_use the lab only works offline. In an online match it pauses by itself (nothing is read, recorded or written) and continues when you are offline again. There is no online choice in those packages; a yellow line says so.
<!--/FRAME-->

## A. Open it

1. Press F1 to open the overlay.
2. Click RESEARCH LAB in the list on the left.
3. At the top, the docs panel lists this manual and the other files (an Open button for each). Below it, the check that the game's addresses still fit. Leave it as it is (default every 10 seconds).
4. Tick "Allow the lab to read the game's memory". Until this is ticked only the explanation shows.
5. Below the tickbox, two drop-downs:
    - "In online matches the lab is": Off (default), Light, Full. (Not shown in the packages where the lab is offline only.) Use the lab OFFLINE (training mode, a practice fight) unless you know why you need otherwise.
    - "Switch the lab off by itself": when the game is closed (default), when the fight ends, after 10 minutes, or never.

## B. The tabs

| Tab | What it does |
|---|---|
| Guide | A live view of what the mod already reads from both fighters, ready-made recipes (heat, rage, health, round number, timer ...) and "Find anything" for your own idea. |
| Value search | Finds an address by narrowing: search, do something in the game, narrow, repeat. |
| Watch list | A table of addresses you follow. Each row shows its live value, can be recorded, and has a note. |
| Pointer finder | Finds a stable path to an address that moves. |
| Structure view | Shows the numbers around an address. |
| Known addresses | The mod's address file (memory_address.ini): view, edit with backups, undo, import a new file. |
| Game program | Information about the game's program in memory. |
| Pattern & text search | Searches for a byte pattern or a piece of text. |
| Files & report | Writes the full report (t8lab_report.txt) and scans the game folder. |

## C. Find a value you can see on screen (for example the round number)

1. Go into training mode or a practice fight (offline).
2. In RESEARCH LAB open the Guide tab, then "3. Find anything (your own)".
3. Type a name, for example "rounds won".
4. "What is it like?": choose "A number I can read on the screen".
5. "Where to look": "The program's data (round, timer, menus)".
6. Type the number you see now in "number now".
7. Press "Start (first search)".
8. Change the number in the game, type the new number and press "It is exactly". Repeat until the status says 40 or fewer are left.
9. Press "Add these to the Watch list".
10. Open the Watch list tab: your rows are there with your name.

## D. Find an on/off state (crouching, a stance, heat active)

1. Offline fight. Guide tab, "3. Find anything".
2. "What is it like?": choose "On / off (a state ...)". "Where to look": "The fighters' data (best for anything about a fighter)".
3. Make sure it is OFF in the game. Press "Start (first search)".
4. Turn it ON in the game. Press "It changed".
5. Turn it OFF. Press "It changed".
6. Wait a moment, doing nothing. Press "Did not change".
7. Repeat steps 4 to 6 until 40 or fewer are left, then press "Add these to the Watch list".

## E. Find a counter (a timer or gauge going up or down)

1. Press Start while it holds a value.
2. When it goes up press "Went up". When it goes down press "Went down". While it holds still press "Did not change". Repeat.

You can also narrow with keys without leaving the game: in the Guide tab, under "In-game narrow keys", Assign keys for "it changed", "did not change", "went up" and "went down". They are unassigned by default.

## F. See which address really moves with your action (Watch list)

1. Watch list tab: press "Start recording".
2. Do the thing in the game. Press the Mark button (or its key) at the moment it happens. You can type what happened first.
3. Press "Stop recording".
4. The recording goes into t8lab.log / t8lab_watch.log in your settings folder. These files go into the diagnostics zip (section 7).
5. A row has: Write / Restore (changes the value yourself, only if you press it), Hold, Show (draws the value on the game screen), Use (part of the set written by the two keys), a Key button and Delete.

## G. Before you send the results

1. Files & report tab: press "Write the full report (t8lab_report.txt)".
2. Make the diagnostics zip (section 7). It includes the lab files.
3. Write down what you did, step by step, in your message (section 9 has a ready message).

**Keep in mind**

- A search that ends with 0 results usually means the wrong value type: try another (4 bytes, 1 byte, float).
- Do not search while the game is loading.
- Addresses can move after a game update. Rows found on an older game version are shown in amber until you confirm them.

# 6. Logs: what they are and how to switch them on

Logs are plain text files the mod writes next to your settings. A log only contains something when it is switched ON. They are OFF by default because the heavy ones write a lot.

Where: your settings folder (the Diagnostics tab has "Open the settings folder").

**How to switch them on, easiest first**

1. UPDATES & DIAGNOSTICS > Diagnostics tab. At the very top, the first drop-down "Switch logs on when the game starts" has: None (default), Light and medium logs, or Every log. Choosing one switches those logs on right away and again every time the game starts.
2. The log list ("Logs: what is running", same tab): each log with a tickbox, what it records and how heavy it is.
3. Inside the chapters: most chapters have their own log box.
4. The log icon next to the menu key opens the quick log list.

**The logs (names as in the list)**

Matches log, Results research log, Tournament log, Moveset selector log, Graphics effects log, Graphics frames log, Graphics setup log, Text chat saving log, Camera log, Network log, Audio state log, Voice debug log, Mouse and controller log, Slow steps log, Browser windows log, Engine & FPS log, Console log<!--FRAME-->, Frame data log<!--/FRAME-->, Research lab logs. The Camera log can grow to several MB. The Slow steps log notes anything that took too long: it is the first place to look for lag.

**The black box:** a short in-memory list of events that is written to t8_blackbox_log.txt even when no log is ticked.

**When the game closes:** the second drop-down at the top of the Diagnostics tab, "When the game closes, make a zip of the logs", makes a zip by itself. The first choice is "Everything found". None is the default. It only works on a normal close: if the game crashes, make the zip with the button afterwards (section 7).

After testing, switch logs off again (the first drop-down back to None, and untick them in the list). Heavy logs can add lag on a slow PC.

# 7. The diagnostics zip: make it and send it

1. Switch on the logs you need (section 6) BEFORE you repeat the problem. If you do not know which, choose "Every log" in the first drop-down and repeat the problem once.
2. Repeat the problem once in the game. Note the time it happened.
3. Open UPDATES & DIAGNOSTICS > Diagnostics tab.
4. Press "Scan". The list shows the files found. The ticks are chosen for you ("Default ticks"). "Tick all" and "Tick none" change them.
5. Press "Make the diagnostics zip". Wait for the status line to say it is done.
6. Press "Open the zip folder" and send that zip. It also contains a short diagnostics.txt with the version, the package and which options are on. It has no names and no Steam IDs.
7. Also send a screenshot of the overlay page where the problem is, and say in words what you did, what you expected and what happened.

Useful extra buttons: "Open the settings folder", "Back up my settings now" and "Open the backups folder".

Before you share a zip publicly, open it and check: text chat logs, camera logs and match lists can contain things you may not want to share.

# 8. Getting a new build and building it yourself

**How a fix usually goes**

1. You send Claude the diagnostics zip (section 7), screenshots and a short description. If Claude needs to change the code, also send the source zip of the current build (the folder with Build.bat, build-release.ps1 and the "dll" folder, zipped).
2. Claude reads diagnostics.txt first and checks the build number ("Mod version / build" line) against the build you tested.
3. Claude changes the source and sends back a new source zip with a new build number.
4. Claude cannot run Windows, so every new build is UNTESTED until you build and try it. Say so when you report back.

**Building it yourself (Windows)**

Needs Windows PowerShell 5.1 or newer and Visual Studio or Build Tools with "MSVC v143" and the Windows 10/11 SDK.

1. Unzip the source zip into a new folder (not inside the game folder).
2. Double-click Build.bat. A PowerShell window shows all steps and errors and stays open at the end.
3. When it finishes, the "artifacts" folder opens with two folders named with the build tag (for example v0.68_213): `public\T8-VoiceOfDestructionPro-<tag>` (the packages for the public release plus the source zip) and `private\T8-VoiceOfDestructionPro-<tag>` (all four packages plus the source zip; made only when `BuildPrivate = $true` in your own build-release.psd1, the public source makes the public folder only). Each holds the zips, the source zip, a `documents` folder (HOW-TO-INSTALL.txt, UPDATE-LOG.txt and the manual PDFs), the `LICENSES` folder, RELEASE-NOTES.txt (for the release page) and SHA256SUMS.txt. Nothing private is in them. <!--FRAME-->The restricted_online_use package is built from a second compile, so the build takes longer.<!--/FRAME-->
4. Copy the package you want into the game folder (section 2).

If the build stops with an error, copy the whole error text from the PowerShell window (select it, right-click to copy) and paste it to Claude with the build number. Do not retype it.

# 9. Using Claude with this mod

The two messages already exist as text files in the docs folder (Claude-start-message-whole-mod.txt and Claude-start-message-research-lab.txt; open one, select all, copy, paste). Two buttons (in the docs panel at the top of RESEARCH LAB and of the Diagnostics tab) also copy a fresh one to the clipboard:

- **Copy: Claude start message (whole mod):** tells Claude what the mod is, how to read your diagnostics zip, how to treat the source zip you attach, how to explain overlay steps, and adds your build number, package and a list of your current settings (folders, names and files left out).
- **Copy: Claude start message (Research Lab):** the same, with the Research Lab steps and what to attach.

Paste the message into a new chat at claude.ai, then attach what it asks for (the diagnostics zip, screenshots and, when code must change, the source zip).

The messages you can write yourself:

**To report a problem**

> Bug report for my Tekken 8 mod. Package: (voice / full_unrestricted / offline_frames_only / restricted_online_use). Build tag: (from the top of this manual or diagnostics.txt). What I did, step by step: (1, 2, 3 ...). What I expected: (...). What happened instead: (...). When it happened (clock time): (...). Attached: the diagnostics zip and screenshots of the overlay page. Please check the logs around that time and tell me the cause, or say what extra log I should switch on.

**To use the RESEARCH LAB with Claude**

> I am using the RESEARCH LAB of my Tekken 8 mod to find: (what, for example the heat timer / whether the fighter is crouching / the round number). I did this in the lab, in order: (for example Guide tab > Find anything, "On / off", fighters' data, Start, It changed (ON), It changed (OFF), Did not change, added to the Watch list; then Watch list > Start recording, did the move, Mark, Stop). The game build stamp shown in the lab: (copy it). Attached: the diagnostics zip with the lab files (t8lab.log, t8lab_watch.log, t8lab_report.txt). Please tell me which row or address really follows what I did, how sure you are, what to try next to confirm it, and the exact steps in the overlay.

**To ask for a new feature**

> New feature for my Tekken 8 mod, build (tag): (what I want). Where it should be: (chapter and tab). How it should behave: (on or off by default, hotkey with Ctrl / Alt / Shift, previews, reset button, hover help). Please tell me your plan first and wait for my answer before you write code.

**To send a build error**

> My build of (tag) stopped with this error (copied from the PowerShell window): (paste the whole text). Please fix it and send a new source zip with a new build number.

# 10. The files that come with the mod

| File | What it is |
|---|---|
| This manual (PDF) | How everything works. Kept up to date with the mod. |
| Claude-start-message-whole-mod.txt, Claude-start-message-research-lab.txt | (in the docs folder) Ready messages for Claude, written with your build and settings. |
| HOW-TO-INSTALL.txt | How to install, and the credits. |
| UPDATE-LOG.txt | What changed in each build, and what is planned. |
| HOW-TO-BUILD.txt | (source zip only) How to build the zips from the source. |
