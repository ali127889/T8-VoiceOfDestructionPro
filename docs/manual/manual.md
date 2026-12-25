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
<!--PKG_FULL-->| FULL | Yes. The tickbox "Only use frame data online when my opponent uses it too" is ON by default and you can turn it off after reading a warning window. Please use this option responsibly. | Your choice (default: paused online) |<!--/PKG_FULL-->
| restricted_online_use | Online, frame data only works when your opponent uses it too (the original mod or this mod). Offline it works fully, with no limits. Fixed, no setting can change it. | Offline only, fixed |

Which package you have is shown in Diagnostics ("Mode" line) and in the messages the Claude buttons copy. The voice and restricted_online_use packages are built differently on purpose: each has its rule compiled in, and nothing in the menu, the settings file, a text file or the console can switch it off.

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
<!--PKG_ALLOW-->- **Allow my opponent to use frame data and training help, even when mine is off** (not in the voice package): OFF by default and separate from the master switch. Use it when you want these numbers off for yourself but do not mind your opponent having them. Your own frame data stays off; your opponent is told they may use theirs, so a version that needs the other player to have frame data (the restricted_online_use package) lets them. Both of you see a short message on the loading screen and on the "Opponent found" screen (with previews). It is read on the loading screen and at a rematch, never in the middle of a match, and both of you need this build or newer.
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

**Camera field of view (FPS & ENGINE).** The slider and the box "Exact number (degrees)" stop at 200. The tickbox "Unlimited" (off by default) lifts the limit to 500; very high numbers can freeze or crash the game. **Info overlay size.** The default size is 200%.

**STAGE EDITOR (left menu, below FPS & ENGINE).** Gives a stage another look: the colour and brightness of its lights and its fog. Visual only and on your PC only: the opponent does not see it. OFF by default. Sections: MASTER SWITCH, WHEN, KEYS (use looks; online and offline, offline only or online only; key for the next look; key for back to native; the panel on the stage select screen); PROMPT ON THE LOADING SCREEN (the box that says which look the stage turned into, its position, size, time and a preview); MY STAGES AND LOOKS (pick a stage, add up to 10 looks, move the sliders: red, green and blue light colour, light brightness, fog thickness, own fog colour; choose which look is used when you pick the stage yourself and the chance that a random pick uses a look; a look can be left out of the random pool); STAGE NUMBERS THE MOD HAS LEARNED; LOG. The mod learns which stage select number is which stage by playing: pick a stage once and it knows it. Random picks (quick match, ranked, rematch, the ? tile) use the chance and the pool; a stage you pick yourself uses its chosen look. The old STAGE RESEARCH test tool is at the bottom of this chapter. Reset: "Reset the stage settings" keeps your looks; "Delete all my looks" asks twice; the Reset settings list has its own group "Stage looks" that is not ticked by "Tick all".

**Tournament scoreboard: score numbers.** A tickbox "Score numbers" next to the other info tickboxes hides the two set score numbers; the logs still record them. **Status box.** In VOICE, TEXT, CAMERA a master tickbox hides the whole voice / chat / camera status box on the match-found and loading screens.

**Loading-screen prompt (SETTINGS > Online: opponent check).** Next to "Show a prompt on the loading screen" a list says when it shows: only if my opponent has a frame data mod (default; on or off, allowed or not, this Pro build or the original mod), only if my frame data is ON, only if mine is ON and my opponent has a frame data mod, or always.

**FPS & ENGINE, Frame rate: info overlay.** Under the frame rate settings the same tickbox "Show these numbers in the info overlay on the game screen" as in the Upscaler section and on Graphics > Info overlay, and a closed section "INFO OVERLAY LOOK" with the size, opacity, text, font, colours and position (with R reset buttons). It is the same overlay and the same settings in every place; you can also drag it on the game screen.

**Camera: when my own window appears.** Next to the tickbox "Show my camera on the screen even if my opponent has no mod" is a list. "Always on (default)": your own camera window is up as soon as your camera is on (F3 or your own key), also in menus and lobbies, so it does not have to start when a match begins. "On when an online match begins": only in online matches. "On when an offline or online match begins": also in offline fights. The window can be dragged and resized as before; while it is up, the preview of your camera is not shown a second time.

**TRAINING, update (build 235).** Under FRAME DATA LOOK the flying numbers have a number effect and a ring effect (the default is the old look), an effect strength and sample buttons. THROW BREAK has size, position and opacity sliders for the cards. **STAGE EDITOR.** A stage the mod cannot name (for example one loaded in an online match) can be linked by hand with 'This stage is actually'.

**STAGE EDITOR, update (build 234).** The stages tested so far are linked from the start, and a stage that was first seen before it was linked is merged into the right stage. The Stage list follows the detected stage by itself. 'Use stage looks' has its own key and controller button. **TRAINING, update (build 234).** 'Use frame data in' (online and offline, offline only, online only) sits next to both master switches and only narrows the opponent rule. The flying numbers can be switched off from the Look list and moved with two sliders. **RESEARCH LAB.** After a game update, rows that cannot be moved by themselves can be deleted with a button (asks first, saves the rows as a list). 

**STAGE EDITOR, update (build 231).** Stages are listed by the game's real names and linked by the stage select number; the mod learns which loaded stage a name belongs to when you pick it yourself once. The next-look key (or the pad button, or the on-screen button) goes native, look 1..N, random, native. 'Random' picks the native stage or any look with the same chance, and can also be the look used when you pick a stage yourself. The prompt is an overlay box with its own style, position and dragging (moving it with the menu closed is a tickbox, off by default). Controller buttons work for Xbox-style (XInput) pads only. After a game update, the NEW STAGES AND SCAN section lists stage numbers that are not in the name list so you can name them. A 'Go to chapter...' list at the top of the left menu jumps to any chapter.

**FPS & ENGINE, "Stage select: NATIVE | ENHANCED" (a closed section near the bottom).** Work in progress, OFF by default. Tick "Watch the stage select screen and the loaded stage", then assign a key. On the game's stage select screen a panel at the bottom shows the highlighted stage and NATIVE | ENHANCED; press your key to switch it (on the ? tile: NATIVE, ENHANCED, RANDOM), then confirm with the game's own button as usual. The choice is saved per stage. No enhanced look is applied yet. "Show a short 'stage found' label" shows, for 6 seconds after a fight level has loaded its stage, which stage it is and how many seconds after the level start it was found. "Forget my stage choices" puts every stage back to NATIVE.

**FPS & ENGINE, "Stage research" (a closed section near the bottom).** A test tool for a future feature (custom stage looks). It only reads the game and changes nothing. It is OFF every time the game starts and is not saved. Tick "Save a log file of the engine part" first, press "Start stage research", close the menu, open the stage select screen, move the cursor over the stages one by one and confirm one, then come back and press "Stop stage research". The game objects whose names contain "stage" (and, to find where the chosen stage is kept before a fight loads, the loading / VS screen and the match setup), and every change of their numbers, are written into t8engine.log (lines start with STAGE). "Write one report now" writes one full list without watching. It stops by itself after 10 minutes or 4000 lines.

**FPS & ENGINE, "Search again":** next to the Status line. It searches the game for the engine part's functions once more (reads only, low priority). Whatever it finds is used after the next game start. If a game update really changed that code, a newer mod version is needed; no search can invent it.

# 5. RESEARCH LAB, step by step

**What it is:** a set of tools to find and understand values in the running game (for example "is the fighter crouching", "the heat timer", "the round number"). It only READS the game's memory. It never writes unless you press a Write button on a Watch list row yourself. It does nothing until you allow it and it never runs in the background.

<!--FRAME-->
**Online:** in the restricted_online_use package the lab only works offline. In an online match it pauses by itself (nothing is read, recorded or written) and continues when you are offline again. There is no online choice in those packages; a yellow line says so.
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
3. When it finishes, the "artifacts" folder opens with one folder named with the build tag (for example v0.68_284): `T8-VoiceOfDestructionPro-<tag>`. It holds the three packages (FULL_FD, RESTRICTED_FD and STANDARD), the source zip, a `documents` folder (HOW-TO-INSTALL.txt, UPDATE-LOG.txt and the manual PDFs), the `LICENSES` folder, RELEASE-NOTES.txt (for the release page) and SHA256SUMS.txt. Nothing private is in them. <!--FRAME-->The RESTRICTED package is built from a second compile, so the build takes longer.<!--/FRAME-->
4. Copy the package you want into the game folder (section 2).

If the build stops with an error, copy the whole error text from the PowerShell window (select it, right-click to copy) and paste it to Claude with the build number. Do not retype it.

# 9. Using Claude with this mod

The two messages already exist as text files in the docs folder (Claude-start-message-whole-mod.txt and Claude-start-message-research-lab.txt; open one, select all, copy, paste). Two buttons (in the docs panel at the top of RESEARCH LAB and of the Diagnostics tab) also copy a fresh one to the clipboard:

- **Copy: Claude start message (whole mod):** tells Claude what the mod is, how to read your diagnostics zip, how to treat the source zip you attach, how to explain overlay steps, and adds your build number, package and a list of your current settings (folders, names and files left out).
- **Copy: Claude start message (Research Lab):** the same, with the Research Lab steps and what to attach.

Paste the message into a new chat at claude.ai, then attach what it asks for (the diagnostics zip, screenshots and, when code must change, the source zip).

The messages you can write yourself:

**To report a problem**

> Bug report for my Tekken 8 mod. Package: (STANDARD / FULL_FD / RESTRICTED_FD). Build tag: (from the top of this manual or diagnostics.txt). What I did, step by step: (1, 2, 3 ...). What I expected: (...). What happened instead: (...). When it happened (clock time): (...). Attached: the diagnostics zip and screenshots of the overlay page. Please check the logs around that time and tell me the cause, or say what extra log I should switch on.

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

**STAGE EDITOR, update (build 236).** When a stage the mod cannot name loads, it looks through the game's own object names once (a few frames) and links the stage for good if one known stage name is clearly inside them; otherwise a small prompt tells you to name it under STAGE EDITOR > 'This stage is actually' (once per stage). The look prompt starts at the top right and slides below or above other prompts in its way. NEW STAGES AND SCAN lists the stages named by the game, with a button to forget only those.

**Build 237.** FRAME DATA LOOK > Effects has a 'Player 1 side' and a 'Player 2 side' tab (own number effect, ring effect, strength, samples); swoosh sideways is now (right) or (left). THROW BREAK has 'Show sample cards' with a keep-showing tickbox. A fight level with no stage manager is now recognised from the stage's level object, and a stage can be named from a stage picture inside the game.

**Build 238.** FRAME DATA LOOK > Effects is one set for both players again, with more number effects (Bounce, Flicker, Zoom up, Shrink away, Heartbeat, Zigzag) and ring effects (Triple ring, Glow, Orbiting dots, Flash). A stage the mod cannot link is named from the game's own stage pictures; the name shows in the prompt and the editor, and a name that is part of a known stage name links to it.

**Build 291.** The credits (README, credits.txt, HOW-TO-INSTALL, the moveset engine's CREDITS.txt) are now a plain list of names and links, without the words about permission. The support link is now https://ko-fi.com/ali1278. The README no longer mentions the research lab, and its frame data line says STANDARD instead of the old package name.

**Build 290.** The FULL package's description (README, HOW-TO-INSTALL, this table) now says: online, frame data is used only when the opponent uses it too, as in RESTRICTED_FD; you can untick that after reading a warning window; please use this option responsibly. The README no longer lists the research lab (the chapter itself is unchanged).

**Build 289.** A credits list (`credits.txt`) is in the LICENSES folder, next to the licence texts, which stay as they are. The support line is in the README, the LICENSES README, credits.txt and the manuals only.

**Build 288.** Package names: `T8-FrameOfDestructionPro-FULL_FD-<tag>.zip`, `T8-FrameOfDestructionPro-RESTRICTED_FD-<tag>.zip` (online, frame data only works when the opponent has it too), `T8-VoiceOfDestructionPro-STANDARD-<tag>.zip` (no frame data) and `T8-Frame_and_VoiceOfDestructionPro-SOURCE-<tag>.zip`. FD means frame data. The tag follows after a hyphen.

**Build 287.** Package names are now `T8-FrameOfDestructionPro-FULL_FD-<tag>.zip`, `T8-FrameOfDestructionPro-RESTRICTED_FD-<tag>.zip` (the package that was called RESTRICTED: online, frame data only works when the opponent has it too), `T8-VoiceOfDestructionPro-STANDARD-<tag>.zip` and the SOURCE zip. The words 'frame data' and 'Build' are no longer in the zip names. A support line is at the bottom of the README, the manuals and the credits file.

**Build 286.** TOURNAMENT TOOLS > Overlays: with 'Show the SCOREBOARD during fights' set to 'Only in a fight, warm-up, practice or match' (or 'Only in a real match'), the scoreboard, timer and notes boxes are now gone as soon as the game is in the main menu. Before, leaving an offline fight straight to the main menu could leave them on screen, because the fight was still counted as running.

**Build 285.** The version is now v0.69 (build v0.69_285). HUD ELEMENTS: 'Hide button hints' now also finds the numbered copies of the hint lists (WBP_UI_Guide_ButtonList_C_<number>) that the game uses in the offline fight; before, only the three exact names of the online warm-up were hidden. The 'Other parts found' tab is gone: every row in 'Other parts to hide' shows 'found now: N' beside its name instead. 'Parts found' stays as it was.

**Build 284.** HUD ELEMENTS has tabs now. 'What to hide' is the list as before, and 'Other parts to hide' holds your own entries (exact design names): up to 60, each with a tickbox, a note, a Test button and a Delete button, plus Add, Untick all, Delete all, Reset to default, Export and Import of the list as a text file, Open folder and Change folder. 'What was found in the game' has the matching tabs 'Parts found' and 'Other parts found'. The 'Use' button of the search adds a name to the Other parts tab. The button hints at the bottom of the screen (Open Menu, Restart, Remember) are hidden by 'Hide button hints'. The warning window of the tickbox 'Only use frame data online when my opponent uses it too' has two more lines about the rules of tournaments and communities and about the game's own rules. The packages are called FULL, RESTRICTED and STANDARD (STANDARD is everything except frame data); FULL has its own public manual.

**Build 283.** HUD ELEMENTS: the three extra parts, 'Button hints at the bottom', 'Matchmaking banner (Quick Match, searching...)' and 'Opponent found screen (the blue pop-up before an online match)', each have a tickbox next to the preset drop-down and a row at the end of the list. Tickbox and row are the same setting, and none of them is part of any preset or of 'Hide everything'. The banner and the opponent found screen use names taken from a real list of the game but are not tested on the screens themselves yet. The Game check now also finds these three while they are switched off.

**Build 282.** HUD ELEMENTS: two new parts, 'Button hints at the bottom (Open Menu, Restart, Remember)' and 'Game message banner (Quick Match, searching...)', have their own tickboxes next to the preset drop-down and the last two rows of the list (the same setting). They are not part of any preset, so picking a preset or 'Hide everything' never changes them. The banner part is an unverified guess. 'Write what is visible right now' now writes numbered lists (#1, #2, ...) into the HUD log, each with the game state, and the button counts them. An optional key writes a list without opening the overlay.

**Build 281.** UPDATES & DIAGNOSTICS has a new tab, 'Game check': press Scan to see what the mod found in the game (green), what it did not (red) and what needs a fight (amber), with the chapter of each row and a Go button. 'Update what can be updated' scans, looks for the HUD names again, stores the game build and starts the mod update check; things that need a new mod build stay red. HUD ELEMENTS: the heat meter is the game's 'Zone'; new 'Stage name text' part. FRAME DATA middle boxes: a P1 / P2 tag on each box (drop-down 'Tag on each box').

**Build 280.** FRAME DATA middle boxes: R buttons for every control of the Centre numbers section; with the overlay open, resize the boxes with the corner triangle or the mouse wheel and use the round-arrow icon above them to reset place and size. HUD ELEMENTS: 'Write what is visible right now (with owners)' lists the parts still showing after hiding; 'Whole HUD frames' is a new part (on in 'Hide everything').

**Build 279.** MATCH HISTORY splits the games of a friendly set automatically, for 1 to 5 rounds. The number of rounds needed is learned from finished online matches (two in a row with the same number); choosing it under 'Rounds needed to win' makes it work at once. Unclear games stay unmarked.

**Build 278.** FRAME DATA middle boxes: the first box is always yours; it is drawn on the side you stand on (Auto) or the side chosen under 'My box is on the side'. HUD ELEMENTS: heat meter inner parts, dark boxes at the far left / right and the connection bar (bottom right) can be hidden. MATCH HISTORY: games of a friendly set are saved as separate matches.

**Build 277.** HUD ELEMENTS now uses the game's real part names (life bars, round timer, heat meter, version number, round win lights, life percentage) and always hands your choice to the game. FRAME DATA middle boxes: my box is on my side of the screen; choose Auto / Player 1 / Player 2 under 'My box is on the side' (also in the Sides drop-down); the boxes can be dragged while the overlay is open; the preview is in front of the menu by default.

**Build 276.** The scoreboard's Rounds line now follows the names when you stand on the right side of the screen.

**Build 275.** Automatic match results work again: the learned number of rounds can no longer become a wrong value (only 2 to 5), and a button forgets it. HUD ELEMENTS: it is a row in 'Working in the background' (no header tickbox); new parts life bars, round timer, heat meter and version number (names guessed: use 'Write all HUD part names into the log' and 'Test' to find the real ones). The in-fight tile can be dragged while the overlay is open. The build makes one folder with all packages.

**Build 274.** HUD ELEMENTS gets a small HUD tickbox, key button and R in the overlay header (same switch and key as in the chapter). New option 'My side for the HUD' (Auto, Player 1 or Player 2; also in the Sides drop-down): it decides which player 'Hide mine' and 'Hide my opponent's' mean. New option 'How much is hidden': fully (default), mostly or half.

**Build 273.** New chapter HUD ELEMENTS (left menu, under STAGE EDITOR). Hide single parts of the game's HUD: rank badge, promotion notice, Tekken Prowess, win streaks, title plate, ghost icon, platform icon, player name plate, character name, character icon and the post-match bonus panel. For each part choose: as in the game (default), hide for both players, hide the left or right player, hide mine or hide my opponent's. Switch the chapter on first (it is off by default). Presets and your own saved presets, hotkeys, 4 free name slots, a game check after a game update, a 'What was found in the game' list (closed until you click it) with a search for parts that are missing, and a HUD log. The parts are only made see-through; switching them off shows them again at once.

**Build 272.** The header Sides drop-down always shows (the other header drop-downs shrink when it is narrow). The side settings have a "?" that says where to find them. Scoreboard "Always, also in the main menu" ignores the "wait for the first game" start setting. The tile preview side is the same Auto / Player 1 / Player 2 setting as the Sides list. Diagnostics shows why your tile is or is not drawn.

**Build 271.** Camera windows set to a free position are mirrored on the screen while you stand on the right (the saved position is for "me on the left"). The menu of the small side icon is drawn above all overlays.

**Build 268.** Sides. Each overlay (tiles, camera windows, controller panels, scoreboard) has a side setting: Auto (default, follows the side you really stand on), Always Player 1 (left) or Always Player 2 (right). The opponent's matching piece always goes to the other side. The header has a "Sides" drop-down for all of them (Auto / Me on the left / Me on the right / Custom; Custom shows a gear that opens a list for each overlay). The same settings are in VOICE > Voice, Effects & Text > "OVERLAY SIDES, TILE POSITIONS & LOBBY SPEAKING TILES", the Camera tab, the controller section and the scoreboard row, and as a small icon on each overlay while the F1 overlay is open. Controller panels can be dragged while the F1 overlay is open; saved positions are for "me on the left" and are mirrored on screen only.

**Build 267.** The menu key button at the top of the overlay grows to show the whole key (for example 'Menu: Ctrl + Alt + F3'); the icons beside it make room, and its hover text shows the assigned key.

**Build 266.** Unticking 'Only use frame data online when my opponent uses it too' (TRAINING > Settings) now opens a window first. It lists what it means: you see frame data your opponent may not have, it can feel unfair, it is meant for cases where the other players also have a frame data mod and are fine with it, it is not meant for competitive online play against people who have not agreed, and you use it at your own risk. The tickbox only switches off after you press 'I understand, turn it off'. Esc, Close, 'Keep it on', a click outside the window or moving to another tab, section or chapter keeps it ON. Switching it back on is instant, and unticking it again asks again. Hotkeys and loaded setups do not ask. The same list is in the ? next to the tickbox. 'Go there' in the lists behind the features icon (Working in the background, Pop-up messages) now opens the real tab and section, scrolls to the tickbox and outlines it for a few seconds; hover a row to see the full path.

**Build 265.** The icon next to the log icon now has two tabs: 'Working in the background' and 'Pop-up messages' (the same two tabs are in UPDATES & DIAGNOSTICS > Diagnostics). Pop-up messages are in six groups that you can hide or show, each with a Preview button; problems are never hidden. The tab also lists the other pop-up switches with Go there and Turn on / off, and has Back to defaults, Show all, Hide all, Only problems and Mute. An optional key mutes and unmutes all pop-ups. Everything is shown by default.

**Build 264.** Hover tips wrap to a readable width everywhere. Tips of 300 characters or more show a small coloured ? after the control; click it for the full text as a list (it closes with Esc, Close, a click elsewhere, a change of chapter or tab, or closing the overlay). A click outside a pop-up window now acts like Esc. The update window is sized from the text size. MASTER SAVE sections are 'SAVE VOICE, TEXT AND CAMERA' and 'SAVE EVERYTHING', each with a 'What is saved?' list. TEXT CHAT > Logs: console-player chats are saved by default; the 'asks not to be saved' players are marked in the Logs list. New BACKGROUND FEATURES icon next to the log icon and a matching section in Diagnostics: see what works in the background, its load colour, turn features on or off, back to defaults, pause all, with two optional keys.

**Build 263.** Tournament overlays (scoreboard, timer, notes) now show by default only in a fight, warm-up, practice or match, online or offline. Other choices are in the drop-down beside 'Show the SCOREBOARD during fights'. A LAST 5 SCORES row at the top of TOURNAMENT > Overlays has 'Next one', buttons 1-5, 'Back to live' and a key.

**Build 262.** WHOLE GAME: 'How long these two stay on' now defaults to 'Stay on, also after a restart'. The top tickbox is now called 'Single effects ON: watch and change one effect at a time' (not 'master switch'): it only controls WATCH, MY MOVES and MY CHANGES, while WHOLE GAME works without it. The tickbox's turn-off choice is 'Turn off when the game restarts' by default; WHOLE GAME's is 'Stay on, also after a restart'. Every section bar has hover info.

**Build 261.** 'Native stage' is now 'native look'. The green notes in PLAYERS IN THE GAME RIGHT NOW follow what is really on each fighter, including a moveset put on by hand. The match label looks again in every new level and is not shown in a real online match with a paired opponent. The tournament boxes' default 'Off in the main menu until the next fight or warm-up' keeps them off while you pick a mode and load. VISUAL EFFECTS: 'Undo the test' and 'Show everything again' buttons; the WHOLE GAME block has a drop-down for how long its two switches stay on (default: off again when the game starts), a key for Hide ALL, and QUICK LOOKS for the hit sparks; the master switch is 'Watch and change single effects' and stays on after a restart by default.

**Build 260.** The scoreboard, timer and notes banner 'how long it is on' choice now follows the level the game is in, so the default really hides them in the main menu. VISUAL EFFECTS: mark, do the move, mark again, and 'Make a move from the last mark' uses everything between the two marks (at most 15 seconds apart); hidden effects stay hidden for a moment after they go quiet; 'Show everything again' (MY CHANGES and each move's right-click menu); a WHOLE GAME block with 'Hide ALL particles and effects' and 'Effect amount' (the game's own effect quality, set once). The zips have new names: RESTRICTED-ONLINE, FULL-UNRESTRICTED-ONLINE (private), NO-FrameData and SOURCE.

**Build 259.** Build fix only: build 258 did not compile on Windows. No change for users.

**Build 258.** FPS & ENGINE has a new tick, 'Tone down over-bright glass (Descent into Subconscious)', OFF by default with an R button. Some stage glass has a tint brighter than the screen can show, which makes a white glow, black squares or shimmering with FSR 4 and other anti-aliasing methods. While it is ticked, during fights only, that glass is given a private copy with the tint toned down (colour kept). Unticking puts the game's glass back. A status line shows how many glass pieces were changed and what the scan costs. It changes only the picture on your screen.

**Build 257.** The scoreboard, timer and notes banner have a drop-down 'how long it is on' (default: not in the main menu; other choices: only in a fight or warm-up, only in a real match, always) next to 'Show the SCOREBOARD during fights', with an R button and hover text. The PLAYERS IN THE GAME RIGHT NOW lines say when a fighter is using another moveset (and whether it is Mokujin mode). VISUAL EFFECTS has two test buttons: 'Survey other effect types (to log)' and 'Test: hide every effect'.

**Build 256.** FPS & ENGINE: the grey delay numbers are only worked out while the overlay is open, their section is open and the line is on screen, at most once a second; the input delay line is reworded.

**Build 255.** VISUAL EFFECTS: a "turn off" choice next to the master switch (default: off when the game restarts), saved MOVES (right-click for options) with an amber "! MOVES THAT NEED CHECKING" bar after a game update, "Stop it" for an effect, several colour / number names, and a cleaner list. MATCH LABEL: choose when it shows (default only when a moveset change is possible), with a preview. The live chat box is a green bar. In FPS & ENGINE the input delay lock sits under smooth motion and grey notes give approximate delays in ms.

**Build 254.** HIT EFFECTS chapter has a second tab, VISUAL EFFECTS: it lists the game's own effects that start in a fight and lets you hide them, resize them or (by the effect's own setting names) colour them. Master switch OFF by default, 'Mark this moment' to find the name of an effect, its own log (t8visualeffects.log). Untested on Windows.

**Build 253.** HIT EFFECTS: right-click a picture or sound of your own to rename it or delete it (always asks, goes to the Recycle Bin), plus 'Delete all' buttons; unusable pictures say why; LOOK has its own preview; sound volume up to 400% and a delay slider. Mokujin: my own fighter no longer waits for ever for its moveset in warm-up.

**Build 252.** HIT EFFECTS: each picture and sound of your own has a 'Use for...' button (which events, on the ME tab, the OPPONENT tab or both); YOUR OWN SOUNDS is always visible under the sound tabs; 34 more built-in pictures (64 in total). The UPDATES page shows the build number in small grey text (for reference only; updates follow the version).

**Build 251.** HIT EFFECTS now also has sounds (own master switch, per side, per event, all OFF by default; ten built-in sounds and your own WAV files), your own pictures (PNG, JPG, BMP) with their own size and nudge, folder tools (open, add, change, move), 16 events including round and match, per-side keys and previews inside each tab. The chapter sits just above GRAPHICS. A CPU fighter in the middle of a move no longer gets the moveset forced on it.

**Build 250.** New chapter HIT EFFECTS (every package, own master switch, OFF by default, works with frame data off): pictures for hits, blocks, counter hits, throws, combo hits, launchers and wall hits, with tabs for me and my opponent, a picture and size per event, look, timing, presets, previews, a log and (frame data packages) a layer and place compared with the flying numbers. The emoji section left TRAINING. The STAGE MODS section and separate mod looks are gone: one look per stage tile.

**Build 249.** Emoji hit effects have their own master switch and hotkey, a layer (behind / in front of the number), a place (on, left, right, above, below), a scrolling emoji list and tabs for player 1 and player 2. Ring shapes (12) are chosen next to the ring effect, per side.

**Build 248.** TRAINING > EMOJI HIT EFFECTS: an optional emoji (30 built-in pictures: faces, symbols, animals) with each frame advantage number, with movement, size, place, opacity and a choice per plus / minus / other number. HIT RINGS has a ring shape. Samples can be shown in front of the menu (tickboxes).

**Build 247.** Looks have presets and an optional moving effect (pulse, flicker, colour cycle; off by default; visual only, on your screen).

**Build 246.** In STAGE MODS, select a mod and choose 'Replaces this stage tile' (or let the mod learn it when the stage loads). The mod's looks then replace the tile's looks everywhere while the mod is installed.

**Build 245.** A stage mod is linked to the stage select tile it replaced (learned the first time its stage loads in a match). On the select screen that tile then uses the mod's looks for F5 and the prompt.

**Build 244.** Stage mods whose level has no stage number are now recognised from the stage picked on the select screen plus the mod's own objects (looks appear about 10-15 s into the fight). The STAGE MODS list is a scrolling box with a right-click menu, a Locate folder button and a reset; editing a mod's looks jumps to the editor.

**Build 243.** STAGE EDITOR > STAGE MODS lists the stage mods in the game's Mods folder and which stage each replaces (Scan now, Mods folder box, Open the folder, right-click menu). A stage mod gets its own looks, used only when the modded version of the stage loaded; the original keeps its own. The mod only reads file names; to switch a stage mod on or off, remove or restore its files before starting the game.

**Build 239.** FRAME DATA LOOK > Effects has the 'Player 1 side' and 'Player 2 side' tabs again (own number effect, ring effect, strength, samples). With the frame data log on, each number with an effect logs which side it got.

---

To support this project: https://ko-fi.com/ali1278
