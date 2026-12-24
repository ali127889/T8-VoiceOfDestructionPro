// Extras (Pro v0.2+): settings for the optional features. Included INSIDE namespace menu in menu.cpp.
// Everything here defaults to OFF / neutral. Nothing in this file touches the voice protocol.
#pragma once
#include "hotkey.h"
void SaveAllSettings();
static bool menuFullToggle = false;   // set by the full-screen key / double-click on the header; the overlay window applies it on its next frame

// GRAPHICS chapter: effects drawn on the final game picture (see GfxFx.h). Everything off / neutral by default.
// MOVESET SELECTOR chapter: a front-end for the player's own MovesetEngine.exe (see MovesetCore.h / MovesetUI.h). Paths end in _dir so they are never part of a preset.
struct MvsPreset { int mode = 2; std::string file; };   // a character-change preset: mode 1 = Mokujin, 2 = a moveset file
struct MvsCfg {
    std::string polDir;                   // folder with other-format movesets (folders holding moveset.motbin); empty = the game's own Mods\Movesets folder
    std::string exe, lib;                 // MovesetEngine.exe, and the folder the moveset files live in (empty = "movesets" next to the settings)
    int codec = 0, cats = 1;              // file size choice (compact-zstd, lz4, lzma, none); animations to carry (default = body+hands+camera, all, none = tables only)
    bool noArchive = false;               // do not read animations the game has not loaded from tkdata.bin
    bool dryFirst = false;                // run the harmless "check" before every swap
    bool ack = true;                      // "I understand: practice / offline only" (the swap buttons stay locked until ticked); never part of a preset
    int sort = 0; bool hide7 = false;     // library list: sort order, hide Tekken 7 files
    bool log = false; std::string logDir; // optional log file, default OFF
    std::string gameDir;                  // folder that holds tkdata.bin when the automatic search is not right (empty = automatic)
    std::string game;                     // library list: which game's files to show ("" = all, "can" = usable now, or a game key such as T8)
    bool autoBuild = false;               // build the moveset files from the game when the game starts and none are built yet
    int autoCats = 1, autoCodec = 0;      // what to build / file size for that automatic build
    int autoUpd = 0, checkWhen = 0; bool warnOld = true;   // checkWhen: when the game-update check / automatic build runs (0 = when the game starts, 1 = the first time the overlay is opened, 2 = when the MOVESETS chapter is opened); warnOld: a small ! on the MOVESETS button when the build is out of date                      // after a game update: 0 only tell me, 1 rebuild by itself
    bool offer = true;                    // first time the chapter is opened with nothing built: ask whether to build now
    int fmtFilter = 0;   // library list: 0 all file types, 1 only .tkmvst files, 2 only motbin folders
    int srcMask = 63;   // library list: which kinds of file to show (built, saved, converted, copy, edited, other), all by default
    bool remPlayers = false, remChars = false; int remWhich = 0, remKeep = 0, remMode = 0, remMenuIdx = 0, remFightIdx = 0, remGuardIdx = 2; bool remLow = true;   // remember what was put on each player / each character; which players (0 both, 1 P1, 2 P2); 0 until the game restarts, 1 also after
    bool resOn = false, resLive = true, recFast = true;   // research tab: master switch (off), live values (on), record from inside the game (on)
    int chgMode[2] = {0, 0}; std::string chgPick[2]; bool mokuNoRepeat = true, allowFly = true, allowMoku = true; int mokuPool = 0, onTiming = 0, offDelayIdx = 4, offIntro = 0, onlIntro = 0; bool onlIntroTied = true;   // wait 2 s after a fighter loads (default); when to apply: 0 = after the fighter loads, 1 = just before the round starts (experimental)   // moveset changer per player (0 off, 1 Mokujin, 2 chosen file); Mokujin pool; when (0 fighters load, 1 any time); accept the opponent's changes any time
    int keyP1 = 0, keyP2 = 0, keyRecGo = 0, keyRecStop = 0, keyOnPlay = 0, keyRestore = 0, stepKey[2][2] = {}; bool badge = false; bool onPlay = true; int onWatch = 0; bool charNumOnly = false; int badgeSize = 170; int badgeWhen = 0; bool badgePrevKeep = false;   // character shown as number only (default: number and name); size of the match label in percent
    MvsPreset pre[2][10]; int preN[2] = {0, 0}, preAct[2] = {-1, -1}, preWhere[2] = {0, 1}, preKey[2][10] = {};   // presets: section 0 = offline, 1 = online; where used: 0 offline, 1 online, 2 both
    int oppFmt = 1;   // online: which kinds of file an opponent may choose (bit0 .tkmvst, bit1 motbin folder); 1 = .tkmvst only (default)
    int oppGames = 0;   // online: which games' movesets an opponent may choose (0 Tekken 8, 1 + Tekken 7, 2 any usable)
    int onlMode = 0, onlPool = 0, onlTiming = 0; std::string onlPick; bool onlNoRepeat = true;   // the ONLINE changer (my own player): 0 off, 1 Mokujin, 2 a moveset I choose; kept apart from the offline one   // onPlay: "play movesets online" (default ON, saved); keyOnPlay toggles it (unassigned)
    //             // hotkeys: put the selected moveset on Player 1 / Player 2 (unassigned by default)
};
struct GfxCfg {
    bool on = false;                                   // effects master switch
    int look = 0;                                      // named look (kGfxLookNames); kGfxLookCustom after a slider was moved
    int bright = 0, contrast = 100, sat = 100, gamma = 100, warm = 0, tint = 0;
    int sharp = 0, vig = 0, vigSoft = 50, grain = 0, scan = 0, bars = 0;
    int cb = 0, cbStr = 100; bool split = false; int splitPos = 50;
    int fpsCap = 0; bool fpsShow = false; int fpsCorner = 1; bool graph = true;
    int strength = 100;                                // whole look blended in from 0 to 100 %
    int vibrance = 0, hue = 0, shadows = 0, highlights = 0, blackPt = 0, whitePt = 100, gainR = 0, gainG = 0, gainB = 0, fade = 0;
    int tone = 0, toneStr = 100; int duoA = 0x14203C, duoB = 0xFFD27F;   // tone look: 0 off, 1 sepia, 2 duotone (two colours, packed 0xRRGGBB), 3 negative
    int chroma = 0, pixel = 0, poster = 0, outline = 0, vigShape = 0, vigCol = 0x000000;
    // ---- v0.68_10: picture shape, retro / animated looks, colour tools, blur based effects, colour table, guides, screenshot options
    int zoom = 100, panX = 0, panY = 0, mirror = 0;                 // zoom 100..400 %, pan -100..100, mirror 0..5
    int crtCurve = 0, crtMask = 0, crtGlow = 0, wobble = 0, flicker = 0, pulse = 0;   // 0..100
    int monoAmt = 0, monoR = 30, monoG = 59, monoB = 11, monoPreset = 0;              // black and white amount and channel mixer (percent, -100..200)
    int cbSim = 0, cbSimStr = 100;                                  // colour-blind simulation (type 0..4, strength)
    int gmAmt = 0, gmMid = 50, gmPreset = 0; int gmA = 0x000000, gmB = 0x808080, gmC = 0xFFFFFF;   // gradient map
    int stAmt = 0, stBal = 0, stSh = 0x3373B3, stHi = 0xFFBF73;     // split toning
    int dither = 0;
    int blurSoft = 0, blurSize = 15, clarity = 0, glow = 0, glowThr = 60;   // blurSize in tenths of a step (10..40)
    int lutAmt = 100; std::string lutFile;                          // colour table (.cube): strength (applies once a file is loaded) and where it came from
    bool smooth = true;                                             // look changes fade in over a moment
    bool guides = false, gThirds = false, gCross = false, gDot = false, gSafe = false; int gAspect = 0, gCol = 0x66FF99, gAlpha = 60, gSize = 14, gThick = 2;   // guides drawn on the overlay only
    int shotFmt = 0, jpgQ = 92; bool shotClip = false; std::string shotPattern = "Tekken8_{date}_{time}", shotDirOwn; int shotN = 1;   // screenshot options
    bool logFx = false, logFrames = false, logSetup = false, logEng = false, logEngCnt = false; std::string logFxDir, logFramesDir, logSetupDir, logEngDir;   // log files (off by default; empty folder = next to the settings)
    int key = 0, shotKey = 0, peekKey = 0, nextKey = 0;   // hotkeys: effects on / off, screenshot, hold to see the untouched game, next look
};
// MATCHES & HISTORY and TOURNAMENT & TOOLS chapters (see MatchesUI.h / TourneyUI.h). Everything off / neutral by default.
struct OvCfg {   // one on-screen box: where, how big, what colour (shared by both chapters)
    bool on = false; int x = 50, y = 4, size = 100, alpha = 100, col = 0xFFFFFF, bg = 0x10161E, bgAlpha = 70, round = 6; bool border = false; int borderCol = 0x66FF99; bool drag = true; bool pin = false; int w = 0; int fstyle = 10; int layout = 0; int align = 0;   // fstyle: text style / font (10 = Verdana Bold, used when this Windows has it); layout: 0 automatic by width, 1 everything on one line, 2 info on its own line   // x = centre in % of the screen, y = top in %; size 50..400 %; drag = may be moved with the mouse in the game while the menu is open
    OvCfg() = default; OvCfg(int px, int py, int sz = 100) : x(px), y(py), size(sz) {}
};
struct MhCfg {   // MATCHES & HISTORY
    bool on = true, recChars = true, recVoice = true, recName = true; bool keepNoLimit = false; int keepMax = 500, keepDays = 0, minSecs = 10; std::string dir;   // record matches (default OFF); how many / how long to keep (0 = no age limit); ignore very short matches
    OvCfg lab = OvCfg(50, 10, 200); int labShow = 0, labSecs = 12; bool labPlays = true, labNote = true, labRecord = true; int keyMark = 0, keyLab = 0;   // the in-game label: 0 only at the start of a match, 1 all match
    bool log = false; std::string logDir; OvCfg ask = OvCfg(50, 26, 150); int askSecs = 15, keyWin = 0, keyLoss = 0, autoRes = 1, keySwapTiles = 0, keySideDetect = 0, keyRec = 0, keyAuto = 0; bool rsLog = false, offAuto = true, offLink = true; int offMe = 0, roundsNeed = 0, roundsLearned = 0;   // roundsNeed: rounds a fighter must win to win a fight (0 = automatic: learned from fights that ended with a rematch); a fight that ends before that is not counted   // autoRes: 0 manual, 1 automatic (experimental); rsLog: the results research log;   // the "who won?" prompt after a match (ask.on = ask me; default OFF) and the two keys that mark the last match as a win / a loss
    std::string pins;   // pins: players added by hand to the Players tab, "id:name|id:name" (saved as x_mh_live_pins, never part of a preset)
};
static OvCfg LbMk(int x) { OvCfg c(x, 15, 70); c.bgAlpha = 35; return c; }
static OvCfg SbMk() { OvCfg c(50, 1, 220); c.on = true; c.bgAlpha = 45; c.layout = 1; return c; }   // the scoreboard: ON, at the very top, 45% background, everything on one line (the master switch "Tournament tools ON" is still OFF by default)   // a name under a life bar: small, a light background, off by default
struct TtCfg {   // TOURNAMENT & TOOLS
    uint64_t myKey = 0;   // my own Steam ID, learned from the first online match (the 'You' picture in the Sets log); 0 = not known yet
    int firstTo = -1;   // -1 = a series: the score starts again by itself for each new opponent / new offline match; 0 = unlimited; 1..30 = first to N
    int roundIdx = 0; bool autoNext = true; std::string round = "", p1, p2, roster, notes, picks;   // set: round label, names, saved player names, rules text, random list
    OvCfg sb = SbMk(), tm = OvCfg(90, 2, 180), nt = OvCfg(50, 86, 160), wn = OvCfg(50, 40, 240);   // scoreboard, timer, notes banner, winner banner
    int sbStyle = 0, sbNames = 1, sbMax = 18, sbSpacing = 450, sbBgMode = 0, sbFade = 50, sbBorderMode = 0, sbBorderThick = 100, sbNameSz = 100, sbScoreSz = 100, sbInfoSz = 100, nameWait = 2, oppNameCon = 0, oppNameSteam = 0; bool prevKeep = false, oppNameFb = true; bool sbRound = true, sbFt = true, sbGame = true, sbRounds = true, sbScores = true; int winSecs = 8;
    int sbInfoMode = 0, sbScoreNear = 70;   // sbInfoMode: where the info (round, format, game) goes: 0 round + format left, game right; 1 round left, format + game right; 2 all left; 3 all right. sbScoreNear: how close each score sits to its name (0 = at the middle edge, 100 = next to the name)
    int tmMode = 0, tmMin = 5, tmSec = 0; bool tmBeep = false, tmFlash = true; int tmWarn = 30;
    int ntLines = 4;
    bool obs = false; std::string dir; bool setLog = true, setSeries = true; bool setNoLimit = false; int setKeep = 500, kSetLog = 0;   // the Sets log (default ON, series included); kSetLog: key that switches it
    bool log = false; std::string logDir;
    int kP1Up = 0, kP1Dn = 0, kP2Up = 0, kP2Dn = 0, kNew = 0, kTm = 0, kTmReset = 0, kSb = 0, kCoin = 0, kPick = 0;
    int meSide = 0; bool linkResult = true, linkSet = true, askWinner = false, offSets = true;   // which player I am, and the two links between a match result and the set score (both default ON: they only act when a result is recorded)
    bool master = false, serOn = true, serOff = true; int sbWhere = 0; int endOn = 0, endOff = 0, startMode = 0, kHide = 0, kMaster = 0, kTmBox = 0, kNtBox = 0, kWnBox = 0;   // endOn / endOff: what the scoreboard does when a series ends (0 stays until the next new match, 1 stays 30 s, 2 hides at once, 3 clears to 0-0 at once, 4 online only: stays until the next opponent or offline fight); startMode: when the game starts (0 = fresh, scoreboard hidden until the first game or a new set; 1 = keep the last score on screen);   // the on / off switch of the whole chapter; which fights start a new series by themselves (online, offline); keep the finished score on screen until the next one starts
    // scoreboard names and pictures. Index [0] = online, [1] = offline (always separate); second index: 0 = me, 1 = the other player.
    int resetMode = 0;   // 0 the score stays until a new opponent / a fresh new match (a warm-up keeps it), 1 back to 0 after every match, 2 only when I press New set, 3 only when the game starts
    int nameSrc[2][2] = {{0, 0}, {0, 0}}, picSrc[2][2] = {{0, 0}, {0, 0}}, picSel[2][2] = {{0, 0}, {0, 0}};   // source: 0 automatic, 1 typed name / picture from my library, 2 "Player" / the ? picture
    // NAMES UNDER THE LIFE BARS (off by default). [0] = online, [1] = offline. lb[mode][screen side 0 left / 1 right]: .on = show a name there. lbSrc[mode][who 0 me / 1 the other player]: 0 in-game Tekken name, 1 Steam name (console: account name), 2 Tekken ID, 3 same as the scoreboard, 4 custom name (typed once, the same for every opponent)
    OvCfg lb[2][2] = {{LbMk(22), LbMk(78)}, {LbMk(22), LbMk(78)}}; int lbSrc[2][2] = {{1, 1}, {1, 1}}; std::string lbCustom[2][2]; int myNamePick[2] = {0, 0};   // myNamePick: my own name on automatic: 0 in-game Tekken name first (then Steam), 1 Steam name first
    std::string nameMan[2][2];   // typed names (empty = Player 1 / Player 2 of the Set tab)
    std::string lib[4][10];   // picture library: file names inside the avatars folder; list = mode * 2 + who
    bool picShow = true, hideMeName = false, hideOppName = false, picBorder = true, picThick = false; int picBorderCol = 0xFFFFFF, picSize = 100, picAlpha = 100, picTint = 0, picTintCol = 0x66FF99, kCycle = 0, kRefresh = 0, kPics = 0;
    int overLvl[2][2] = {{0, 0}, {0, 0}}, mtype[2] = {0, 0}; std::string mcustom[2];   // [mode][who]: what is hidden when the match is over (0 nothing, 1 picture, 2 picture + name, 3 picture + name + score); the match-type word in the info line (0 not shown ...)
    int s1 = 0, s2 = 0, gameOffset = 0;   // live score (saved, but never part of a preset)
};
// Settings of camera 2 or camera 3 (my camera, and the opponent's matching camera on my screen). Defaults: pinned, stacked under the previous camera, phone / virtual cameras allowed.
struct CamExtraCfg {
    std::string device; bool allowPhone = true, share = true, show = true, mirrorView = true, mirrorSent = false, pin = false;   // device empty = the first camera not used by a lower camera
    int capRes = 0, capFps = 15, aspect = 0, size = 70, alpha = 100, posMode = 0, x = 12, y = 60;   // posMode 0 = under the previous camera window, 1 = free (x = centre %, y = top %)
    int bright = 0, contrast = 100, sat = 100, tint = 0, vig = 0, poster = 0, pixel = 0, blur = 0, winBlur = 0; int tintCol[3] = {255, 180, 80};
    int sendMax = 2, sendFps = 1;   // quality I send for this camera
    bool oppShow = true, oppPin = false; int oppSize = 70, oppAlpha = 100, oppPosMode = 0, oppX = 88, oppY = 60, oppBlur = 0, rxMax = 2, askFps = 1;   // the opponent's camera 2 / 3 on my screen
};
struct EngNetCfg {   // GRAPHICS > Engine & FPS > "Online: opponent settings". Master switch OFF by default; once it is on, the prompts are on and the sync is still OFF.
    bool on = false;                       // master: share my engine settings with a paired opponent and show the prompts
    bool showOnline = true;                // prompt on the loading screen of an online match
    bool offlineNote = true;               // short prompt when an offline fight starts with engine changes active
    int detail = 0;                        // 0 short (my settings), 1 plus what the opponent runs, 2 plus the opponent's settings
    bool sync = false;                     // agree on the safest settings with an opponent who also has it ON (never lower than the game's own)
    bool syncFps = true, syncDelay = true; // which settings the sync may change
    int fightSend = 0;                     // messages to the opponent while a fight runs: 0 every 5 s (default), 1 every 2 s, 2 none, 3 every 1 s
    int keep = 0;                          // how long the opponent's last settings are kept without news: 0 12 s (default), 1 6 s, 2 30 s, 3 until the match ends
    int hold = 15;                         // seconds the online prompt stays after the loading screen starts
    int slide = 1;                         // another prompt is in the way: 0 stay, 1 nearest free place, 2 right, 3 left, 4 down, 5 up
    int key = 0;                           // hotkey: sync with the opponent for this match only (unassigned by default)
    OvCfg box = [] { OvCfg c(50, 7, 140); c.bgAlpha = 75; return c; }();   // 140 % since v0.68_202 (it was 90 %, too small)
};
struct FdNetCfg {   // SETTINGS (frame data) > "ONLINE: OPPONENT CHECK". Not in the online-restricted package (frame data does not work online there).
    int keyMaster = 0, keyCentre = 0, keyDetail = 0, keyAllow = 0, keyEmoji = 0;   // hotkeys (ids 350..353): frame data on/off, middle numbers on/off, middle detail list on/off. Not assigned by default; Ctrl / Alt / Shift allowed
    bool preAccept = true;                 // the frame data line on the "Opponent found" screen (before accepting)
    int promptWhen = 0;                    // when the loading-screen prompt shows: 0 only if the opponent has a frame data mod (on or off; default), 1 only if my frame data is ON, 2 only if mine is ON and the opponent has a frame data mod, 3 always
    bool prompts = true;                   // the loading-screen prompt that says whether frame data is active for this match
    int hold = 12;                         // seconds the prompt stays (5..40)
    int slide = 1;                         // another prompt is in the way: 0 stay, 1 nearest free place, 2 right, 3 left, 4 down, 5 up
    bool log = false; std::string logDir;  // our own frame data log file (t8framedata.log), off by default
    OvCfg box = [] { OvCfg c(86, 24, 140); c.bgAlpha = 78; return c; }();   // top right, under the notifications
};
static const char* const kBuildTag = "v0.69_291";   // the build tag shown in Diagnostics and the info overlay
struct EngOvCfg {   // GRAPHICS > Info overlay: live numbers on the game screen. Everything off by default (box.on = the overlay is shown).
    OvCfg box = [] { OvCfg c(9, 2, 200); c.bgAlpha = 60; return c; }();   // where / how big / colours / drag / pin: the same box as the other overlay boxes (its hover toolbar works too)
    std::string rows;                      // one character per row of the list in EngineUI.h: '1' shown, '0' hidden; empty = the standard rows
    int layout = 0;                        // 0 list (names on the left, numbers on the right), 1 one line
    bool labels = true, titles = false, warn = false, liveDrag = false;   // names in front of the numbers; group titles; amber / red numbers when something is wrong; also move and resize while the menu is closed
    int slide = 1;                         // another overlay is in the way: 0 stay put, 1 nearest free place, 2 slide right, 3 left, 4 down, 5 up
    int upd = 250;                         // milliseconds between updates of the numbers
    int graphH = 100;                      // height of the frame-time graph in % of normal
    int key = 0;                           // hotkey: show / hide the overlay (unassigned by default)
};
struct StageLookCfg {   // one look of a stage (up to 10 per stage): visual only (light colour and brightness, fog)
    bool used = false; std::string name;
    int tint[3] = {100, 100, 100};          // light colour: % of each light's own red / green / blue
    int bright = 100;                       // light brightness in %
    int fog = 100;                          // fog thickness in %
    bool fogCol = false; int fogRgb[3] = {128, 128, 128};   // an own fog colour (0..255)
    bool pool = true;                       // may be picked at random
    bool fxOn = false; int fx = 1, fxAmt = 30, fxSpd = 1;   // moving effect (off by default): 1 pulse, 2 flicker, 3 colour cycle; strength %; speed 0 slow .. 2 fast
};
struct StageEntry {   // the settings of one stage. The map key is 100 + the stage select number (so the key is never 0); 1000 + n = a loaded stage n that is not linked to a stage select number yet
    std::string name;                       // my own name for it (empty = the name the mod knows, or "Stage N")
    int chosen = 0;                         // the look used when I pick this stage myself: 0 native, 1..10 a look, -1 random (native or any look)
    int chance = 50;                        // chance in % that a random pick (quick match, rematch, "?") uses a look of the pool
    StageLookCfg look[10];
};
constexpr int kHudN = 24, kHudExtraFrom = 21, kHudCust = 60, kHudUserMax = 6;   // parts from index kHudExtraFrom (button hints, matchmaking banner, opponent found screen) are not part of any preset   // HUD ELEMENTS chapter: parts of the game HUD, free names, saved presets
struct HudUserPreset { std::string name; int tgt[kHudN] = {}; };
struct HudOther { std::string name, note; bool on = false; };   // one entry of the HUD ELEMENTS > Other parts tab
struct HudCfg {   // the HUD ELEMENTS chapter. OFF by default; every part is "as in the game" (0) until you choose.
    bool on = false;                   // master switch
    int tgt[kHudN] = {};               // per part: 0 as in the game, 1 hide for both, 2 hide left (P1), 3 hide right (P2), 4 hide mine, 5 hide my opponent's
    int preset = -1;                   // -1 Custom, 0..4 built in, 10.. your own
    std::vector<HudOther> other;       // the Other parts tab: exact design names (typed, or taken from the search with 'Use'), each hidden when ticked; up to kHudCust
    std::string otherDir;              // folder of the exported list (empty = the settings folder)
    int level = 0;                     // how much of a hidden part stays visible: 0 none (default), 1 a quarter, 2 half
    bool streamerHides = false;        // Streamer mode also hides ranks, names and platform marks
    bool log = false;                  // t8hud.log
    bool foundOpen = false;            // (not saved) the "what was found" list
    int keyMaster = 0, keyCycle = 0, keyDump = 0;   // hotkeys (ids 370, 371, 372): master on / off, next preset, write the list of what is visible
    std::vector<HudUserPreset> user;
    std::string checkedBuild;          // the game build the names were last checked against
};
struct StageCfg {   // the STAGES chapter. OFF by default.
    bool on = false;                        // master switch
    int when = 0;                           // 0 online and offline, 1 offline only, 2 online only
    OvCfg box = [] { OvCfg c(86, 4, 200); c.on = true; c.bgAlpha = 80; return c; }();   // the prompt that says which look the stage turned into (box.on = show it): position, size, colours, drag: the shared overlay box
    int hold = 8; bool liveDrag = false;   // seconds it stays; also move it while the menu is closed (needs the live mouse option)
    bool panel = true;                      // the small panel on the stage select screen
    int key = 0, keyNative = 0, keyRandom = 0, keyOn = 0;   // hotkeys (ids 354, 355, 356, 357 = master switch on / off): next look / back to native / a random look (Ctrl, Alt and Shift allowed)
    unsigned padNext = 0, padNative = 0, padRandom = 0, padOn = 0;   // the same three on an Xbox-style controller (XInput button mask, bit 16 = left trigger, bit 17 = right trigger; 0 = none)
    std::map<int, StageEntry> stages;
    std::string modsDir;                    // the folder of the stage mods (empty = found by itself next to the game)
    std::map<int, std::string> modLabel;    // stage mod id -> the name the user gave it
    std::map<int, int> modSel;              // stage mod id -> the stage select number its stage was seen under
    std::map<int, std::string> modNames;    // stage mod id -> its file name (for the names of the looks made for a mod)
    std::map<int, int> how;                 // stage select number -> 1 = the mod found its name in the game's own object names (then forgotten by one button)
    std::map<int, int> learned;             // the game's stage select number -> the stage number it loaded (learned by playing)
    std::set<int> seen;                     // stage numbers that were loaded at least once
};
struct ExtrasCfg {
    int ovMouseMode = 0; int camCount = 1, camMultiSend = 2, camMultiRecv = 2, camSendCount = 3, camWatchCount = 3; CamExtraCfg camEx[2];   // cameras in use (1..3); smart safety when 2+ cameras flow (0 off, 1 gentle, 2 safe, 3 strict)
    // voice memory
    bool voiceMemory = false;
    // hotkeys (0 = not assigned)
    bool netLog = false; std::string netLogDir;   // network log file (off by default; empty folder = next to the settings)
    bool partGreyMuted = false;   // player list: tint the whole row of a muted player grey (off by default)
    bool partFit = true;   // player list: "Size columns to fit" (untick, drag a column edge or hide a column = off)
    int partHidden = 0;   // player list: bit n set = column n hidden (right-click a title)
    int textMineKey = 0, textOthersKey = 0, textOppKey = 0; bool textMuteReminder = true;   // keys: mute my text / everybody else's text; reminder when the chat key is pressed while my text is muted
    int muteSelfKey = 0, muteOppKey = 0, textMuteKey = 0, chatKey = VK_F2, muteOthersKey = 0, latencyKey = 0;
    // text chat
    bool chat = true;
    int saveNotice = 0;   // the "settings saved" notice: 0 only when I changed a setting in the menu (default), 1 never, 2 always (the old behaviour)
    int rcMode = 0;   // the exact round score from the game: 0 off (default), 1 offline fights only, 2 online matches only, 3 both
    int ovFont = 0, ovFontStyle = 0;   // the font of the overlay boxes (family: Verdana default; style: Normal default); applies after a game restart
    EngOvCfg eov;   // GRAPHICS > Info overlay
    bool fovUnlimited = false;   // FPS & ENGINE > camera: the field of view slider goes past 200 degrees (off by default)
    bool statusBox = true;   // the voice / chat / camera status box on the "Opponent found" and loading screens (master switch; on by default)
    HudCfg hud;     // HUD ELEMENTS chapter
    StageCfg stg;   // GRAPHICS > Engine & FPS > Stage select
    EngNetCfg enet; // GRAPHICS > Engine & FPS > opponent settings
    FdNetCfg fdn;   // TRAINING > opponent check (prompts, own log)
    bool conLog = false, conOn = true; int zipMode = 0, logsAuto = 0;   // console log file; CONSOLE chapter shown; switch every log on at start; what zip is made when the game closes (0 off)
    std::string guideDir, guideSrc, guideBuild;   // guideBuild = the build that last filled the docs folder (it is refilled by itself after an update);    // the folder the user chose for the manual and the text files (empty = the default docs folder next to the settings); guideSrc = the folder where the user pointed at the manual if it was not found next to the game
    int engStart = 0;        // FPS & ENGINE: what comes back when the game starts (0 everything off, 1 everything as left, 2 only frame rate + smooth motion)
    bool alToast = true;     // a short message at game start: which address list was loaded
    bool idAuto = true;      // look for the online player list by itself when the address file does not fit the game
    bool tryOld = true;      // after a game update: still try the address file made for an older build (read-only, every structure is checked)
    std::string updIgnore;   // game-update warnings the person hid (or already saw) for one game build: ";key;key;" (keys contain the build stamp, so a new update warns again)
    int chatBoxSize = 120; int chatX = 50, chatY = 80, chatFont = 120, chatStyle = 10, chatTransparency = 10, chatSeconds = 6, chatIdle = 20; bool diagSlow = false, diagInput = false, labOn = false; int labWriteMode = 1; int offEvery = 2; OvCfg labBox = [] { OvCfg c(88, 30, 90); c.on = true; return c; }(); std::string gameStamp, offWarned, watchWarned; bool labWatchNote = true;   /* offCheck: tell me when the game's offsets no longer match; gameStamp: the game build the offsets were last accepted for */   /* 0 off in every online mode, 1 off only during online matches (default), 2 on everywhere */ int labOnline = 0, labKeyRec = 0, labKeyMark = 0, labKeyApply = 0, labKeyUndo = 0, labKeep = 0, labLines = 0, labKeyLines = 0, keyBlockKM = 0, keyBlockPads = 0, keyStreamer = 0, keyFull = 0, keySizeUp = 0, keySizeDn = 0, winW = 0, winH = 0, winX = 500, winY = 500, labKeyN1 = 0, labKeyN2 = 0, labKeyN3 = 0, labKeyN4 = 0, labAuto = 0, tblH = 1; bool chatPrompt = true, tileAlways = false; int chatBlockMode = 1; bool chatNever = false;
    int chatBg[3] = {255, 255, 255}, chatBorderCol[3] = {0, 0, 0}, chatTextCol[3] = {0, 0, 0};
    bool chatBorder = true;
    // text chat LOG (TEXT CHAT > Logs): off by default. clWords = words kept per player (0 = no limit); clMax = players kept (friends are never removed); clSort 0 newest / 1 name / 2 most messages
    // LIVE CHAT BOX (TEXT CHAT > General): the chat shown as a small Twitch-style box for this match only. Off by default.
    bool chatPrevKeep = false;   // 'Keep the preview on until I close it' of the text chat preview (its own setting)
    bool liveChat = false, liveNames = true, liveOutline = true, liveDragGame = false; int liveMax = 6, liveFade = 1, liveDir = 0, liveW = 32, liveFont = 110, liveBg = 0, liveDrag = 0, liveX = 50, liveY = 72, liveKey = 0; bool lwIcon = true, bbOn = true, lwNotice = true; int logsOffKey = 0, logsOnKey = 0, markKey = 0, lwAutoMin = 0; bool pwIcon = true; int procKey = 0, procHeavyKey = 0, popOff = 0, popKey = 0;   /* popOff: bit mask of hidden message groups (0 = all shown, the default); popKey: mute / unmute all pop-up messages */   /* background features list: header icon (on by default), keys pause all / pause the heavier ones (unassigned) */   // log watcher: header icon, black box (memory only), "logs were left on" notice at game start (all on by default); keys: all logs off / light+medium on / mark this moment (unassigned); lwAutoMin: auto-off timer minutes (0 = never)   // lwIcon: the log icon in the overlay header (on by default); logsOffKey: hotkey "turn all logs off" (unassigned)   // liveFade: 0 5 s, 1 8 s, 2 15 s, 3 30 s, 4 always; liveDir 0 newest at the bottom, 1 at the top; liveBg 0-100 % (0 = no box); liveDrag 0 = drag while the menu is open, 1 = locked
    int liveMeCol[3] = {120, 230, 150}, liveOppCol[3] = {140, 190, 255}, liveTextCol[3] = {255, 255, 255};
    std::string clDir;   // where the saved text chats are kept (empty = the chatlogs folder next to the match history)
    bool clNoSave = false;   // ask other players not to save my messages (off by default)
    bool clOn = false, clSelf = true, clConsole = true, clNoLimit = false, clDiag = false; int clWords = 5000, clMax = 500, clSort = 0;
    // text chat WORD FILTER (TEXT CHAT > Settings): off by default. cfStreamer 1 = it also switches on while streamer mode is on; cfStyle 0 stars, 1 [filtered], 2 first letter + stars, 3 ****; cfCustom / cfAllow: words separated by |
    bool cfOn = false, cfBuiltin = true, cfTricks = true, cfInside = false, cfScreen = true, cfLogs = true, cfMine = false; int cfStreamer = 0, cfStyle = 0; std::string cfCustom, cfAllow;
    std::string cfPlayers;   // per-player word filter choices from the right-click menu: "id:mode:style;" (mode 0 follow my settings, 1 always filter, 2 never filter; style -1 follow my settings, 0-3)
    // lobby speaking tiles (bottom middle) and the loading-screen lobby note
    bool speakTiles = true, speakSelf = true, lobbyPopup = true;
    int speakX = 50, speakY = 88, speakSize = 100;
    // connection quality panel / graph / warning / relay
    int netMode = 0;                 // 0 off, 1 loading screen only, 2 whole match
    int netSeconds = 12, netX = 50, netY = 14;
    bool netHistory = false, relayInfo = false, preWarn = false;
    int warnPing = 120, warnLoss = 5; bool shareAllow = true, shareFriendsOnly = false; std::string shareBlocked; bool netGrade = false, netBadPopup = false, netSummary = false;   // panel grade row, bad-connection note during a match, summary after a match (all off by default)
    // per-mode presets (slot 0 = none, 1..3 = "My custom presets" on the Voice tab)
    bool modePresets = false;
    int modeSlot[3] = {0, 0, 0}; std::string modeName[3];   // modeName: a named Voice-tab preset (new); modeSlot: an old "My custom presets" slot (kept for existing setups)     // online match, lobby / custom room, everything else
    // people
    bool friends = true, history = true, historyPopup = false, streamer = false, rememberWin = false;
    int histMax = 500; bool histNoLimit = false; std::string histDir;   // match history: size limit (10..10000, step 10) / no limit / custom folder (empty = next to the settings file)
    // controller input display
    // opponent controller display (Pro opponents only): oppInput = I want to see theirs; oppBlock = I do not let them see mine
    bool oppInput = false, oppBlock = true, oppOther = true; int inputStyle = 0, oppStyle = 0;   // oppOther: also show the opponent's keyboard / non-XInput controller; styles = look presets (colours only)
    int oppX = 75, oppY = 82, oppSize = 100, oppAlpha = 80, oppMsgSeconds = 6, scanSeconds = 3; bool oppRecheck = true;
    int inputDevice = 0; bool inputDisplay = false, inputOther = false;   // inputDevice: 0 auto, 1-4 XInput slot, 5 keyboard, 10-25 other game controller
    //   // inputOther: also show keyboard and non-XInput controllers
    int inputX = 12, inputY = 82, inputSize = 100, inputAlpha = 80;
    // which side of the screen "mine" goes on, per overlay: 0 = Auto (follows my real side, default), 1 = me on the left (Player 1), 2 = me on the right (Player 2); the opponent's piece is always on the other side
    int sideTile = 0, sideCam = 0, sideCtrl = 0, sideScore = 0, sideHud = 0, sideFd = 0; bool sideCustom = false; std::string gcBuild; long long gcAt = 0;   // sideCustom: the "Custom" choice of the all-overlays drop-down was picked on purpose
    // camera (own tab). Everything defaults to off / neutral; the whole feature is switched with one key (F3 by default).
    bool camOn = false;                        // camera feature on at game start (F3 switches it during the game)
    int camKey = VK_F3, camMineKey = 0, camOppKey = 0;   // all cameras on/off, my camera on/off, hide / show the opponent's camera
    std::string camDevice;                     // chosen camera (empty = the one Windows lists first / default)
    int camCapRes = 1, camCapFps = 30;         // capture mode: 0 360p, 1 480p, 2 720p, 3 1080p, 4 4K; frames per second
    int camSendMax = 2, camRxMax = 2; bool camAuto = true; int camSendFps = 1, camAskFps = 1, camAutoStyle = 1; int camUpCap = 150, camRxCap = 150, camPvSec = 30; std::string masterFile; int masterZoom = 100; bool rememberPage = false, rememberSession = true; int lastPage = 2, lastTab = 0, presetOpen = 0;   /* presetOpen: bit per tab, which "Presets for ... tab" buttons are open */ bool audioLog = false; int meterMethod = 0; std::string audioLogDir;   // audio state diagnostics (off by default); preview tile level source 0 = Windows level meter (default, opens nothing), 1 = microphone-only listener unless the microphone is Bluetooth, 2 = listener always, 3 = old voice-chat path   // master save: chosen file for the saved presets (empty = voice_master_save.ini in the settings folder)   // frame rate steps 0..2 (lower / normal / higher), auto style 0..2 (careful / steady / quick)
    // WINDOWS (browser windows): default quality preset for new windows (0 low, 1 medium, 2 high, 3 ultra), window width as % of the screen, remember dragged positions (default off) and the remembered "x,y,w;" list
    int webMax = 8, webRes = 2, webFps = 30, webSizePct = 22, webKey = 0; bool blockKM = true, blockPads = false, pinHeader = true, webHoverKeys = true, webHoverPads = false, webAutoStart = false; std::string webLayout;   /* webRes index in the resolution list (3 = 1080p), webFps frames per second for new windows; input blocking boxes; layout hotkey / chosen layout / start with the game */ bool webLog = false; std::string webLogDir; /* browser-window log file: off by default; empty folder = next to the settings */ int webLayer = 0; bool webRemember = false, webLive = true, webKeys = true, webBar = true, webResize = true, webLogin = true; int webKeyPreset = 3, webBarHold = 0; int webProgMode = 1, progMax = 8;   /* programs in windows: 0 all view-only, 1 each window decides (default), 2 all interactive */   /* webBar: toolbar pops up over a window while the menu is closed; webBarHold: how long it stays (index 0 instantly, 3, 5, 10, 15, 30 s) */   /* webLive: windows react to mouse / keyboard also while the menu is closed; webKeys: allow Ctrl shortcuts inside pages; webKeyPreset 0 select all+copy, 1 +paste, 2 +cut, 3 +undo/redo */ std::string webPos;
      // quality levels 0..4 (Tiny..Very high); Auto starts small and adapts
    int camNoModWhen = 0;   // when my own camera window shows although the opponent has no mod: 0 always (as soon as cameras are on), 1 when an online match begins, 2 when an offline or online match begins
    bool camShare = true, camHideOpp = false, camShowMine = true, camMirrorView = true, camShowNoMod = true, camAllowVirtual = true, camHideNameUi = false, camHideNamePopup = true;
    bool camStatusPopup = true, camLagPopup = true, camLoadPrompt = true, camFoundPrompt = true, camLiveBadge = true;
    int camAspect = 0, camSize = 100, camAlpha = 100; bool camSwap = false;   // aspect 0 16:9, 1 4:3, 2 square
    int camPosMode = 1, camOppPosMode = 1, camMineX = 12, camMineY = 45, camOppX = 88, camOppY = 45;   // position of my / the opponent's window: 0 life bar adjacent (above the tile), 1 below the tile, 2 bottom corner, 3 middle of the side, 4 bottom middle (to the side), 5 top middle (to the side), 6 free (% of the screen)
    int camQualDownKey = 0, camQualUpKey = 0, camQualPanicKey = 0;   // quality hotkeys (unassigned by default)
    bool camLogSummary = false, camRemember = false, camLoadSafe = false, camInfoOn = false; int camInfoMode = 0;   // all off by default; info mode 0 ping, 1 ping + link quality, 2 lag guard, 3 everything
    bool tilePreviewKeep = false;   // the real voice-tile preview stays on screen while the menu is open (same setting in the Voice tab and the Camera tab)
    bool camPrevHideOffTab = true;   // scene preview window hides when another tab is open (comes back on the Camera tab)
    bool camPrevMeP2 = false;   // previews: false = I am Player 1 (left), true = Player 2 (right)
    bool camPreviewOppAuto = true, camOppPreviewOwn = false, camPrevOppOwn = false;   // opponent preview: turns itself off after 10 s / uses my camera picture (button) / uses my camera picture in the scene preview
    bool camPreviewAuto = true;   // the 10-second camera preview turns itself off (untick: it stays on until the button is pressed again)
    bool camPrevOn = false, camPrevLive = false, camPrevTiles = true, camPrevMoves = false; std::string camPrevBg;   // scene preview in the Camera tab: off by default, placeholder camera unless 'live' is ticked
    int camPrevX = -1, camPrevY = -1, camPrevW = -1, camPrevH = -1;   // preview window position / size (-1 = automatic)
    int camMarkKey = 0; bool camLogOn = false; std::string camLogDir;   // camera log: off by default; marker key; folder (empty = next to user_settings.ini)
    int camShape = 1, camRadius = 14, camBorder = 1; int camBorderCol[3] = {255, 255, 255};   // shape 0 square, 1 rounded, 2 circle; border 0 none, 1 thin, 2 thick
    int camPreset = 0, camBright = 0, camContrast = 100, camSat = 100, camTint = 0, camVig = 0, camPoster = 0, camPixel = 0, camBlur = 0;
    int camTintCol[3] = {255, 180, 80}; bool camMirrorSent = false;
    bool camRxGrey = false; int camRxPixel = 0;
    int camOppAlpha = 100;   // opacity of the OPPONENT's window on my screen (camAlpha is the opacity of MY window)
    int camLayerTiles = 1, camLayerPrompts = 1, camLayerPopups = 1;   // camera in front (0) or behind (1) the voice tiles / loading-screen prompts / pop-ups. Default: behind all three
    bool camLockAlpha = false, camLimitAlpha = false; int camAlphaMin = 40, camAlphaMax = 100;   // safety: opponent may not change my window's opacity / only between min and max (off by default)
    int camMineBlur = 0, camOppBlur = 0;   // blur of my window / the opponent's window on my screen: 0 off, 1 light, 2 medium, 3 heavy
    bool camLockBlur = false, camLimitBlur = false; int camBlurMin = 0, camBlurMax = 3;   // safety: opponent may not change the blur of my window / only between min and max (off by default)
    bool camRulesLocked = true, camRulesLimited = true, camRulesBlurStart = false; int camRulesStyle = 0;   // loading-screen 'Opponent camera options' box: which lines to show; colour preset 0 orange, 1 red, 2 yellow, 3 calm
    bool camBlurAnnounce = false;   // tell the opponent (loading screen) that my picture starts blurred (off by default)
    bool camStreamHide = false;   // with streamer mode on: do not request or show the opponent's camera picture (off by default)
    bool camPinMine = false, camPinOpp = false, camHoverBar = true;   // pinned = locked where it is; unpinned (default) = drag it on the game screen while the menu is open; hover toolbar on the camera windows
    int camOppSize = 100;   // size of the OPPONENT's window on my screen (camSize is the size of MY window)
    bool camLockResize = false, camLimitResize = false; int camLimitPct = 200;   // safety: my opponent may not resize my window / only up to camLimitPct % (both off by default)
    bool camOppStartBlur = false; int camOppStartLevel = 2, camOppStartSecs = 5;   // the opponent's camera starts blurred on MY screen: level 1 light - 3 heavy, seconds
    bool camBlurStart = false; int camBlurSecs = 3;   // safety: blurred picture for the first seconds after someone starts watching (off by default)
    bool micTestAutoOff = true; bool camHiddenWarn = true, camHiddenPlaceholder = false, camHiddenLive = false;   // my own window is hidden (Never) but I am being seen: loading-screen warning / placeholder box / LIVE badge where the window would be
    bool camBlockPrompt = true, camResizePrompt = true;   // loading-screen lines: 'you blocked this player', 'opponent locked / limited their window size'
    // updates
    bool ucAuto = false;   // UPDATE CHECK (Diagnostics): also run the extra checks by itself 25 s after the game starts (OFF by default; the ! icons work without it)
    bool updateStartup = false, updateBadge = true; std::string updateSkip;   // a version the user chose to skip
    // lounge voice proximity
    bool loungeLimit = false; int loungeFade = 25, loungeEdge = 0, loungeKey = 0; bool loungeFriends = false, loungeShowDist = false, loungeRangePopup = false;   // lobby distance: full-volume zone %, quiet floor %, friends always in range
    int loungeRadius = 3000;
    GfxCfg gfx;
    MvsCfg mvs;
    MhCfg mh;
    TtCfg tt;
};
static ExtrasCfg Ex;
// Game-update warnings: a key is hidden / already shown for ONE game build. Keys: "mvseng:", "mvsbuilt:", "off:", "watch:", "eng:", "toast:..." followed by the build stamp.
static bool UpdIgnored(const std::string& key) { return (";" + Ex.updIgnore + ";").find(";" + key + ";") != std::string::npos; }
static void UpdIgnore(const std::string& key) { if (!UpdIgnored(key)) { Ex.updIgnore += (Ex.updIgnore.empty() ? "" : ";") + key; } }
static void UpdUnignore(const std::string& key) { std::string t = ";" + Ex.updIgnore + ";"; const std::string k = ";" + key + ";"; size_t p; while ((p = t.find(k)) != std::string::npos) t.erase(p, k.size() - 1); if (t.size() >= 2) Ex.updIgnore = t.substr(1, t.size() - 2); else Ex.updIgnore.clear(); }
static std::atomic<bool> noSettingsSave{false};   // set after "Delete my saved data" removed the settings file: the mod then does not write it again in this game session

static bool chatMuted = false;   // session only: hotkey "mute text chat for everybody"
static const char* const kCamPresetNames[] = {"Natural", "Black & white", "Noir (B&W + vignette)", "Sepia", "Warm", "Cool", "Neon", "Retro", "Soft glow", "Comic", "Pixel", "Privacy blur", "Vignette only", "Custom"};
static constexpr int kCamPresetCount = 14, kCamPresetCustom = 13;
static void CamClearLook() {
    Ex.camBright = 0; Ex.camContrast = 100; Ex.camSat = 100; Ex.camTint = 0; Ex.camVig = 0; Ex.camPoster = 0; Ex.camPixel = 0; Ex.camBlur = 0;
    Ex.camTintCol[0] = 255; Ex.camTintCol[1] = 180; Ex.camTintCol[2] = 80;
}
static void CamApplyPreset(int p) {
    CamClearLook(); Ex.camPreset = p;
    const auto tint = [](int s, int r, int g, int b) { Ex.camTint = s; Ex.camTintCol[0] = r; Ex.camTintCol[1] = g; Ex.camTintCol[2] = b; };
    switch (p) {
    case 1: Ex.camSat = 0; break;
    case 2: Ex.camSat = 0; Ex.camContrast = 125; Ex.camVig = 80; break;
    case 3: Ex.camSat = 0; tint(100, 255, 200, 140); break;
    case 4: Ex.camSat = 110; tint(18, 255, 170, 90); break;
    case 5: tint(22, 90, 170, 255); break;
    case 6: Ex.camPoster = 3; Ex.camContrast = 120; tint(40, 80, 255, 200); break;
    case 7: Ex.camSat = 0; tint(100, 255, 200, 140); Ex.camVig = 50; Ex.camBlur = 1; break;
    case 8: Ex.camBlur = 1; Ex.camBright = 8; Ex.camContrast = 90; Ex.camVig = 25; break;
    case 9: Ex.camPoster = 4; Ex.camContrast = 125; Ex.camSat = 130; break;
    case 10: Ex.camPixel = 2; break;
    case 11: Ex.camBlur = 3; Ex.camPixel = 3; break;
    case 12: Ex.camVig = 60; break;
    default: break;
    }
}
static void CamPushFx() {   // copies the look and capture settings for the camera threads
    VoiceChat::CamFx fx;
    fx.aspect = std::clamp(Ex.camAspect, 0, 2); fx.displayH = Ex.camSize > 150 ? 360 : 270;
    fx.brightness = Ex.camBright; fx.contrast = Ex.camContrast; fx.saturation = Ex.camSat; fx.tintStrength = Ex.camTint;
    for (int i = 0; i < 3; ++i) fx.tint[i] = Ex.camTintCol[i];
    fx.vignette = Ex.camVig; fx.posterize = Ex.camPoster; fx.pixelate = Ex.camPixel; fx.blur = Ex.camBlur; fx.mirrorSent = Ex.camMirrorSent;
    static const int heights[5] = {360, 480, 720, 1080, 2160};
    fx.capH = heights[std::clamp(Ex.camCapRes, 0, 4)]; fx.capFps = std::clamp(Ex.camCapFps, 5, 60);
    fx.rxGrey = Ex.camRxGrey; fx.rxPixelate = Ex.camRxPixel;
    std::lock_guard lock(VoiceChat::camFxMutex);
    const bool modeChanged = VoiceChat::camFxShared.capH != fx.capH || VoiceChat::camFxShared.capFps != fx.capFps;
    VoiceChat::camFxShared = fx;
    if (modeChanged) ++VoiceChat::camDeviceRequest;   // the camera is reopened with the new capture mode
    for (int k = 0; k < 2; ++k) {   // cameras 2 and 3: each has its own look and capture mode
        const CamExtraCfg& c = Ex.camEx[k]; VoiceChat::CamFx e;
        e.aspect = std::clamp(c.aspect, 0, 2); e.displayH = c.size > 150 ? 360 : 270;
        e.brightness = c.bright; e.contrast = c.contrast; e.saturation = c.sat; e.tintStrength = c.tint; for (int i = 0; i < 3; ++i) e.tint[i] = c.tintCol[i];
        e.vignette = c.vig; e.posterize = c.poster; e.pixelate = c.pixel; e.blur = c.blur; e.mirrorSent = c.mirrorSent;
        e.capH = heights[std::clamp(c.capRes, 0, 4)]; e.capFps = std::clamp(c.capFps, 5, 60);
        VoiceChat::CamExtraState& X = VoiceChat::camX[k];
        const bool changed = X.fx.capH != e.capH || X.fx.capFps != e.capFps;
        X.fx = e;
        if (changed) ++X.deviceRequest;
    }
}
static void ExtrasApplyRuntime() {
    VoiceChat::shareAllow = Ex.shareAllow; VoiceChat::shareFriendsOnly = Ex.shareFriendsOnly;
    { std::set<uint64_t> ids; size_t a = 0; const std::string& s = Ex.shareBlocked; while (a < s.size()) { size_t e = s.find(',', a); if (e == std::string::npos) e = s.size(); try { if (e > a) ids.insert(std::stoull(s.substr(a, e - a))); } catch (...) {} a = e + 1; } std::lock_guard lock(VoiceChat::shareMutex); VoiceChat::shareBlocked = std::move(ids); }
    VoiceChat::camLogOn = Ex.camLogOn; VoiceChat::camRemember = Ex.camRemember; VoiceChat::camLoadSafe = Ex.camLoadSafe;
    VoiceChat::camResizeMode = Ex.camLockResize ? 1 : Ex.camLimitResize ? 2 : 0; VoiceChat::camResizeLimit = std::clamp(Ex.camLimitPct, 20, 300); VoiceChat::camMySize = std::clamp(Ex.camSize, 40, 300);
    VoiceChat::camAlphaMode = Ex.camLockAlpha ? 1 : Ex.camLimitAlpha ? 2 : 0; VoiceChat::camMyAlpha = std::clamp(Ex.camAlpha, 20, 100);
    VoiceChat::camAlphaMin = std::clamp(Ex.camAlphaMin, 20, 100); VoiceChat::camAlphaMax = std::clamp(Ex.camAlphaMax, VoiceChat::camAlphaMin.load(), 100);
    VoiceChat::camStreamHide = Ex.streamer && Ex.camStreamHide; VoiceChat::camBlurAnnounce = Ex.camBlurAnnounce;
    VoiceChat::camWinBlurMode = Ex.camLockBlur ? 1 : Ex.camLimitBlur ? 2 : 0; VoiceChat::camWinBlurMy = std::clamp(Ex.camMineBlur, 0, 3);
    VoiceChat::camWinBlurMin = std::clamp(Ex.camBlurMin, 0, 3); VoiceChat::camWinBlurMax = std::clamp(Ex.camBlurMax, VoiceChat::camWinBlurMin.load(), 3); VoiceChat::camMineBlurEff = std::clamp(Ex.camMineBlur, 0, 3);
    VoiceChat::camBlurOn = Ex.camBlurStart; VoiceChat::camBlurSecs = std::clamp(Ex.camBlurSecs, 1, 30);
    VoiceChat::camShare = Ex.camShare; VoiceChat::camSendMax = std::clamp(Ex.camSendMax, 0, 4); VoiceChat::camRxMax = std::clamp(Ex.camRxMax, 0, 4); VoiceChat::camAuto = Ex.camAuto;
    VoiceChat::camSendFpsMax = std::clamp(Ex.camSendFps, 0, 4); VoiceChat::camAskFps = std::clamp(Ex.camAskFps, 0, 4); VoiceChat::camUpCap = std::clamp(Ex.camUpCap, 30, 1000); VoiceChat::camRxCap = std::clamp(Ex.camRxCap, 30, 1000); VoiceChat::camAutoStyle = std::clamp(Ex.camAutoStyle, 0, 2);
    CamPushFx();
    VoiceChat::camCount = std::clamp(Ex.camCount, 1, 3); VoiceChat::camSendCount = std::clamp(Ex.camSendCount, 1, 3); VoiceChat::camWatchCount = std::clamp(Ex.camWatchCount, 1, 3); VoiceChat::camMultiSend = std::clamp(Ex.camMultiSend, 0, 3); VoiceChat::camMultiRecv = std::clamp(Ex.camMultiRecv, 0, 3);
    for (int k = 0; k < 2; ++k) {
        const CamExtraCfg& c = Ex.camEx[k]; VoiceChat::CamExtraState& X = VoiceChat::camX[k];
        X.share = c.share; X.watch = c.oppShow && Ex.camWatchCount > k + 1; X.allowVirtual = c.allowPhone; X.sendMax = std::clamp(c.sendMax, 0, 4); X.sendFps = std::clamp(c.sendFps, 0, 4);
        X.rxMax = std::clamp(c.rxMax, 0, 4); X.askFps = std::clamp(c.askFps, 0, 4); X.mineBlurEff = std::clamp(c.winBlur, 0, 3);
    }
    VoiceChat::peerPreferences.SetRemember(Ex.voiceMemory);
    VoiceChat::chatEnabled = Ex.chat && !chatMuted; VoiceChat::chatNoSaveMine = Ex.clNoSave;
    chatBlockMode = Ex.chatBlockMode;
    VoiceChat::localMeterWanted = Ex.tileAlways; VoiceChat::micMeterMethod = Ex.meterMethod;
    VoiceChat::inputAllow = !Ex.oppBlock;
    VoiceChat::loungeVoiceRadius = Ex.loungeLimit ? std::clamp(Ex.loungeRadius, 200, 10000) : -1;   // 10000 is the most the voice code accepts
    VoiceChat::loungeFadeInner = std::clamp(Ex.loungeFade, 10, 90); VoiceChat::loungeEdgeVol = std::clamp(Ex.loungeEdge, 0, 80); VoiceChat::loungeFriendsAudible = Ex.loungeFriends;
}

// ---- Engine & FPS tab (ported engine code, dll/Engine): its settings are kept as x_gfx_en_<mod>_<setting> keys, so the Graphics page save / preset / reset lists already cover them
static void EngineSaveSettings() {
    t8e::SaveToSettings([](const std::string& k, const std::string& v) { setKey("VoiceChat", "x_gfx_en_" + k, v); });
}
static void EngineLoadSettings() {
    std::vector<std::pair<std::string, std::string>> all;
    if (kv::userSettings && Ex.engStart != 0) for (const std::string& key : kv::userSettings->GetKeysInSection("VoiceChat")) if (key.rfind("x_gfx_en_", 0) == 0) {
        const std::string k = key.substr(9);
        if (Ex.engStart == 2 && k.rfind("fps", 0) != 0 && k.rfind("interp", 0) != 0) continue;   // only the frame rate and the smooth motion come back
        all.emplace_back(k, getValue("VoiceChat", key, ""));
    }
    t8e::LoadFromSettings(all);
}
// ---- the STAGES chapter: settings are saved as x_stl_* keys; the looks and the learned stage numbers are one text each (x_stl_data, x_stl_map, x_stl_seen)
static std::string StageCleanName(const std::string& in) {
    std::string o; for (char c : in) { if (o.size() >= 24) break; o += ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == ' ' || c == '-' || c == '_' || c == '(' || c == ')') ? c : '_'; }
    return o;
}
static std::vector<std::string> StageSplit(const std::string& s, char sep) { std::vector<std::string> v; std::string cur; for (char c : s) { if (c == sep) { v.push_back(cur); cur.clear(); } else cur += c; } v.push_back(cur); return v; }
static int StageInt(const std::string& s, int def, int lo, int hi) { if (s.empty()) return def; try { return std::clamp(std::stoi(s), lo, hi); } catch (...) { return def; } }
static void HudSave() {
    const HudCfg& h = Ex.hud; const auto b = [](bool v) { return v ? "true" : "false"; }; const auto n = [](int v) { return std::to_string(v); };
    setKey("VoiceChat", "x_hud_on", b(h.on)); setKey("VoiceChat", "x_hud_preset", n(h.preset)); setKey("VoiceChat", "x_hud_streamer", b(h.streamerHides)); setKey("VoiceChat", "x_hud_log", b(h.log)); setKey("VoiceChat", "x_hud_level", n(h.level));
    setKey("VoiceChat", "x_hud_key_master", n(h.keyMaster)); setKey("VoiceChat", "x_hud_key_cycle", n(h.keyCycle)); setKey("VoiceChat", "x_hud_key_dump", n(h.keyDump)); setKey("VoiceChat", "x_hud_build", h.checkedBuild);
    { std::string t; for (int i = 0; i < kHudN; ++i) { if (i) t += ','; t += n(h.tgt[i]); } setKey("VoiceChat", "x_hud_tgt", t); }
    { std::string t; for (const HudOther& o : h.other) { if (o.name.empty()) continue; if (!t.empty()) t += ';'; t += (o.on ? "1|" : "0|") + o.name + "|" + o.note; } setKey("VoiceChat", "x_hud_other", t); setKey("VoiceChat", "x_hud_other_v", "2"); setKey("VoiceChat", "x_hud_other_dir", h.otherDir); }
    for (int i = 0; i < kHudUserMax; ++i) {
        std::string t; if (i < static_cast<int>(h.user.size())) { t = h.user[i].name + ";"; for (int k = 0; k < kHudN; ++k) { if (k) t += ','; t += n(h.user[i].tgt[k]); } }
        setKey("VoiceChat", "x_hud_u" + n(i), t);
    }
}
template <typename Flag, typename Num, typename KeyOk>
static void HudLoad(Flag flag, Num num, KeyOk keyOk) {
    HudCfg& h = Ex.hud; h = HudCfg();
    h.on = flag("x_hud_on", false); h.preset = num("x_hud_preset", -1, -1, 100); h.streamerHides = flag("x_hud_streamer", false); h.log = flag("x_hud_log", false); h.level = num("x_hud_level", 0, 0, 2);
    h.keyMaster = keyOk(num("x_hud_key_master", 0, 0, 2047)); h.keyCycle = keyOk(num("x_hud_key_cycle", 0, 0, 2047)); h.keyDump = keyOk(num("x_hud_key_dump", 0, 0, 2047)); h.checkedBuild = getValue("VoiceChat", "x_hud_build", "");
    { std::string t = getValue("VoiceChat", "x_hud_tgt", ""); size_t p = 0; for (int i = 0; i < kHudN && p <= t.size(); ++i) { size_t q = t.find(',', p); if (q == std::string::npos) q = t.size(); const int v = std::atoi(t.substr(p, q - p).c_str()); h.tgt[i] = v < 0 ? 0 : v > 5 ? 0 : v; p = q + 1; } }
    h.otherDir = getValue("VoiceChat", "x_hud_other_dir", "").substr(0, 260);
    if (getValue("VoiceChat", "x_hud_other_v", "") == "2") {   // the list: on|name|note;on|name|note (no ';' or '|' inside the texts: they are replaced when typed)
        const std::string t = getValue("VoiceChat", "x_hud_other", ""); size_t p = 0;
        while (p <= t.size() && static_cast<int>(h.other.size()) < kHudCust) { size_t q = t.find(';', p); if (q == std::string::npos) q = t.size(); const std::string e = t.substr(p, q - p); p = q + 1;
            const size_t a = e.find('|'); const size_t c = a == std::string::npos ? a : e.find('|', a + 1); if (a == std::string::npos || c == std::string::npos) { if (q >= t.size()) break; continue; }
            HudOther o; o.on = e.substr(0, a) == "1"; o.name = e.substr(a + 1, c - a - 1).substr(0, 80); o.note = e.substr(c + 1).substr(0, 80); if (!o.name.empty()) h.other.push_back(o); if (q >= t.size()) break; }
    } else {   // an older build: the four free names
        for (int i = 0; i < 4; ++i) { HudOther o; o.name = getValue("VoiceChat", "x_hud_cn" + std::to_string(i), "").substr(0, 60); o.on = flag(("x_hud_co" + std::to_string(i)).c_str(), false); if (!o.name.empty()) h.other.push_back(o); }
    }
    for (int i = 0; i < kHudUserMax; ++i) {
        const std::string t = getValue("VoiceChat", "x_hud_u" + std::to_string(i), ""); const size_t sc = t.find(';'); if (sc == std::string::npos || sc == 0) continue;
        HudUserPreset u; u.name = t.substr(0, sc).substr(0, 24); size_t p = sc + 1;
        for (int k = 0; k < kHudN && p <= t.size(); ++k) { size_t q = t.find(',', p); if (q == std::string::npos) q = t.size(); const int v = std::atoi(t.substr(p, q - p).c_str()); u.tgt[k] = v < 0 || v > 5 ? 0 : v; p = q + 1; }
        h.user.push_back(u);
    }
    if (h.preset >= 10 && h.preset - 10 >= static_cast<int>(h.user.size())) h.preset = -1;
}
static void StageSave() {
    const StageCfg& s = Ex.stg; const auto b = [](bool v) { return v ? "true" : "false"; }; const auto n = [](int v) { return std::to_string(v); };
    setKey("VoiceChat", "x_stl_on", b(s.on)); setKey("VoiceChat", "x_stl_when", n(s.when)); setKey("VoiceChat", "x_stl_label", b(s.box.on)); setKey("VoiceChat", "x_stl_hold", n(s.hold)); setKey("VoiceChat", "x_stl_live", b(s.liveDrag)); setKey("VoiceChat", "x_stl_keyfmt", "2");
    { const OvCfg& o = s.box; const std::string p = "x_stl_box"; setKey("VoiceChat", p + "_x", n(o.x)); setKey("VoiceChat", p + "_y", n(o.y)); setKey("VoiceChat", p + "_size", n(o.size)); setKey("VoiceChat", p + "_alpha", n(o.alpha)); setKey("VoiceChat", p + "_col", n(o.col)); setKey("VoiceChat", p + "_bg", n(o.bg)); setKey("VoiceChat", p + "_bg_alpha", n(o.bgAlpha)); setKey("VoiceChat", p + "_round", n(o.round)); setKey("VoiceChat", p + "_border", b(o.border)); setKey("VoiceChat", p + "_border_col", n(o.borderCol)); setKey("VoiceChat", p + "_drag", b(o.drag)); setKey("VoiceChat", p + "_pin", b(o.pin)); setKey("VoiceChat", p + "_w", n(o.w)); setKey("VoiceChat", p + "_fnt", n(o.fstyle)); setKey("VoiceChat", p + "_layout", n(o.layout)); setKey("VoiceChat", p + "_align", n(o.align)); }
    setKey("VoiceChat", "x_stl_panel", b(s.panel));
    setKey("VoiceChat", "x_stl_key_random", n(s.keyRandom)); setKey("VoiceChat", "x_stl_key_on", n(s.keyOn)); setKey("VoiceChat", "x_stl_pad_on", n(static_cast<int>(s.padOn))); setKey("VoiceChat", "x_stl_pad_next", n(static_cast<int>(s.padNext))); setKey("VoiceChat", "x_stl_pad_native", n(static_cast<int>(s.padNative))); setKey("VoiceChat", "x_stl_pad_random", n(static_cast<int>(s.padRandom)));
    setKey("VoiceChat", "x_stl_key", n(s.key)); setKey("VoiceChat", "x_stl_key_native", n(s.keyNative));
    std::string data;   // stages ';' -> header ',' fields, looks '/' -> fields '|'
    for (const auto& [num, e] : s.stages) {
        bool any = false; for (const auto& l : e.look) any = any || l.used;
        if (!any && e.chosen == 0 && e.chance == 50 && e.name.empty()) continue;
        if (!data.empty()) data += ';';
        data += n(num) + "," + n(e.chosen) + "," + n(e.chance) + "," + StageCleanName(e.name);
        for (int i = 0; i < 10; ++i) { const StageLookCfg& l = e.look[i]; if (!l.used) continue;
            data += "/" + n(i) + "|" + StageCleanName(l.name) + "|" + n(l.tint[0]) + "|" + n(l.tint[1]) + "|" + n(l.tint[2]) + "|" + n(l.bright) + "|" + n(l.fog) + "|" + (l.fogCol ? "1" : "0") + "|" + n(l.fogRgb[0]) + "|" + n(l.fogRgb[1]) + "|" + n(l.fogRgb[2]) + "|" + (l.pool ? "1" : "0") + "|" + (l.fxOn ? "1" : "0") + "|" + n(l.fx) + "|" + n(l.fxAmt) + "|" + n(l.fxSpd); }
    }
    setKey("VoiceChat", "x_stl_data", data);
    std::string map; for (const auto& [sel, st] : s.learned) { if (!map.empty()) map += ','; map += n(sel) + ":" + n(st); }
    setKey("VoiceChat", "x_stl_map", map);
    setKey("VoiceChat", "x_stl_modsdir", s.modsDir);
    { std::string mn; for (const auto& [id, nm] : s.modNames) { std::string c2 = nm; for (char& ch : c2) if (ch == ',' || ch == ':') ch = '_'; if (!mn.empty()) mn += ','; mn += n(id) + ":" + c2; } setKey("VoiceChat", "x_stl_mods", mn); }
    { std::string ml; for (const auto& [id, nm] : s.modLabel) { std::string c2 = nm; for (char& ch : c2) if (ch == ',' || ch == ':') ch = '_'; if (!ml.empty()) ml += ','; ml += n(id) + ":" + c2; } setKey("VoiceChat", "x_stl_modlbl", ml); }
    { std::string ms; for (const auto& [id, sel] : s.modSel) { if (!ms.empty()) ms += ','; ms += n(id) + ":" + n(sel); } setKey("VoiceChat", "x_stl_modsel", ms); }
    { std::string hw; for (const auto& [sel, h] : s.how) { if (!hw.empty()) hw += ','; hw += n(sel) + ":" + n(h); } setKey("VoiceChat", "x_stl_how", hw); }
    std::string seen; for (int st : s.seen) { if (!seen.empty()) seen += ','; seen += n(st); }
    setKey("VoiceChat", "x_stl_seen", seen);
}
template <typename Flag, typename Num, typename KeyOk>
static void StageLoad(Flag flag, Num num, KeyOk keyOk) {
    StageCfg& s = Ex.stg; s = StageCfg();
    s.on = flag("x_stl_on", false); s.when = num("x_stl_when", 0, 0, 2); s.box.on = flag("x_stl_label", true); s.hold = num("x_stl_hold", 8, 2, 30); s.liveDrag = flag("x_stl_live", false);
    { OvCfg& o = s.box; const OvCfg d = s.box; const std::string p = "x_stl_box"; o.x = num(p + "_x", d.x, 0, 100); o.y = num(p + "_y", d.y, 0, 95); o.size = num(p + "_size", d.size, 50, 400); o.alpha = num(p + "_alpha", d.alpha, 10, 100); o.col = num(p + "_col", d.col, 0, 0xFFFFFF); o.bg = num(p + "_bg", d.bg, 0, 0xFFFFFF); o.bgAlpha = num(p + "_bg_alpha", d.bgAlpha, 0, 100); o.round = num(p + "_round", d.round, 0, 30); o.border = flag((p + "_border").c_str(), d.border); o.borderCol = num(p + "_border_col", d.borderCol, 0, 0xFFFFFF); o.drag = flag((p + "_drag").c_str(), d.drag); o.pin = flag((p + "_pin").c_str(), d.pin); o.w = num(p + "_w", d.w, 0, 100); o.fstyle = num(p + "_fnt", d.fstyle, 0, 40); o.layout = num(p + "_layout", d.layout, 0, 2); o.align = num(p + "_align", d.align, 0, 2); }
    s.panel = flag("x_stl_panel", true);
    s.keyRandom = keyOk(num("x_stl_key_random", 0, 0, 2047)); s.keyOn = keyOk(num("x_stl_key_on", 0, 0, 2047)); s.padOn = static_cast<unsigned>(num("x_stl_pad_on", 0, 0, 0x3FFFF)); s.padNext = static_cast<unsigned>(num("x_stl_pad_next", 0, 0, 0x3FFFF)); s.padNative = static_cast<unsigned>(num("x_stl_pad_native", 0, 0, 0x3FFFF)); s.padRandom = static_cast<unsigned>(num("x_stl_pad_random", 0, 0, 0x3FFFF));
    s.key = keyOk(num("x_stl_key", 0, 0, 2047)); s.keyNative = keyOk(num("x_stl_key_native", 0, 0, 2047));
    for (const std::string& st : StageSplit(getValue("VoiceChat", "x_stl_data", ""), ';')) {
        const auto parts = StageSplit(st, '/'); if (parts.empty()) continue;
        const auto h = StageSplit(parts[0], ','); if (h.size() < 3) continue;
        const int stage = StageInt(h[0], 0, 0, 100000000); if (stage <= 0) continue;
        StageEntry& e = s.stages[stage]; e.chosen = StageInt(h[1], 0, -1, 10); e.chance = StageInt(h[2], 50, 0, 100); if (h.size() > 3) e.name = StageCleanName(h[3]);
        for (size_t k = 1; k < parts.size(); ++k) {
            const auto f = StageSplit(parts[k], '|'); if (f.size() < 12) continue;
            const int slot = StageInt(f[0], -1, -1, 9); if (slot < 0) continue;
            StageLookCfg& l = e.look[slot]; l.used = true; l.name = StageCleanName(f[1]);
            for (int c = 0; c < 3; ++c) l.tint[c] = StageInt(f[2 + c], 100, 0, 300);
            l.bright = StageInt(f[5], 100, 10, 400); l.fog = StageInt(f[6], 100, 0, 500); l.fogCol = f[7] == "1";
            for (int c = 0; c < 3; ++c) l.fogRgb[c] = StageInt(f[8 + c], 128, 0, 255);
            l.pool = f[11] != "0";
            if (f.size() >= 16) { l.fxOn = f[12] == "1"; l.fx = StageInt(f[13], 1, 1, 3); l.fxAmt = StageInt(f[14], 30, 5, 80); l.fxSpd = StageInt(f[15], 1, 0, 2); }
        }
        if (e.chosen > 0 && !e.look[e.chosen - 1].used) e.chosen = 0;
    }
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_map", ""), ',')) { const auto kv = StageSplit(p, ':'); if (kv.size() == 2) { const int a = StageInt(kv[0], -1, 0, 254), c = StageInt(kv[1], 0, 0, 999); if (a >= 0 && c > 0) s.learned[a] = c; } }
    s.modsDir = getValue("VoiceChat", "x_stl_modsdir", "");
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_modlbl", ""), ',')) { const auto kv = StageSplit(p, ':'); if (kv.size() == 2) { const int a = StageInt(kv[0], 0, 0, 900); if (a > 0 && !kv[1].empty()) s.modLabel[a] = kv[1].substr(0, 40); } }
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_modsel", ""), ',')) { const auto kv = StageSplit(p, ':'); if (kv.size() == 2) { const int a = StageInt(kv[0], 0, 0, 900), b = StageInt(kv[1], -1, 0, 400); if (a > 0 && b >= 0) s.modSel[a] = b; } }
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_mods", ""), ',')) { const auto kv = StageSplit(p, ':'); if (kv.size() == 2) { const int a = StageInt(kv[0], 0, 0, 900); if (a > 0 && !kv[1].empty()) s.modNames[a] = kv[1].substr(0, 60); } }
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_how", ""), ',')) { const auto kv = StageSplit(p, ':'); if (kv.size() == 2) { const int a = StageInt(kv[0], -1, 0, 254), c = StageInt(kv[1], 0, 0, 9); if (a >= 0 && c > 0) s.how[a] = c; } }
    if (s.box.x == 50 && s.box.y == 62) { s.box.x = 86; s.box.y = 4; }   // the old default place (middle, low): the prompt now starts top right, under or above other prompts
    for (const std::string& p : StageSplit(getValue("VoiceChat", "x_stl_seen", ""), ',')) { const int c = StageInt(p, 0, 0, 3000); if (c > 0) s.seen.insert(c); }
    if (getValue("VoiceChat", "x_stl_keyfmt", "") != "2") {   // builds before 231 kept looks under the loaded stage number: move them under 100 + the stage select number (1000 + n when that number is not known)
        const auto conv = [&](int n) { for (const auto& [sel, st] : s.learned) if (st == n) return 100 + sel; return 1000 + n; };
        std::map<int, StageEntry> ns; for (auto& [k, e] : s.stages) { if (k >= 100) { ns[k] = std::move(e); continue; } ns[conv(k)] = std::move(e); }
        s.stages = std::move(ns); std::set<int> nseen; for (int k : s.seen) nseen.insert(k >= 100 ? k : conv(k)); s.seen = std::move(nseen);
    }
}
static void ExtrasSave() {
    const auto b = [](bool v) { return v ? "true" : "false"; };
    const auto n = [](int v) { return std::to_string(v); };
    setKey("VoiceChat", "x_voice_memory", b(Ex.voiceMemory));
    setKey("VoiceChat", "x_key_mute_self", n(Ex.muteSelfKey));
    setKey("VoiceChat", "x_key_mute_opp", n(Ex.muteOppKey));
    setKey("VoiceChat", "x_key_chat_v2", n(Ex.chatKey));
    setKey("VoiceChat", "x_opp_input", b(Ex.oppInput)); setKey("VoiceChat", "x_opp_other", b(Ex.oppOther)); setKey("VoiceChat", "x_input_style", n(Ex.inputStyle)); setKey("VoiceChat", "x_opp_style", n(Ex.oppStyle)); setKey("VoiceChat", "x_opp_block", b(Ex.oppBlock));
    setKey("VoiceChat", "x_opp_x", n(Ex.oppX)); setKey("VoiceChat", "x_opp_y", n(Ex.oppY)); setKey("VoiceChat", "x_opp_size", n(Ex.oppSize));
    setKey("VoiceChat", "x_opp_alpha", n(Ex.oppAlpha)); setKey("VoiceChat", "x_opp_msg_seconds", n(Ex.oppMsgSeconds)); setKey("VoiceChat", "x_input_scan", n(Ex.scanSeconds)); setKey("VoiceChat", "x_opp_recheck", b(Ex.oppRecheck));
    setKey("VoiceChat", "x_key_mute_others", n(Ex.muteOthersKey)); setKey("VoiceChat", "x_key_latency", n(Ex.latencyKey));
    setKey("VoiceChat", "x_input_other", b(Ex.inputOther)); setKey("VoiceChat", "x_input_device", n(Ex.inputDevice));
    setKey("VoiceChat", "x_speak_tiles_v2", b(Ex.speakTiles)); setKey("VoiceChat", "x_speak_self_v2", b(Ex.speakSelf));
    setKey("VoiceChat", "x_lobby_popup", b(Ex.lobbyPopup));
    setKey("VoiceChat", "x_speak_x", n(Ex.speakX)); setKey("VoiceChat", "x_speak_y", n(Ex.speakY)); setKey("VoiceChat", "x_speak_size", n(Ex.speakSize));
    setKey("VoiceChat", "x_chat_on", b(Ex.chat));
    setKey("VoiceChat", "x_chat_x", n(Ex.chatX)); setKey("VoiceChat", "x_chat_y", n(Ex.chatY));
    setKey("VoiceChat", "x_chat_font", n(Ex.chatFont)); setKey("VoiceChat", "x_chat_style", n(Ex.chatStyle));
    setKey("VoiceChat", "x_eng_start", n(Ex.engStart)); setKey("VoiceChat", "x_guide_dir", Ex.guideDir); setKey("VoiceChat", "x_guide_src", Ex.guideSrc); setKey("VoiceChat", "x_guide_build", Ex.guideBuild); setKey("VoiceChat", "x_uc_auto", b(Ex.ucAuto)); setKey("VoiceChat", "x_con_log", b(Ex.conLog)); setKey("VoiceChat", "x_con_on", b(Ex.conOn)); setKey("VoiceChat", "x_logs_auto", n(Ex.logsAuto)); setKey("VoiceChat", "x_zip_mode", n(Ex.zipMode));
    setKey("VoiceChat", "x_save_notice", n(Ex.saveNotice)); setKey("VoiceChat", "x_exact_rounds", n(Ex.rcMode)); setKey("VoiceChat", "x_ov_font", n(Ex.ovFont)); setKey("VoiceChat", "x_ov_fstyle", n(Ex.ovFontStyle)); setKey("VoiceChat", "x_lab_on", b(Ex.labOn)); setKey("VoiceChat", "x_lab_write_mode", n(Ex.labWriteMode)); setKey("VoiceChat", "x_off_every", n(Ex.offEvery)); setKey("VoiceChat", "x_game_stamp", Ex.gameStamp); setKey("VoiceChat", "x_upd_ignore", Ex.updIgnore); setKey("VoiceChat", "x_try_old_addr", b(Ex.tryOld)); setKey("VoiceChat", "x_id_auto", b(Ex.idAuto)); setKey("VoiceChat", "x_al_toast", b(Ex.alToast)); setKey("VoiceChat", "x_off_warned", Ex.offWarned); setKey("VoiceChat", "x_watch_warned", Ex.watchWarned); setKey("VoiceChat", "x_lab_key_apply", n(Ex.labKeyApply)); setKey("VoiceChat", "x_lab_key_undo", n(Ex.labKeyUndo)); setKey("VoiceChat", "x_lab_keep", n(Ex.labKeep)); setKey("VoiceChat", "x_lab_lines", n(Ex.labLines)); setKey("VoiceChat", "x_lab_key_lines", n(Ex.labKeyLines)); setKey("VoiceChat", "x_key_block_km", n(Ex.keyBlockKM)); setKey("VoiceChat", "x_key_streamer", n(Ex.keyStreamer)); setKey("VoiceChat", "x_key_full", n(Ex.keyFull)); setKey("VoiceChat", "x_key_size_up", n(Ex.keySizeUp)); setKey("VoiceChat", "x_key_size_dn", n(Ex.keySizeDn)); setKey("VoiceChat", "x_win_remember", b(Ex.rememberWin)); setKey("VoiceChat", "x_win_w", n(Ex.winW)); setKey("VoiceChat", "x_win_h", n(Ex.winH)); setKey("VoiceChat", "x_win_x", n(Ex.winX)); setKey("VoiceChat", "x_win_y", n(Ex.winY)); setKey("VoiceChat", "x_pin_header", b(Ex.pinHeader)); setKey("VoiceChat", "x_key_block_pads", n(Ex.keyBlockPads)); setKey("VoiceChat", "x_lab_watch_note", b(Ex.labWatchNote)); setKey("VoiceChat", "x_lab_auto2", n(Ex.labAuto)); setKey("VoiceChat", "x_tbl_h", n(Ex.tblH)); setKey("VoiceChat", "x_lab_online", n(Ex.labOnline)); setKey("VoiceChat", "x_lab_key_rec", n(Ex.labKeyRec)); setKey("VoiceChat", "x_lab_key_n1", n(Ex.labKeyN1)); setKey("VoiceChat", "x_lab_key_n2", n(Ex.labKeyN2)); setKey("VoiceChat", "x_lab_key_n3", n(Ex.labKeyN3)); setKey("VoiceChat", "x_lab_key_n4", n(Ex.labKeyN4)); setKey("VoiceChat", "x_lab_key_mark", n(Ex.labKeyMark)); setKey("VoiceChat", "x_chat_transparency_v3", n(Ex.chatTransparency)); setKey("VoiceChat", "x_chat_seconds", n(Ex.chatSeconds)); setKey("VoiceChat", "x_chat_block_mode", n(Ex.chatBlockMode)); setKey("VoiceChat", "x_chat_idle", n(Ex.chatIdle)); setKey("VoiceChat", "x_chat_never", b(Ex.chatNever)); setKey("VoiceChat", "x_chat_prompt_v2", b(Ex.chatPrompt)); setKey("VoiceChat", "x_key_chat_mute", n(Ex.textMuteKey)); setKey("VoiceChat", "x_key_text_mine", n(Ex.textMineKey)); setKey("VoiceChat", "x_key_text_others", n(Ex.textOthersKey)); setKey("VoiceChat", "x_key_text_opp", n(Ex.textOppKey)); setKey("VoiceChat", "x_part_hidden", n(Ex.partHidden)); setKey("VoiceChat", "x_part_fit", b(Ex.partFit)); setKey("VoiceChat", "x_chat_box_size", n(Ex.chatBoxSize)); setKey("VoiceChat", "x_text_mute_reminder", b(Ex.textMuteReminder)); setKey("VoiceChat", "x_tile_always", b(Ex.tileAlways)); setKey("VoiceChat", "x_diag_slow", b(Ex.diagSlow)); setKey("VoiceChat", "x_diag_input", b(Ex.diagInput));
    setKey("VoiceChat", "x_chat_border", b(Ex.chatBorder));
    setKey("VoiceChat", "x_chatlog_on", b(Ex.clOn)); setKey("VoiceChat", "x_chatlog_self", b(Ex.clSelf)); setKey("VoiceChat", "x_chatlog_console", b(Ex.clConsole)); setKey("VoiceChat", "x_chatlog_consoleV", "2"); setKey("VoiceChat", "x_chat_nosave", b(Ex.clNoSave)); setKey("VoiceChat", "x_chatlog_dir", Ex.clDir);
    setKey("VoiceChat", "x_chat_prev_keep", b(Ex.chatPrevKeep)); setKey("VoiceChat", "x_live_on", b(Ex.liveChat)); setKey("VoiceChat", "x_live_names", b(Ex.liveNames)); setKey("VoiceChat", "x_live_outline", b(Ex.liveOutline)); setKey("VoiceChat", "x_live_draggame", b(Ex.liveDragGame));
    setKey("VoiceChat", "x_live_max", n(Ex.liveMax)); setKey("VoiceChat", "x_live_fade", n(Ex.liveFade)); setKey("VoiceChat", "x_live_dir_mode", n(Ex.liveDir)); setKey("VoiceChat", "x_live_w", n(Ex.liveW)); setKey("VoiceChat", "x_live_font", n(Ex.liveFont));
    setKey("VoiceChat", "x_live_bg", n(Ex.liveBg)); setKey("VoiceChat", "x_live_drag", n(Ex.liveDrag)); setKey("VoiceChat", "x_live_x", n(Ex.liveX)); setKey("VoiceChat", "x_live_y", n(Ex.liveY)); setKey("VoiceChat", "x_lw_icon", b(Ex.lwIcon)); setKey("VoiceChat", "x_pw_icon", b(Ex.pwIcon)); setKey("VoiceChat", "x_pop_off", n(Ex.popOff)); setKey("VoiceChat", "x_key_pop", n(Ex.popKey)); setKey("VoiceChat", "x_key_proc", n(Ex.procKey)); setKey("VoiceChat", "x_key_proc_heavy", n(Ex.procHeavyKey)); setKey("VoiceChat", "x_key_logsoff", n(Ex.logsOffKey)); setKey("VoiceChat", "x_bb_on", b(Ex.bbOn)); setKey("VoiceChat", "x_lw_notice", b(Ex.lwNotice)); setKey("VoiceChat", "x_key_logson", n(Ex.logsOnKey)); setKey("VoiceChat", "x_key_mark", n(Ex.markKey)); setKey("VoiceChat", "x_lw_autooff", n(Ex.lwAutoMin)); setKey("VoiceChat", "x_key_live", n(Ex.liveKey));
    { const char* lc[] = {"r", "g", "b"}; for (int i = 0; i < 3; ++i) { setKey("VoiceChat", std::string("x_live_me_") + lc[i], n(Ex.liveMeCol[i])); setKey("VoiceChat", std::string("x_live_opp_") + lc[i], n(Ex.liveOppCol[i])); setKey("VoiceChat", std::string("x_live_text_") + lc[i], n(Ex.liveTextCol[i])); } } setKey("VoiceChat", "x_chatlog_words", n(Ex.clWords)); setKey("VoiceChat", "x_chatlog_max", n(Ex.clMax)); setKey("VoiceChat", "x_chatlog_nolimit", b(Ex.clNoLimit)); setKey("VoiceChat", "x_chatlog_diag", b(Ex.clDiag)); setKey("VoiceChat", "x_chatlog_sort", n(Ex.clSort));
    setKey("VoiceChat", "x_cf_on", b(Ex.cfOn)); setKey("VoiceChat", "x_cf_builtin", b(Ex.cfBuiltin)); setKey("VoiceChat", "x_cf_tricks", b(Ex.cfTricks)); setKey("VoiceChat", "x_cf_inside", b(Ex.cfInside)); setKey("VoiceChat", "x_cf_screen", b(Ex.cfScreen)); setKey("VoiceChat", "x_cf_logs", b(Ex.cfLogs)); setKey("VoiceChat", "x_cf_mine", b(Ex.cfMine));
    setKey("VoiceChat", "x_cf_players", Ex.cfPlayers); setKey("VoiceChat", "x_cf_streamer", n(Ex.cfStreamer)); setKey("VoiceChat", "x_cf_style", n(Ex.cfStyle)); setKey("VoiceChat", "x_cf_custom", Ex.cfCustom); setKey("VoiceChat", "x_cf_allow", Ex.cfAllow);
    const char* ch[] = {"r", "g", "b"};
    for (int i = 0; i < 3; ++i) {
        setKey("VoiceChat", std::string("x_chat_bg_") + ch[i], n(Ex.chatBg[i]));
        setKey("VoiceChat", std::string("x_chat_border_") + ch[i], n(Ex.chatBorderCol[i]));
        setKey("VoiceChat", std::string("x_chat_text_") + ch[i], n(Ex.chatTextCol[i]));
    }
    setKey("VoiceChat", "x_net_mode", n(Ex.netMode)); setKey("VoiceChat", "x_net_seconds", n(Ex.netSeconds));
    setKey("VoiceChat", "x_net_x", n(Ex.netX)); setKey("VoiceChat", "x_net_y", n(Ex.netY));
    setKey("VoiceChat", "x_net_history", b(Ex.netHistory)); setKey("VoiceChat", "x_relay_info", b(Ex.relayInfo));
    setKey("VoiceChat", "x_share_allow", b(Ex.shareAllow)); setKey("VoiceChat", "x_share_friends", b(Ex.shareFriendsOnly)); setKey("VoiceChat", "x_share_blocked", Ex.shareBlocked); setKey("VoiceChat", "x_net_grade", b(Ex.netGrade)); setKey("VoiceChat", "x_net_bad_popup", b(Ex.netBadPopup)); setKey("VoiceChat", "x_net_summary", b(Ex.netSummary)); setKey("VoiceChat", "x_pre_warn", b(Ex.preWarn)); setKey("VoiceChat", "x_warn_ping", n(Ex.warnPing)); setKey("VoiceChat", "x_warn_loss", n(Ex.warnLoss));
    setKey("VoiceChat", "x_mode_presets", b(Ex.modePresets));
    for (int i = 0; i < 3; ++i) setKey("VoiceChat", "x_mode_slot_" + std::to_string(i), n(Ex.modeSlot[i]));
    for (int i = 0; i < 3; ++i) setKey("VoiceChat", "x_mode_name_" + std::to_string(i), Ex.modeName[i]);
    setKey("VoiceChat", "x_friends", b(Ex.friends)); setKey("VoiceChat", "x_history_v2", b(Ex.history));
    setKey("VoiceChat", "x_hist_max", n(Ex.histMax)); setKey("VoiceChat", "x_hist_nolimit", b(Ex.histNoLimit)); setKey("VoiceChat", "x_hist_dir", Ex.histDir);
    setKey("VoiceChat", "x_history_popup", b(Ex.historyPopup)); setKey("VoiceChat", "x_streamer", b(Ex.streamer));
    setKey("VoiceChat", "x_input_display", b(Ex.inputDisplay));
    setKey("VoiceChat", "x_input_x", n(Ex.inputX)); setKey("VoiceChat", "x_input_y", n(Ex.inputY));
    setKey("VoiceChat", "x_side_tile", n(Ex.sideTile)); setKey("VoiceChat", "x_side_cam", n(Ex.sideCam)); setKey("VoiceChat", "x_side_ctrl", n(Ex.sideCtrl)); setKey("VoiceChat", "x_side_score", n(Ex.sideScore)); setKey("VoiceChat", "x_side_hud", n(Ex.sideHud)); setKey("VoiceChat", "x_side_fd", n(Ex.sideFd)); setKey("VoiceChat", "x_gc_build", Ex.gcBuild); setKey("VoiceChat", "x_gc_at", std::to_string(Ex.gcAt)); setKey("VoiceChat", "x_side_custom", b(Ex.sideCustom));
    setKey("VoiceChat", "x_input_size", n(Ex.inputSize)); setKey("VoiceChat", "x_input_alpha", n(Ex.inputAlpha));
    setKey("VoiceChat", "x_update_startup", b(Ex.updateStartup)); setKey("VoiceChat", "x_update_badge", b(Ex.updateBadge)); setKey("VoiceChat", "x_update_skip", Ex.updateSkip);
    setKey("VoiceChat", "x_cam_on", b(Ex.camOn)); setKey("VoiceChat", "x_key_cam", n(Ex.camKey)); setKey("VoiceChat", "x_key_cam_mine", n(Ex.camMineKey)); setKey("VoiceChat", "x_key_cam_opp", n(Ex.camOppKey));
    setKey("VoiceChat", "x_cam_device", Ex.camDevice); setKey("VoiceChat", "x_cam_res", n(Ex.camCapRes)); setKey("VoiceChat", "x_cam_fps", n(Ex.camCapFps));
    setKey("VoiceChat", "x_cam_send_max", n(Ex.camSendMax)); setKey("VoiceChat", "x_cam_rx_max", n(Ex.camRxMax)); setKey("VoiceChat", "x_cam_auto", b(Ex.camAuto)); setKey("VoiceChat", "x_part_grey_muted", b(Ex.partGreyMuted)); setKey("VoiceChat", "x_net_log", b(Ex.netLog)); setKey("VoiceChat", "x_net_log_dir", Ex.netLogDir); setKey("VoiceChat", "x_master_file", Ex.masterFile); setKey("VoiceChat", "x_last_preset_open", n(Ex.presetOpen)); setKey("VoiceChat", "x_last_audio_log", b(Ex.audioLog)); setKey("VoiceChat", "x_last_meter_method4", n(Ex.meterMethod)); setKey("VoiceChat", "x_last_audio_log_dir", Ex.audioLogDir); setKey("VoiceChat", "x_master_zoom", n(Ex.masterZoom)); setKey("VoiceChat", "x_remember_page", b(Ex.rememberPage)); setKey("VoiceChat", "x_remember_session", b(Ex.rememberSession)); setKey("VoiceChat", "x_last_page", n(Ex.lastPage)); setKey("VoiceChat", "x_last_tab", n(Ex.lastTab)); setKey("VoiceChat", "x_cam_up_cap", n(Ex.camUpCap)); setKey("VoiceChat", "x_cam_rx_cap", n(Ex.camRxCap)); setKey("VoiceChat", "x_cam_pv_sec", n(Ex.camPvSec)); setKey("VoiceChat", "x_cam_send_fps", n(Ex.camSendFps)); setKey("VoiceChat", "x_cam_ask_fps", n(Ex.camAskFps)); setKey("VoiceChat", "x_cam_auto_style", n(Ex.camAutoStyle));
    setKey("VoiceChat", "x_web_res3", n(Ex.webRes)); setKey("VoiceChat", "x_web_fps3", n(Ex.webFps)); setKey("VoiceChat", "x_web_max", n(Ex.webMax)); setKey("VoiceChat", "x_web_key", n(Ex.webKey)); setKey("VoiceChat", "x_block_km", b(Ex.blockKM)); setKey("VoiceChat", "x_block_pads", b(Ex.blockPads)); setKey("VoiceChat", "x_web_hover_keys", b(Ex.webHoverKeys)); setKey("VoiceChat", "x_web_hover_pads", b(Ex.webHoverPads)); setKey("VoiceChat", "x_web_autostart", b(Ex.webAutoStart)); setKey("VoiceChat", "x_web_layout", Ex.webLayout); setKey("VoiceChat", "x_web_size", n(Ex.webSizePct)); setKey("VoiceChat", "x_web_remember", b(Ex.webRemember)); setKey("VoiceChat", "x_web_pos", Ex.webPos); setKey("VoiceChat", "x_web_live2", b(Ex.webLive)); setKey("VoiceChat", "x_web_keys2", b(Ex.webKeys)); setKey("VoiceChat", "x_web_key_preset2", n(Ex.webKeyPreset)); setKey("VoiceChat", "x_web_bar", b(Ex.webBar)); setKey("VoiceChat", "x_web_resize", b(Ex.webResize)); setKey("VoiceChat", "x_web_login", b(Ex.webLogin)); setKey("VoiceChat", "x_web_bar_hold", n(Ex.webBarHold)); setKey("VoiceChat", "x_web_log", b(Ex.webLog)); setKey("VoiceChat", "x_web_layer", n(Ex.webLayer)); setKey("VoiceChat", "x_web_log_dir", Ex.webLogDir); setKey("VoiceChat", "x_web_prog_mode", n(Ex.webProgMode)); setKey("VoiceChat", "x_web_prog_max", n(Ex.progMax));
    setKey("VoiceChat", "x_fov_unlimited", b(Ex.fovUnlimited)); setKey("VoiceChat", "x_cam_share", b(Ex.camShare)); setKey("VoiceChat", "x_cam_hide_opp", b(Ex.camHideOpp)); setKey("VoiceChat", "x_cam_show_mine", b(Ex.camShowMine)); setKey("VoiceChat", "x_status_box", b(Ex.statusBox)); setKey("VoiceChat", "x_cam_nomod_when", n(Ex.camNoModWhen));
    setKey("VoiceChat", "x_cam_mirror_view", b(Ex.camMirrorView)); setKey("VoiceChat", "x_cam_show_nomod_v2", b(Ex.camShowNoMod)); setKey("VoiceChat", "x_cam_allow_virtual", b(Ex.camAllowVirtual));
    setKey("VoiceChat", "x_cam_hide_name_ui", b(Ex.camHideNameUi)); setKey("VoiceChat", "x_cam_hide_name_popup", b(Ex.camHideNamePopup));
    setKey("VoiceChat", "x_cam_status_popup", b(Ex.camStatusPopup)); setKey("VoiceChat", "x_cam_lag_popup", b(Ex.camLagPopup)); setKey("VoiceChat", "x_cam_load_prompt", b(Ex.camLoadPrompt)); setKey("VoiceChat", "x_cam_found_prompt", b(Ex.camFoundPrompt)); setKey("VoiceChat", "x_cam_live_badge", b(Ex.camLiveBadge));
    setKey("VoiceChat", "x_cam_aspect", n(Ex.camAspect)); setKey("VoiceChat", "x_cam_size", n(Ex.camSize)); setKey("VoiceChat", "x_cam_alpha", n(Ex.camAlpha)); setKey("VoiceChat", "x_cam_swap", b(Ex.camSwap));
    setKey("VoiceChat", "x_cam_pos_mine", n(Ex.camPosMode)); setKey("VoiceChat", "x_cam_pos_opp", n(Ex.camOppPosMode)); setKey("VoiceChat", "x_key_cam_mark", n(Ex.camMarkKey)); setKey("VoiceChat", "x_cam_log_on", b(Ex.camLogOn)); setKey("VoiceChat", "x_cam_prev_on", b(Ex.camPrevOn)); setKey("VoiceChat", "x_cam_prev_live", b(Ex.camPrevLive)); setKey("VoiceChat", "x_cam_preview_auto", b(Ex.camPreviewAuto)); setKey("VoiceChat", "x_cam_prev_me_p2", b(Ex.camPrevMeP2)); setKey("VoiceChat", "x_tile_preview_keep", b(Ex.tilePreviewKeep)); setKey("VoiceChat", "x_cam_prev_hide_tab", b(Ex.camPrevHideOffTab)); setKey("VoiceChat", "x_cam_preview_opp_auto", b(Ex.camPreviewOppAuto)); setKey("VoiceChat", "x_cam_opp_preview_own", b(Ex.camOppPreviewOwn)); setKey("VoiceChat", "x_cam_prev_opp_own_v2", b(Ex.camPrevOppOwn)); setKey("VoiceChat", "x_cam_prev_tiles", b(Ex.camPrevTiles)); setKey("VoiceChat", "x_cam_prev_moves", b(Ex.camPrevMoves)); setKey("VoiceChat", "x_cam_prev_bg", Ex.camPrevBg); setKey("VoiceChat", "x_cam_prev_x", n(Ex.camPrevX)); setKey("VoiceChat", "x_cam_prev_y", n(Ex.camPrevY)); setKey("VoiceChat", "x_cam_prev_w", n(Ex.camPrevW)); setKey("VoiceChat", "x_cam_prev_h", n(Ex.camPrevH)); setKey("VoiceChat", "x_key_cam_qdown", n(Ex.camQualDownKey)); setKey("VoiceChat", "x_key_cam_qup", n(Ex.camQualUpKey)); setKey("VoiceChat", "x_key_cam_qpanic", n(Ex.camQualPanicKey)); setKey("VoiceChat", "x_cam_log_summary", b(Ex.camLogSummary)); setKey("VoiceChat", "x_cam_remember", b(Ex.camRemember)); setKey("VoiceChat", "x_cam_load_safe", b(Ex.camLoadSafe)); setKey("VoiceChat", "x_cam_info_on", b(Ex.camInfoOn)); setKey("VoiceChat", "x_cam_info_mode", n(Ex.camInfoMode)); setKey("VoiceChat", "x_cam_log_dir", Ex.camLogDir); setKey("VoiceChat", "x_cam_mine_x", n(Ex.camMineX)); setKey("VoiceChat", "x_cam_mine_y", n(Ex.camMineY)); setKey("VoiceChat", "x_cam_opp_x", n(Ex.camOppX)); setKey("VoiceChat", "x_cam_opp_y", n(Ex.camOppY));
    setKey("VoiceChat", "x_cam_shape", n(Ex.camShape)); setKey("VoiceChat", "x_cam_radius", n(Ex.camRadius)); setKey("VoiceChat", "x_cam_border", n(Ex.camBorder));
    setKey("VoiceChat", "x_cam_preset", n(Ex.camPreset)); setKey("VoiceChat", "x_cam_bright", n(Ex.camBright)); setKey("VoiceChat", "x_cam_contrast", n(Ex.camContrast)); setKey("VoiceChat", "x_cam_sat", n(Ex.camSat));
    setKey("VoiceChat", "x_cam_tint", n(Ex.camTint)); setKey("VoiceChat", "x_cam_vig", n(Ex.camVig)); setKey("VoiceChat", "x_cam_poster", n(Ex.camPoster)); setKey("VoiceChat", "x_cam_pixel", n(Ex.camPixel)); setKey("VoiceChat", "x_cam_blur", n(Ex.camBlur));
    setKey("VoiceChat", "x_cam_mirror_sent", b(Ex.camMirrorSent)); setKey("VoiceChat", "x_cam_rx_grey", b(Ex.camRxGrey)); setKey("VoiceChat", "x_cam_rx_pixel", n(Ex.camRxPixel));
    setKey("VoiceChat", "x_cam_opp_size", n(Ex.camOppSize));
    setKey("VoiceChat", "x_ov_mouse", n(Ex.ovMouseMode)); setKey("VoiceChat", "x_cam_count", n(Ex.camCount)); setKey("VoiceChat", "x_cam_send_count", n(Ex.camSendCount)); setKey("VoiceChat", "x_cam_watch_count", n(Ex.camWatchCount)); setKey("VoiceChat", "x_cam_multi_send", n(Ex.camMultiSend)); setKey("VoiceChat", "x_cam_multi_recv", n(Ex.camMultiRecv));
    for (int k = 0; k < 2; ++k) {   // x_cam2_* = camera 2, x_cam3_* = camera 3
        const CamExtraCfg& c = Ex.camEx[k]; const std::string p = "x_cam" + std::to_string(k + 2) + "_";
        setKey("VoiceChat", p + "dev", c.device); setKey("VoiceChat", p + "phone", b(c.allowPhone)); setKey("VoiceChat", p + "share", b(c.share)); setKey("VoiceChat", p + "show", b(c.show));
        setKey("VoiceChat", p + "mirror_view", b(c.mirrorView)); setKey("VoiceChat", p + "mirror_sent", b(c.mirrorSent)); setKey("VoiceChat", p + "pin", b(c.pin));
        setKey("VoiceChat", p + "res", n(c.capRes)); setKey("VoiceChat", p + "fps", n(c.capFps)); setKey("VoiceChat", p + "aspect", n(c.aspect)); setKey("VoiceChat", p + "size", n(c.size)); setKey("VoiceChat", p + "alpha", n(c.alpha));
        setKey("VoiceChat", p + "pos", n(c.posMode)); setKey("VoiceChat", p + "x", n(c.x)); setKey("VoiceChat", p + "y", n(c.y));
        setKey("VoiceChat", p + "bright", n(c.bright)); setKey("VoiceChat", p + "contrast", n(c.contrast)); setKey("VoiceChat", p + "sat", n(c.sat)); setKey("VoiceChat", p + "tint", n(c.tint));
        setKey("VoiceChat", p + "vig", n(c.vig)); setKey("VoiceChat", p + "poster", n(c.poster)); setKey("VoiceChat", p + "pixel", n(c.pixel)); setKey("VoiceChat", p + "blur", n(c.blur)); setKey("VoiceChat", p + "winblur", n(c.winBlur));
        setKey("VoiceChat", p + "tint_r", n(c.tintCol[0])); setKey("VoiceChat", p + "tint_g", n(c.tintCol[1])); setKey("VoiceChat", p + "tint_b", n(c.tintCol[2]));
        setKey("VoiceChat", p + "send_max", n(c.sendMax)); setKey("VoiceChat", p + "send_fps", n(c.sendFps));
        setKey("VoiceChat", p + "opp_show", b(c.oppShow)); setKey("VoiceChat", p + "opp_pin", b(c.oppPin)); setKey("VoiceChat", p + "opp_size", n(c.oppSize)); setKey("VoiceChat", p + "opp_alpha", n(c.oppAlpha));
        setKey("VoiceChat", p + "opp_pos", n(c.oppPosMode)); setKey("VoiceChat", p + "opp_x", n(c.oppX)); setKey("VoiceChat", p + "opp_y", n(c.oppY)); setKey("VoiceChat", p + "opp_blur", n(c.oppBlur));
        setKey("VoiceChat", p + "rx_max", n(c.rxMax)); setKey("VoiceChat", p + "ask_fps", n(c.askFps));
    }
    setKey("VoiceChat", "x_cam_pin_mine", b(Ex.camPinMine)); setKey("VoiceChat", "x_cam_pin_opp", b(Ex.camPinOpp)); setKey("VoiceChat", "x_cam_hover_bar", b(Ex.camHoverBar));
    setKey("VoiceChat", "x_cam_opp_alpha", n(Ex.camOppAlpha)); setKey("VoiceChat", "x_cam_layer_tiles_v2", n(Ex.camLayerTiles));
    setKey("VoiceChat", "x_cam_mine_blur", n(Ex.camMineBlur)); setKey("VoiceChat", "x_cam_opp_blur", n(Ex.camOppBlur)); setKey("VoiceChat", "x_cam_lock_blur", b(Ex.camLockBlur)); setKey("VoiceChat", "x_cam_limit_blur", b(Ex.camLimitBlur)); setKey("VoiceChat", "x_cam_blur_min", n(Ex.camBlurMin)); setKey("VoiceChat", "x_cam_blur_max", n(Ex.camBlurMax)); setKey("VoiceChat", "x_cam_layer_prompts", n(Ex.camLayerPrompts)); setKey("VoiceChat", "x_cam_layer_popups", n(Ex.camLayerPopups));
    setKey("VoiceChat", "x_cam_lock_alpha", b(Ex.camLockAlpha)); setKey("VoiceChat", "x_cam_limit_alpha", b(Ex.camLimitAlpha)); setKey("VoiceChat", "x_cam_alpha_min", n(Ex.camAlphaMin)); setKey("VoiceChat", "x_cam_alpha_max", n(Ex.camAlphaMax)); setKey("VoiceChat", "x_cam_stream_hide", b(Ex.camStreamHide)); setKey("VoiceChat", "x_cam_blur_announce", b(Ex.camBlurAnnounce));
    setKey("VoiceChat", "x_cam_rules_locked", b(Ex.camRulesLocked)); setKey("VoiceChat", "x_cam_rules_limited", b(Ex.camRulesLimited)); setKey("VoiceChat", "x_cam_rules_blurstart", b(Ex.camRulesBlurStart)); setKey("VoiceChat", "x_cam_rules_style", n(Ex.camRulesStyle)); setKey("VoiceChat", "x_cam_lock_resize", b(Ex.camLockResize)); setKey("VoiceChat", "x_cam_limit_resize", b(Ex.camLimitResize)); setKey("VoiceChat", "x_cam_limit_pct", n(Ex.camLimitPct));
    setKey("VoiceChat", "x_cam_hidden_warn", b(Ex.camHiddenWarn)); setKey("VoiceChat", "x_mic_test_auto_off", b(Ex.micTestAutoOff)); setKey("VoiceChat", "x_cam_hidden_ph", b(Ex.camHiddenPlaceholder)); setKey("VoiceChat", "x_cam_hidden_live", b(Ex.camHiddenLive));
    setKey("VoiceChat", "x_cam_blur_start", b(Ex.camBlurStart)); setKey("VoiceChat", "x_cam_opp_start_blur", b(Ex.camOppStartBlur)); setKey("VoiceChat", "x_cam_opp_start_level", n(Ex.camOppStartLevel)); setKey("VoiceChat", "x_cam_opp_start_secs", n(Ex.camOppStartSecs)); setKey("VoiceChat", "x_cam_blur_secs", n(Ex.camBlurSecs)); setKey("VoiceChat", "x_cam_block_prompt", b(Ex.camBlockPrompt)); setKey("VoiceChat", "x_cam_resize_prompt", b(Ex.camResizePrompt));
    for (int i = 0; i < 3; ++i) { setKey("VoiceChat", std::string("x_cam_border_") + (i == 0 ? "r" : i == 1 ? "g" : "b"), n(Ex.camBorderCol[i])); setKey("VoiceChat", std::string("x_cam_tint_") + (i == 0 ? "r" : i == 1 ? "g" : "b"), n(Ex.camTintCol[i])); }
    setKey("VoiceChat", "x_lounge_limit", b(Ex.loungeLimit)); setKey("VoiceChat", "x_lounge_radius", n(Ex.loungeRadius)); setKey("VoiceChat", "x_lounge_fade", n(Ex.loungeFade)); setKey("VoiceChat", "x_lounge_edge", n(Ex.loungeEdge)); setKey("VoiceChat", "x_lounge_friends", b(Ex.loungeFriends)); setKey("VoiceChat", "x_lounge_show_dist", b(Ex.loungeShowDist)); setKey("VoiceChat", "x_lounge_range_popup", b(Ex.loungeRangePopup)); setKey("VoiceChat", "x_key_lounge", n(Ex.loungeKey));
    {   // GRAPHICS chapter
        const GfxCfg& g = Ex.gfx;
        setKey("VoiceChat", "x_gfx_on", b(g.on)); setKey("VoiceChat", "x_gfx_look", n(g.look)); setKey("VoiceChat", "x_gfx_bright", n(g.bright)); setKey("VoiceChat", "x_gfx_contrast", n(g.contrast)); setKey("VoiceChat", "x_gfx_sat", n(g.sat));
        setKey("VoiceChat", "x_gfx_gamma", n(g.gamma)); setKey("VoiceChat", "x_gfx_warm", n(g.warm)); setKey("VoiceChat", "x_gfx_tint", n(g.tint)); setKey("VoiceChat", "x_gfx_sharp", n(g.sharp)); setKey("VoiceChat", "x_gfx_vig", n(g.vig));
        setKey("VoiceChat", "x_gfx_vig_soft", n(g.vigSoft)); setKey("VoiceChat", "x_gfx_grain", n(g.grain)); setKey("VoiceChat", "x_gfx_scan", n(g.scan)); setKey("VoiceChat", "x_gfx_bars", n(g.bars));
        setKey("VoiceChat", "x_gfx_cb", n(g.cb)); setKey("VoiceChat", "x_gfx_cb_str", n(g.cbStr)); setKey("VoiceChat", "x_gfx_split", b(g.split)); setKey("VoiceChat", "x_gfx_split_pos", n(g.splitPos));
        setKey("VoiceChat", "x_gfx_fps_cap", n(g.fpsCap)); setKey("VoiceChat", "x_gfx_fps_show", b(g.fpsShow)); setKey("VoiceChat", "x_gfx_fps_corner", n(g.fpsCorner)); setKey("VoiceChat", "x_gfx_graph", b(g.graph));
        setKey("VoiceChat", "x_gfx_key", n(g.key)); setKey("VoiceChat", "x_gfx_shot_key", n(g.shotKey)); setKey("VoiceChat", "x_gfx_peek_key", n(g.peekKey)); setKey("VoiceChat", "x_gfx_next_key", n(g.nextKey));
        setKey("VoiceChat", "x_gfx_strength", n(g.strength)); setKey("VoiceChat", "x_gfx_vibrance", n(g.vibrance)); setKey("VoiceChat", "x_gfx_hue", n(g.hue)); setKey("VoiceChat", "x_gfx_shadows", n(g.shadows)); setKey("VoiceChat", "x_gfx_highlights", n(g.highlights));
        setKey("VoiceChat", "x_gfx_black", n(g.blackPt)); setKey("VoiceChat", "x_gfx_white", n(g.whitePt)); setKey("VoiceChat", "x_gfx_gain_r", n(g.gainR)); setKey("VoiceChat", "x_gfx_gain_g", n(g.gainG)); setKey("VoiceChat", "x_gfx_gain_b", n(g.gainB)); setKey("VoiceChat", "x_gfx_fade", n(g.fade));
        setKey("VoiceChat", "x_gfx_tone", n(g.tone)); setKey("VoiceChat", "x_gfx_tone_str", n(g.toneStr)); setKey("VoiceChat", "x_gfx_duo_a", n(g.duoA)); setKey("VoiceChat", "x_gfx_duo_b", n(g.duoB));
        setKey("VoiceChat", "x_gfx_chroma", n(g.chroma)); setKey("VoiceChat", "x_gfx_pixel", n(g.pixel)); setKey("VoiceChat", "x_gfx_poster", n(g.poster)); setKey("VoiceChat", "x_gfx_outline", n(g.outline)); setKey("VoiceChat", "x_gfx_vig_shape", n(g.vigShape)); setKey("VoiceChat", "x_gfx_vig_col", n(g.vigCol));
        setKey("VoiceChat", "x_gfx_zoom", n(g.zoom)); setKey("VoiceChat", "x_gfx_pan_x", n(g.panX)); setKey("VoiceChat", "x_gfx_pan_y", n(g.panY)); setKey("VoiceChat", "x_gfx_mirror", n(g.mirror));
        setKey("VoiceChat", "x_gfx_crt_curve", n(g.crtCurve)); setKey("VoiceChat", "x_gfx_crt_mask", n(g.crtMask)); setKey("VoiceChat", "x_gfx_crt_glow", n(g.crtGlow)); setKey("VoiceChat", "x_gfx_wobble", n(g.wobble)); setKey("VoiceChat", "x_gfx_flicker", n(g.flicker)); setKey("VoiceChat", "x_gfx_pulse", n(g.pulse));
        setKey("VoiceChat", "x_gfx_mono_amt", n(g.monoAmt)); setKey("VoiceChat", "x_gfx_mono_r", n(g.monoR)); setKey("VoiceChat", "x_gfx_mono_g", n(g.monoG)); setKey("VoiceChat", "x_gfx_mono_b", n(g.monoB)); setKey("VoiceChat", "x_gfx_mono_preset", n(g.monoPreset));
        setKey("VoiceChat", "x_gfx_cb_sim", n(g.cbSim)); setKey("VoiceChat", "x_gfx_cb_sim_str", n(g.cbSimStr));
        setKey("VoiceChat", "x_gfx_gm_amt", n(g.gmAmt)); setKey("VoiceChat", "x_gfx_gm_mid", n(g.gmMid)); setKey("VoiceChat", "x_gfx_gm_preset", n(g.gmPreset)); setKey("VoiceChat", "x_gfx_gm_a", n(g.gmA)); setKey("VoiceChat", "x_gfx_gm_b", n(g.gmB)); setKey("VoiceChat", "x_gfx_gm_c", n(g.gmC));
        setKey("VoiceChat", "x_gfx_st_amt", n(g.stAmt)); setKey("VoiceChat", "x_gfx_st_bal", n(g.stBal)); setKey("VoiceChat", "x_gfx_st_sh", n(g.stSh)); setKey("VoiceChat", "x_gfx_st_hi", n(g.stHi)); setKey("VoiceChat", "x_gfx_dither", n(g.dither));
        setKey("VoiceChat", "x_gfx_blur_soft", n(g.blurSoft)); setKey("VoiceChat", "x_gfx_blur_size", n(g.blurSize)); setKey("VoiceChat", "x_gfx_clarity", n(g.clarity)); setKey("VoiceChat", "x_gfx_glow", n(g.glow)); setKey("VoiceChat", "x_gfx_glow_thr", n(g.glowThr));
        setKey("VoiceChat", "x_gfx_lut_amt", n(g.lutAmt)); setKey("VoiceChat", "x_gfx_lut_file_dir", g.lutFile); setKey("VoiceChat", "x_gfx_smooth", b(g.smooth));
        setKey("VoiceChat", "x_gfx_guides", b(g.guides)); setKey("VoiceChat", "x_gfx_g_thirds", b(g.gThirds)); setKey("VoiceChat", "x_gfx_g_cross", b(g.gCross)); setKey("VoiceChat", "x_gfx_g_dot", b(g.gDot)); setKey("VoiceChat", "x_gfx_g_safe", b(g.gSafe));
        setKey("VoiceChat", "x_gfx_g_aspect", n(g.gAspect)); setKey("VoiceChat", "x_gfx_g_col", n(g.gCol)); setKey("VoiceChat", "x_gfx_g_alpha", n(g.gAlpha)); setKey("VoiceChat", "x_gfx_g_size", n(g.gSize)); setKey("VoiceChat", "x_gfx_g_thick", n(g.gThick));
        setKey("VoiceChat", "x_gfx_shot_fmt", n(g.shotFmt)); setKey("VoiceChat", "x_gfx_jpg_q", n(g.jpgQ)); setKey("VoiceChat", "x_gfx_shot_clip", b(g.shotClip)); setKey("VoiceChat", "x_gfx_shot_pattern", g.shotPattern); setKey("VoiceChat", "x_gfx_shot_folder_dir", g.shotDirOwn); setKey("VoiceChat", "x_gfx_shot_n_dir", n(g.shotN));
        setKey("VoiceChat", "x_gfx_log_fx", b(g.logFx)); setKey("VoiceChat", "x_gfx_log_fx_dir", g.logFxDir); setKey("VoiceChat", "x_gfx_log_frames", b(g.logFrames)); setKey("VoiceChat", "x_gfx_log_frames_dir", g.logFramesDir); setKey("VoiceChat", "x_gfx_log_setup", b(g.logSetup)); setKey("VoiceChat", "x_gfx_log_setup_dir", g.logSetupDir); setKey("VoiceChat", "x_gfx_log_eng", b(g.logEng)); setKey("VoiceChat", "x_gfx_log_eng_cnt", b(g.logEngCnt)); setKey("VoiceChat", "x_gfx_log_eng_dir", g.logEngDir);
    }
    {   // MATCHES & HISTORY and TOURNAMENT & TOOLS chapters
        const auto ov = [&](const std::string& p, const OvCfg& o) { setKey("VoiceChat", p + "_on", b(o.on)); setKey("VoiceChat", p + "_x", n(o.x)); setKey("VoiceChat", p + "_y", n(o.y)); setKey("VoiceChat", p + "_size", n(o.size)); setKey("VoiceChat", p + "_alpha", n(o.alpha)); setKey("VoiceChat", p + "_col", n(o.col)); setKey("VoiceChat", p + "_bg", n(o.bg)); setKey("VoiceChat", p + "_bg_alpha", n(o.bgAlpha)); setKey("VoiceChat", p + "_round", n(o.round)); setKey("VoiceChat", p + "_border", b(o.border)); setKey("VoiceChat", p + "_border_col", n(o.borderCol)); setKey("VoiceChat", p + "_drag2", b(o.drag)); setKey("VoiceChat", p + "_pin", b(o.pin)); setKey("VoiceChat", p + "_w", n(o.w)); setKey("VoiceChat", p + "_fnt", n(o.fstyle)); setKey("VoiceChat", p + "_layout", n(o.layout)); setKey("VoiceChat", p + "_align", n(o.align)); };
        const MhCfg& h = Ex.mh;
        setKey("VoiceChat", "x_mh_on2", b(h.on)); setKey("VoiceChat", "x_mh_rec_chars", b(h.recChars)); setKey("VoiceChat", "x_mh_rec_voice", b(h.recVoice)); setKey("VoiceChat", "x_mh_rec_name", b(h.recName)); setKey("VoiceChat", "x_mh_keep_max", n(h.keepMax)); setKey("VoiceChat", "x_mh_keep_nolimit", b(h.keepNoLimit)); setKey("VoiceChat", "x_mh_keep_days", n(h.keepDays)); setKey("VoiceChat", "x_mh_min_secs", n(h.minSecs)); setKey("VoiceChat", "x_mh_data_dir", h.dir);
        ov("x_mh_lab", h.lab); setKey("VoiceChat", "x_mh_lab_show", n(h.labShow)); setKey("VoiceChat", "x_mh_lab_secs", n(h.labSecs)); setKey("VoiceChat", "x_mh_lab_plays", b(h.labPlays)); setKey("VoiceChat", "x_mh_lab_note", b(h.labNote)); setKey("VoiceChat", "x_mh_lab_record", b(h.labRecord));
        ov("x_mh_ask", h.ask); setKey("VoiceChat", "x_mh_ask_secs", n(h.askSecs)); setKey("VoiceChat", "x_mh_key_win", n(h.keyWin)); setKey("VoiceChat", "x_mh_key_loss", n(h.keyLoss)); setKey("VoiceChat", "x_mh_auto_res", n(h.autoRes)); setKey("VoiceChat", "x_mh_key_swap", n(h.keySwapTiles)); setKey("VoiceChat", "x_mh_key_side", n(h.keySideDetect)); setKey("VoiceChat", "x_mh_key_rec", n(h.keyRec)); setKey("VoiceChat", "x_mh_key_auto", n(h.keyAuto)); setKey("VoiceChat", "x_mh_rs_log", b(h.rsLog)); setKey("VoiceChat", "x_mh_off_auto", b(h.offAuto)); setKey("VoiceChat", "x_mh_off_link", b(h.offLink)); setKey("VoiceChat", "x_mh_off_me", n(h.offMe)); setKey("VoiceChat", "x_mh_rounds_need", n(h.roundsNeed)); setKey("VoiceChat", "x_mh_rounds_learned", n(h.roundsLearned)); setKey("VoiceChat", "x_mh_key_mark", n(h.keyMark)); setKey("VoiceChat", "x_mh_key_lab", n(h.keyLab)); setKey("VoiceChat", "x_mh_live_pins", h.pins); setKey("VoiceChat", "x_mh_log", b(h.log)); setKey("VoiceChat", "x_mh_log_dir", h.logDir);
        const TtCfg& t = Ex.tt;
        setKey("VoiceChat", "x_tt_me_side", n(t.meSide)); setKey("VoiceChat", "x_tt_link_result2", b(t.linkResult)); setKey("VoiceChat", "x_tt_link_set2", b(t.linkSet)); setKey("VoiceChat", "x_tt_off_sets", b(t.offSets)); setKey("VoiceChat", "x_tt_ask_winner", b(t.askWinner)); setKey("VoiceChat", "x_tt_first_to2", n(t.firstTo)); setKey("VoiceChat", "x_tt_auto_next", b(t.autoNext));
        setKey("VoiceChat", "x_tt_live_round", t.round); setKey("VoiceChat", "x_tt_live_p1", t.p1); setKey("VoiceChat", "x_tt_live_p2", t.p2); setKey("VoiceChat", "x_tt_live_roster", t.roster); setKey("VoiceChat", "x_tt_live_s1", n(t.s1)); setKey("VoiceChat", "x_tt_live_s2", n(t.s2)); setKey("VoiceChat", "x_tt_live_offset", n(t.gameOffset));
        const auto esc = [](std::string v) { std::string o; for (char c : v) { if (c == '\n') o += "\\n"; else if (c != '\r') o += c; } return o; };   // new lines are written as \n so the settings file stays one line per setting
        setKey("VoiceChat", "x_tt_notes", esc(t.notes)); setKey("VoiceChat", "x_tt_picks", esc(t.picks));
        setKey("VoiceChat", "x_tt_reset_mode", n(t.resetMode)); setKey("VoiceChat", "x_tt_pic_show", b(t.picShow)); setKey("VoiceChat", "x_tt_hide_me", b(t.hideMeName)); setKey("VoiceChat", "x_tt_hide_opp", b(t.hideOppName)); setKey("VoiceChat", "x_tt_pic_border", b(t.picBorder)); setKey("VoiceChat", "x_tt_pic_thick", b(t.picThick));
        setKey("VoiceChat", "x_tt_pic_border_col", n(t.picBorderCol)); setKey("VoiceChat", "x_tt_pic_size", n(t.picSize)); setKey("VoiceChat", "x_tt_pic_alpha", n(t.picAlpha)); setKey("VoiceChat", "x_tt_pic_tint", n(t.picTint)); setKey("VoiceChat", "x_tt_pic_tint_col", n(t.picTintCol)); setKey("VoiceChat", "x_tt_key_cycle", n(t.kCycle)); setKey("VoiceChat", "x_tt_key_refresh", n(t.kRefresh)); setKey("VoiceChat", "x_tt_key_pics", n(t.kPics));
        for (int m = 0; m < 2; ++m) { setKey("VoiceChat", "x_tt_mtype" + std::to_string(m), n(t.mtype[m])); setKey("VoiceChat", "x_tt_mcustom" + std::to_string(m), esc(t.mcustom[m])); for (int w = 0; w < 2; ++w) setKey("VoiceChat", "x_tt_over" + std::to_string(m) + std::to_string(w), n(t.overLvl[m][w])); }
        for (int m = 0; m < 2; ++m) for (int w = 0; w < 2; ++w) { const std::string k = std::to_string(m) + std::to_string(w); setKey("VoiceChat", "x_tt_nsrc" + k, n(t.nameSrc[m][w])); setKey("VoiceChat", "x_tt_psrc" + k, n(t.picSrc[m][w])); setKey("VoiceChat", "x_tt_psel" + k, n(t.picSel[m][w])); setKey("VoiceChat", "x_tt_nman" + k, esc(t.nameMan[m][w])); }
        for (int l = 0; l < 4; ++l) for (int i = 0; i < 10; ++i) setKey("VoiceChat", "x_tt_lib" + std::to_string(l) + "_" + std::to_string(i), t.lib[l][i]);
        ov("x_tt_sb", t.sb); ov("x_tt_tm", t.tm); ov("x_lab_box", Ex.labBox); ov("x_tt_nt", t.nt); ov("x_tt_wn", t.wn);
        { const FdNetCfg& f = Ex.fdn; ov("x_fd_box", f.box); setKey("VoiceChat", "x_prompt_size_v2", "1"); setKey("VoiceChat", "x_fd_prompt_when", n(f.promptWhen)); setKey("VoiceChat", "x_fd_preaccept", b(f.preAccept)); setKey("VoiceChat", "x_fd_key_master", n(f.keyMaster)); setKey("VoiceChat", "x_fd_key_centre", n(f.keyCentre)); setKey("VoiceChat", "x_fd_key_detail", n(f.keyDetail)); setKey("VoiceChat", "x_fd_key_allow", n(f.keyAllow)); setKey("VoiceChat", "x_fd_key_emoji", n(f.keyEmoji)); setKey("VoiceChat", "x_fd_prompts", b(f.prompts)); setKey("VoiceChat", "x_fd_hold", n(f.hold)); setKey("VoiceChat", "x_fd_slide", n(f.slide)); setKey("VoiceChat", "x_fd_log", b(f.log)); setKey("VoiceChat", "x_fd_log_dir", f.logDir); }
        StageSave(); HudSave();
        { const EngNetCfg& e = Ex.enet; ov("x_gfx_net_box", e.box); setKey("VoiceChat", "x_gfx_net_on", b(e.on)); setKey("VoiceChat", "x_gfx_net_online", b(e.showOnline)); setKey("VoiceChat", "x_gfx_net_offline", b(e.offlineNote)); setKey("VoiceChat", "x_gfx_net_detail", n(e.detail)); setKey("VoiceChat", "x_gfx_net_sync", b(e.sync)); setKey("VoiceChat", "x_gfx_net_sync_fps", b(e.syncFps)); setKey("VoiceChat", "x_gfx_net_sync_delay", b(e.syncDelay)); setKey("VoiceChat", "x_gfx_net_hold", n(e.hold)); setKey("VoiceChat", "x_gfx_net_fightsend", n(e.fightSend)); setKey("VoiceChat", "x_gfx_net_keep", n(e.keep)); setKey("VoiceChat", "x_gfx_net_slide", n(e.slide)); setKey("VoiceChat", "x_gfx_net_key", n(e.key)); }
        { const EngOvCfg& e = Ex.eov; ov("x_gfx_ov_box", e.box); setKey("VoiceChat", "x_gfx_ov_sz_v2", "1"); setKey("VoiceChat", "x_gfx_ov_rows", e.rows); setKey("VoiceChat", "x_gfx_ov_layout", n(e.layout)); setKey("VoiceChat", "x_gfx_ov_labels", b(e.labels)); setKey("VoiceChat", "x_gfx_ov_titles", b(e.titles));
          setKey("VoiceChat", "x_gfx_ov_warn", b(e.warn)); setKey("VoiceChat", "x_gfx_ov_live", b(e.liveDrag)); setKey("VoiceChat", "x_gfx_ov_slide", n(e.slide)); setKey("VoiceChat", "x_gfx_ov_upd", n(e.upd)); setKey("VoiceChat", "x_gfx_ov_graph", n(e.graphH)); setKey("VoiceChat", "x_gfx_ov_key", n(e.key)); }
        for (int m = 0; m < 2; ++m) { setKey("VoiceChat", "x_tt_mynamepick" + std::to_string(m), n(t.myNamePick[m])); for (int w = 0; w < 2; ++w) { const std::string k = std::to_string(m) + std::to_string(w); ov("x_tt_lb" + k, t.lb[m][w]); setKey("VoiceChat", "x_tt_lbsrc" + k, n(t.lbSrc[m][w])); setKey("VoiceChat", "x_tt_lbcus" + k, esc(t.lbCustom[m][w])); } }
        setKey("VoiceChat", "x_tt_sb_style", n(t.sbStyle)); setKey("VoiceChat", "x_tt_sb_names", n(t.sbNames)); setKey("VoiceChat", "x_tt_sb_max", n(t.sbMax)); setKey("VoiceChat", "x_tt_sb_spacing_v2", "1"); setKey("VoiceChat", "x_tt_sb_spacing", n(t.sbSpacing)); setKey("VoiceChat", "x_tt_sbsp_v2", "1"); setKey("VoiceChat", "x_tt_sb_infomode", n(t.sbInfoMode)); setKey("VoiceChat", "x_tt_sb_scorenear", n(t.sbScoreNear)); setKey("VoiceChat", "x_tt_sb_bgmode", n(t.sbBgMode)); setKey("VoiceChat", "x_tt_sb_fade", n(t.sbFade)); setKey("VoiceChat", "x_tt_sb_bordermode", n(t.sbBorderMode)); setKey("VoiceChat", "x_tt_sb_borderthick", n(t.sbBorderThick)); setKey("VoiceChat", "x_tt_sb_namesz", n(t.sbNameSz)); setKey("VoiceChat", "x_tt_sb_scoresz", n(t.sbScoreSz)); setKey("VoiceChat", "x_tt_sb_infosz", n(t.sbInfoSz)); setKey("VoiceChat", "x_tt_name_wait", n(t.nameWait)); setKey("VoiceChat", "x_tt_oppname_con", n(t.oppNameCon)); setKey("VoiceChat", "x_tt_oppname_pc", n(t.oppNameSteam)); setKey("VoiceChat", "x_tt_prev_keep", b(t.prevKeep)); setKey("VoiceChat", "x_tt_oppname_fb", b(t.oppNameFb)); setKey("VoiceChat", "x_tt_sb_round", b(t.sbRound)); setKey("VoiceChat", "x_tt_sb_ft", b(t.sbFt)); setKey("VoiceChat", "x_tt_sb_scores", b(t.sbScores)); setKey("VoiceChat", "x_tt_sb_game", b(t.sbGame)); setKey("VoiceChat", "x_tt_sb_rounds", b(t.sbRounds)); setKey("VoiceChat", "x_tt_win_secs", n(t.winSecs));
        setKey("VoiceChat", "x_tt_tm_mode", n(t.tmMode)); setKey("VoiceChat", "x_tt_tm_min", n(t.tmMin)); setKey("VoiceChat", "x_tt_tm_sec", n(t.tmSec)); setKey("VoiceChat", "x_tt_tm_beep", b(t.tmBeep)); setKey("VoiceChat", "x_tt_tm_flash", b(t.tmFlash)); setKey("VoiceChat", "x_tt_tm_warn", n(t.tmWarn));
        setKey("VoiceChat", "x_tt_nt_lines", n(t.ntLines));
        setKey("VoiceChat", "x_tt_obs", b(t.obs)); setKey("VoiceChat", "x_tt_data_dir", t.dir); setKey("VoiceChat", "x_tt_set_log3", b(t.setLog)); setKey("VoiceChat", "x_tt_set_series2", b(t.setSeries)); setKey("VoiceChat", "x_tt_key_setlog", n(t.kSetLog)); setKey("VoiceChat", "x_tt_set_keep2", n(t.setKeep)); setKey("VoiceChat", "x_tt_set_nolimit", b(t.setNoLimit)); setKey("VoiceChat", "x_tt_log", b(t.log)); setKey("VoiceChat", "x_tt_log_dir", t.logDir);
        setKey("VoiceChat", "x_tt_key_p1up", n(t.kP1Up)); setKey("VoiceChat", "x_tt_key_p1dn", n(t.kP1Dn)); setKey("VoiceChat", "x_tt_key_p2up", n(t.kP2Up)); setKey("VoiceChat", "x_tt_key_p2dn", n(t.kP2Dn)); setKey("VoiceChat", "x_tt_key_new", n(t.kNew)); setKey("VoiceChat", "x_tt_key_timer", n(t.kTm)); setKey("VoiceChat", "x_tt_key_timer_reset", n(t.kTmReset)); setKey("VoiceChat", "x_tt_key_sb", n(t.kSb)); setKey("VoiceChat", "x_tt_key_hide", n(t.kHide)); setKey("VoiceChat", "x_tt_key_master", n(t.kMaster)); setKey("VoiceChat", "x_tt_master2", b(t.master)); setKey("VoiceChat", "x_tt_my_key", std::to_string(t.myKey)); setKey("VoiceChat", "x_tt_ser_on", b(t.serOn)); setKey("VoiceChat", "x_tt_ser_off", b(t.serOff)); setKey("VoiceChat", "x_tt_end_on", n(t.endOn)); setKey("VoiceChat", "x_tt_where", n(t.sbWhere)); setKey("VoiceChat", "x_tt_whereV", "2"); setKey("VoiceChat", "x_tt_end_off", n(t.endOff)); setKey("VoiceChat", "x_tt_start_mode", n(t.startMode)); setKey("VoiceChat", "x_tt_key_tmbox", n(t.kTmBox)); setKey("VoiceChat", "x_tt_key_ntbox", n(t.kNtBox)); setKey("VoiceChat", "x_tt_key_wnbox", n(t.kWnBox)); setKey("VoiceChat", "x_tt_key_coin", n(t.kCoin)); setKey("VoiceChat", "x_tt_key_pick", n(t.kPick));
    }
    {   // MOVESET SELECTOR chapter
        const MvsCfg& m = Ex.mvs;
        setKey("VoiceChat", "x_mvs_exe_dir", m.exe); setKey("VoiceChat", "x_mvs_lib_dir", m.lib); setKey("VoiceChat", "x_mvs_pol_dir", m.polDir); setKey("VoiceChat", "x_mvs_codec", n(m.codec)); setKey("VoiceChat", "x_mvs_cats", n(m.cats)); setKey("VoiceChat", "x_mvs_noarch", b(m.noArchive));
        setKey("VoiceChat", "x_mvs_check", b(m.dryFirst)); setKey("VoiceChat", "x_mvs_ack", b(m.ack)); setKey("VoiceChat", "x_mvs_sort", n(m.sort)); setKey("VoiceChat", "x_mvs_hide7", b(m.hide7));
        setKey("VoiceChat", "x_mvs_opp_games", n(m.oppGames)); setKey("VoiceChat", "x_mvs_opp_fmt", n(m.oppFmt));
        for (int sc = 0; sc < 2; ++sc) {
            const std::string pf = "x_mvs_pre" + std::to_string(sc);
            setKey("VoiceChat", pf + "_n", n(m.preN[sc])); setKey("VoiceChat", pf + "_act", n(m.preAct[sc])); setKey("VoiceChat", pf + "_where", n(m.preWhere[sc]));
            for (int i = 0; i < 10; ++i) { setKey("VoiceChat", pf + "_" + std::to_string(i), std::to_string(m.pre[sc][i].mode) + "|" + m.pre[sc][i].file); setKey("VoiceChat", "x_mvs_pkey" + std::to_string(sc) + "_" + std::to_string(i), n(m.preKey[sc][i])); }
        }
        setKey("VoiceChat", "x_mvs_log", b(m.log)); setKey("VoiceChat", "x_mvs_log_dir", m.logDir);
        setKey("VoiceChat", "x_mvs_game_dir", m.gameDir); setKey("VoiceChat", "x_mvs_game", m.game); setKey("VoiceChat", "x_mvs_auto", b(m.autoBuild)); setKey("VoiceChat", "x_mvs_auto_cats", n(m.autoCats)); setKey("VoiceChat", "x_mvs_auto_codec", n(m.autoCodec)); setKey("VoiceChat", "x_mvs_auto_upd", n(m.autoUpd)); setKey("VoiceChat", "x_mvs_check_when", n(m.checkWhen)); setKey("VoiceChat", "x_mvs_warn_old", b(m.warnOld)); setKey("VoiceChat", "x_mvs_offer", b(m.offer)); setKey("VoiceChat", "x_mvs_src", n(m.srcMask)); setKey("VoiceChat", "x_mvs_fmt", n(m.fmtFilter)); setKey("VoiceChat", "x_mvs_rem_p", b(m.remPlayers)); setKey("VoiceChat", "x_mvs_rem_c", b(m.remChars)); setKey("VoiceChat", "x_mvs_rem_which", n(m.remWhich)); setKey("VoiceChat", "x_mvs_rem_keep", n(m.remKeep)); setKey("VoiceChat", "x_mvs_rem_mode", n(m.remMode)); setKey("VoiceChat", "x_mvs_rem_menu", n(m.remMenuIdx)); setKey("VoiceChat", "x_mvs_rem_fight", n(m.remFightIdx)); setKey("VoiceChat", "x_mvs_rem_low", b(m.remLow)); setKey("VoiceChat", "x_mvs_rem_guard", n(m.remGuardIdx)); setKey("VoiceChat", "x_mvs_res_on", b(m.resOn)); setKey("VoiceChat", "x_mvs_res_live", b(m.resLive)); setKey("VoiceChat", "x_mvs_rec_fast", b(m.recFast)); setKey("VoiceChat", "x_mvs_key_rec", n(m.keyRecGo)); setKey("VoiceChat", "x_mvs_key_recstop", n(m.keyRecStop)); setKey("VoiceChat", "x_mvs_key_p1", n(m.keyP1)); setKey("VoiceChat", "x_mvs_chg_mode0", n(m.chgMode[0])); setKey("VoiceChat", "x_mvs_chg_mode1", n(m.chgMode[1])); setKey("VoiceChat", "x_mvs_chg_pick0", m.chgPick[0]); setKey("VoiceChat", "x_mvs_chg_pick1", m.chgPick[1]); setKey("VoiceChat", "x_mvs_moku_norep", b(m.mokuNoRepeat)); setKey("VoiceChat", "x_mvs_moku_pool", n(m.mokuPool)); setKey("VoiceChat", "x_mvs_on_timing", n(m.onTiming)); setKey("VoiceChat", "x_mvs_off_delay", n(m.offDelayIdx)); setKey("VoiceChat", "x_mvs_off_intro", n(m.offIntro)); setKey("VoiceChat", "x_mvs_onl_intro", n(m.onlIntro)); setKey("VoiceChat", "x_mvs_onl_intro_tied", b(m.onlIntroTied)); setKey("VoiceChat", "x_mvs_allow_fly", b(m.allowFly)); setKey("VoiceChat", "x_mvs_allow_moku", b(m.allowMoku)); setKey("VoiceChat", "x_mvs_on_play", b(m.onPlay)); setKey("VoiceChat", "x_mvs_key_restore", n(m.keyRestore)); setKey("VoiceChat", "x_mvs_badge", b(m.badge)); setKey("VoiceChat", "x_mvs_char_numonly", b(m.charNumOnly)); setKey("VoiceChat", "x_mvs_badge_size", n(m.badgeSize)); setKey("VoiceChat", "x_mvs_badge_v", "2"); setKey("VoiceChat", "x_mvs_badge_when", n(m.badgeWhen)); setKey("VoiceChat", "x_mvs_badge_prev", b(m.badgePrevKeep)); for (int q = 0; q < 4; ++q) setKey("VoiceChat", "x_mvs_pkeystep" + std::to_string(q), n(m.stepKey[q / 2][q % 2])); setKey("VoiceChat", "x_mvs_on_watch", n(m.onWatch)); setKey("VoiceChat", "x_mvs_onl_mode", n(m.onlMode)); setKey("VoiceChat", "x_mvs_onl_pool", n(m.onlPool)); setKey("VoiceChat", "x_mvs_onl_timing", n(m.onlTiming)); setKey("VoiceChat", "x_mvs_onl_pick", m.onlPick); setKey("VoiceChat", "x_mvs_onl_norep", b(m.onlNoRepeat)); setKey("VoiceChat", "x_mvs_key_onplay", n(m.keyOnPlay)); setKey("VoiceChat", "x_mvs_key_p2", n(m.keyP2));
    }
    EngineSaveSettings();
}

static void ExtrasLoad() {
    const auto flag = [](const char* key, bool def) { return getValue("VoiceChat", key, def ? "true" : "false") == "true"; };
    const auto num = [](const std::string& key, int def, int lo, int hi) {
        try { return std::clamp(std::stoi(getValue("VoiceChat", key, std::to_string(def))), lo, hi); } catch (...) { return def; }
    };
    Ex.voiceMemory = flag("x_voice_memory", false);
    const auto keyOk = [](int k) { const int v = k & 0xFF; return k >= 8 && k <= hk::kMax && v >= 8 && v <= 254 && v != VK_F11 && v != VK_ESCAPE && v != VK_BACK && !hk::IsModifierVk(v) && !hk::Forbidden(k) ? k : 0; };   // a plain key code, or a key code with Ctrl / Alt / Shift bits (hotkey.h)
    Ex.muteSelfKey = keyOk(num("x_key_mute_self", 0, 0, 2047)); Ex.muteOppKey = keyOk(num("x_key_mute_opp", 0, 0, 2047)); Ex.chatKey = keyOk(num("x_key_chat_v2", VK_F2, 0, 2047));
    Ex.oppInput = flag("x_opp_input", false); Ex.oppOther = flag("x_opp_other", true); Ex.inputStyle = num("x_input_style", 0, 0, 6); Ex.oppStyle = num("x_opp_style", 0, 0, 6); Ex.oppBlock = flag("x_opp_block", true);
    Ex.oppX = num("x_opp_x", 75, 0, 100); Ex.oppY = num("x_opp_y", 82, 0, 100); Ex.oppSize = num("x_opp_size", 100, 50, 250);
    Ex.oppAlpha = num("x_opp_alpha", 80, 10, 100); Ex.oppMsgSeconds = num("x_opp_msg_seconds", 6, 2, 30); Ex.scanSeconds = num("x_input_scan", 3, 1, 30); Ex.oppRecheck = flag("x_opp_recheck", true); Ex.muteOthersKey = keyOk(num("x_key_mute_others", 0, 0, 2047)); Ex.latencyKey = keyOk(num("x_key_latency", 0, 0, 2047)); Ex.inputOther = flag("x_input_other", false); { const int dv = num("x_input_device", 0, 0, 25); Ex.inputDevice = (dv <= 5 || dv >= 10) ? dv : 0; }
    Ex.speakTiles = flag("x_speak_tiles_v2", true); Ex.speakSelf = flag("x_speak_self_v2", true); Ex.lobbyPopup = flag("x_lobby_popup", true);
    Ex.speakX = num("x_speak_x", 50, 0, 100); Ex.speakY = num("x_speak_y", 88, 0, 95); Ex.speakSize = num("x_speak_size", 100, 50, 250);
    Ex.chat = flag("x_chat_on", true);
    Ex.chatX = num("x_chat_x", 50, 0, 100); Ex.chatY = num("x_chat_y", 80, 0, 100); Ex.chatFont = num("x_chat_font", 120, 50, 250);
    Ex.saveNotice = num("x_save_notice", 0, 0, 2); Ex.rcMode = num("x_exact_rounds", 0, 0, 3); Ex.ovFont = num("x_ov_font", 0, 0, 5); Ex.ovFontStyle = num("x_ov_fstyle", 0, 0, 5);
    Ex.engStart = num("x_eng_start", 0, 0, 2); Ex.guideDir = getValue("VoiceChat", "x_guide_dir", ""); Ex.guideSrc = getValue("VoiceChat", "x_guide_src", ""); Ex.guideBuild = getValue("VoiceChat", "x_guide_build", ""); Ex.ucAuto = flag("x_uc_auto", false); Ex.conLog = flag("x_con_log", false); Ex.conOn = flag("x_con_on", true); Ex.logsAuto = num("x_logs_auto", flag("x_zip_all_on", false) ? 2 : 0, 0, 2);   /* the old "switch every log on" tickbox becomes "every log" */ Ex.zipMode = num("x_zip_mode", 0, 0, 4);
    Ex.labWriteMode = num("x_lab_write_mode", 1, 0, 2); Ex.offEvery = num("x_off_every", 2, 0, 6); Ex.gameStamp = getValue("VoiceChat", "x_game_stamp", ""); Ex.updIgnore = getValue("VoiceChat", "x_upd_ignore", ""); Ex.tryOld = flag("x_try_old_addr", true); Ex.idAuto = flag("x_id_auto", true); Ex.alToast = flag("x_al_toast", true); if (Ex.updIgnore.size() > 4000) Ex.updIgnore = Ex.updIgnore.substr(Ex.updIgnore.size() - 4000); Ex.offWarned = getValue("VoiceChat", "x_off_warned", ""); Ex.watchWarned = getValue("VoiceChat", "x_watch_warned", ""); Ex.labKeyApply = keyOk(num("x_lab_key_apply", 0, 0, 2047)); Ex.labKeyUndo = keyOk(num("x_lab_key_undo", 0, 0, 2047)); Ex.labKeep = num("x_lab_keep", 0, 0, 2); Ex.labLines = num("x_lab_lines", 0, 0, 2); Ex.labKeyLines = keyOk(num("x_lab_key_lines", 0, 0, 2047)); Ex.keyBlockKM = keyOk(num("x_key_block_km", 0, 0, 2047)); Ex.keyStreamer = keyOk(num("x_key_streamer", 0, 0, 2047)); Ex.keyFull = keyOk(num("x_key_full", 0, 0, 2047)); Ex.keySizeUp = keyOk(num("x_key_size_up", 0, 0, 2047)); Ex.keySizeDn = keyOk(num("x_key_size_dn", 0, 0, 2047)); Ex.rememberWin = flag("x_win_remember", false); Ex.winW = num("x_win_w", 0, 0, 20000); Ex.winH = num("x_win_h", 0, 0, 20000); Ex.winX = num("x_win_x", 500, 0, 1000); Ex.winY = num("x_win_y", 500, 0, 1000); Ex.pinHeader = flag("x_pin_header", true); Ex.keyBlockPads = keyOk(num("x_key_block_pads", 0, 0, 2047)); Ex.labWatchNote = flag("x_lab_watch_note", true); Ex.labAuto = num("x_lab_auto2", 0, 0, 3); Ex.tblH = num("x_tbl_h", 1, 0, 4); Ex.labOn = Ex.labAuto == 3 ? flag("x_lab_on", false) : false; Ex.labOnline = num("x_lab_online", 0, 0, 2); Ex.labKeyRec = keyOk(num("x_lab_key_rec", 0, 0, 2047)); Ex.labKeyN1 = keyOk(num("x_lab_key_n1", 0, 0, 2047)); Ex.labKeyN2 = keyOk(num("x_lab_key_n2", 0, 0, 2047)); Ex.labKeyN3 = keyOk(num("x_lab_key_n3", 0, 0, 2047)); Ex.labKeyN4 = keyOk(num("x_lab_key_n4", 0, 0, 2047)); Ex.labKeyMark = keyOk(num("x_lab_key_mark", 0, 0, 2047)); Ex.chatStyle = num("x_chat_style", 10, 0, 10); Ex.chatTransparency = num("x_chat_transparency_v3", 10, 0, 100); Ex.chatSeconds = num("x_chat_seconds", 6, 2, 30); Ex.chatBlockMode = num("x_chat_block_mode", 1, 0, 2); Ex.chatIdle = num("x_chat_idle", 20, 5, 120); Ex.chatNever = flag("x_chat_never", false); Ex.chatPrompt = flag("x_chat_prompt_v2", true); Ex.textMuteKey = keyOk(num("x_key_chat_mute", 0, 0, 2047)); Ex.textMineKey = keyOk(num("x_key_text_mine", 0, 0, 2047)); Ex.textOthersKey = keyOk(num("x_key_text_others", 0, 0, 2047)); Ex.textOppKey = keyOk(num("x_key_text_opp", 0, 0, 2047)); Ex.partHidden = num("x_part_hidden", 0, 0, 1023) & ~3; Ex.partFit = flag("x_part_fit", true); Ex.chatBoxSize = num("x_chat_box_size", 120, 10, 400); Ex.textMuteReminder = flag("x_text_mute_reminder", true); Ex.tileAlways = flag("x_tile_always", false); Ex.diagSlow = flag("x_diag_slow", false); Ex.diagInput = flag("x_diag_input", false);
    Ex.chatBorder = flag("x_chat_border", true);
    Ex.clOn = flag("x_chatlog_on", false); Ex.clSelf = flag("x_chatlog_self", true); Ex.clConsole = flag("x_chatlog_console", true); if (getValue("VoiceChat", "x_chatlog_consoleV", "") != "2") Ex.clConsole = true;   /* builds before 264 defaulted to OFF: moved to the new default ON once (it can be unticked again) */ Ex.clNoSave = flag("x_chat_nosave", false); Ex.clDir = getValue("VoiceChat", "x_chatlog_dir", "").substr(0, 500);
    Ex.chatPrevKeep = flag("x_chat_prev_keep", false); Ex.liveChat = flag("x_live_on", false); Ex.liveNames = flag("x_live_names", true); Ex.liveOutline = flag("x_live_outline", true); Ex.liveDragGame = flag("x_live_draggame", false);
    Ex.liveMax = num("x_live_max", 6, 2, 15); Ex.liveFade = num("x_live_fade", 1, 0, 4); Ex.liveDir = num("x_live_dir_mode", 0, 0, 1); Ex.liveW = num("x_live_w", 32, 15, 70); Ex.liveFont = num("x_live_font", 110, 50, 250);
    Ex.liveBg = num("x_live_bg", 0, 0, 100); Ex.liveDrag = num("x_live_drag", 0, 0, 1); Ex.liveX = num("x_live_x", 50, 0, 100); Ex.liveY = num("x_live_y", 72, 5, 100); Ex.liveKey = keyOk(num("x_key_live", 0, 0, 2047)); Ex.lwIcon = flag("x_lw_icon", true); Ex.pwIcon = flag("x_pw_icon", true); Ex.popOff = num("x_pop_off", 0, 0, 63); popHideMask = static_cast<unsigned>(Ex.popOff); Ex.popKey = keyOk(num("x_key_pop", 0, 0, 2047)); Ex.procKey = keyOk(num("x_key_proc", 0, 0, 2047)); Ex.procHeavyKey = keyOk(num("x_key_proc_heavy", 0, 0, 2047)); Ex.logsOffKey = keyOk(num("x_key_logsoff", 0, 0, 2047)); Ex.bbOn = flag("x_bb_on", true); Ex.lwNotice = flag("x_lw_notice", true); Ex.logsOnKey = keyOk(num("x_key_logson", 0, 0, 2047)); Ex.markKey = keyOk(num("x_key_mark", 0, 0, 2047)); Ex.lwAutoMin = num("x_lw_autooff", 0, 0, 240);
    { const char* lc[] = {"r", "g", "b"}; const int dm[] = {120, 230, 150}, dn[] = {140, 190, 255}; for (int i = 0; i < 3; ++i) { Ex.liveMeCol[i] = num(std::string("x_live_me_") + lc[i], dm[i], 0, 255); Ex.liveOppCol[i] = num(std::string("x_live_opp_") + lc[i], dn[i], 0, 255); Ex.liveTextCol[i] = num(std::string("x_live_text_") + lc[i], 255, 0, 255); } } Ex.clWords = num("x_chatlog_words", 5000, 0, 1000000); Ex.clMax = num("x_chatlog_max", 500, 10, 10000) / 10 * 10; Ex.clNoLimit = flag("x_chatlog_nolimit", false); Ex.clDiag = flag("x_chatlog_diag", false); Ex.clSort = num("x_chatlog_sort", 0, 0, 2);
    Ex.cfOn = flag("x_cf_on", false); Ex.cfBuiltin = flag("x_cf_builtin", true); Ex.cfTricks = flag("x_cf_tricks", true); Ex.cfInside = flag("x_cf_inside", false); Ex.cfScreen = flag("x_cf_screen", true); Ex.cfLogs = flag("x_cf_logs", true); Ex.cfMine = flag("x_cf_mine", false);
    Ex.cfPlayers = getValue("VoiceChat", "x_cf_players", "").substr(0, 6000);
    Ex.cfStreamer = num("x_cf_streamer", 0, 0, 1); Ex.cfStyle = num("x_cf_style", 0, 0, 3); Ex.cfCustom = getValue("VoiceChat", "x_cf_custom", "").substr(0, 4000); Ex.cfAllow = getValue("VoiceChat", "x_cf_allow", "").substr(0, 4000);
    const char* ch[] = {"r", "g", "b"};
    for (int i = 0; i < 3; ++i) {
        Ex.chatBg[i] = num(std::string("x_chat_bg_") + ch[i], 255, 0, 255);
        Ex.chatBorderCol[i] = num(std::string("x_chat_border_") + ch[i], 0, 0, 255);
        Ex.chatTextCol[i] = num(std::string("x_chat_text_") + ch[i], 0, 0, 255);
    }
    Ex.netMode = num("x_net_mode", 0, 0, 2); Ex.netSeconds = num("x_net_seconds", 12, 3, 60);
    Ex.netX = num("x_net_x", 50, 0, 100); Ex.netY = num("x_net_y", 14, 5, 90);
    Ex.netHistory = flag("x_net_history", false); Ex.relayInfo = flag("x_relay_info", false);
    Ex.shareAllow = flag("x_share_allow", true); Ex.shareFriendsOnly = flag("x_share_friends", false); Ex.shareBlocked = getValue("VoiceChat", "x_share_blocked", ""); Ex.netGrade = flag("x_net_grade", false); Ex.netBadPopup = flag("x_net_bad_popup", false); Ex.netSummary = flag("x_net_summary", false); Ex.preWarn = flag("x_pre_warn", false); Ex.warnPing = num("x_warn_ping", 120, 40, 400); Ex.warnLoss = num("x_warn_loss", 5, 1, 50);
    Ex.modePresets = flag("x_mode_presets", false);
    for (int i = 0; i < 3; ++i) Ex.modeSlot[i] = num("x_mode_slot_" + std::to_string(i), 0, 0, 3);
    for (int i = 0; i < 3; ++i) Ex.modeName[i] = getValue("VoiceChat", "x_mode_name_" + std::to_string(i), "");
    Ex.friends = flag("x_friends", true); Ex.history = flag("x_history_v2", true);
    Ex.histMax = num("x_hist_max", 500, 10, 10000) / 10 * 10; Ex.histNoLimit = flag("x_hist_nolimit", false); Ex.histDir = getValue("VoiceChat", "x_hist_dir", "");
    Ex.historyPopup = flag("x_history_popup", false); Ex.streamer = flag("x_streamer", false);
    Ex.inputDisplay = flag("x_input_display", false);
    Ex.inputX = num("x_input_x", 12, 0, 100); Ex.inputY = num("x_input_y", 82, 0, 100);
    Ex.sideTile = num("x_side_tile", 0, 0, 2); Ex.sideCam = num("x_side_cam", 0, 0, 2); Ex.sideCtrl = num("x_side_ctrl", 0, 0, 2); Ex.sideScore = num("x_side_score", 0, 0, 2); Ex.sideHud = num("x_side_hud", 0, 0, 2); Ex.sideFd = num("x_side_fd", 0, 0, 2); Ex.gcBuild = getValue("VoiceChat", "x_gc_build", ""); Ex.gcAt = std::atoll(getValue("VoiceChat", "x_gc_at", "0").c_str()); Ex.sideCustom = flag("x_side_custom", false);
    Ex.inputSize = num("x_input_size", 100, 50, 250); Ex.inputAlpha = num("x_input_alpha", 80, 10, 100);
    Ex.updateStartup = flag("x_update_startup", false); Ex.updateBadge = flag("x_update_badge", true); Ex.updateSkip = getValue("VoiceChat", "x_update_skip", "");
    Ex.camOn = flag("x_cam_on", false); Ex.camKey = keyOk(num("x_key_cam", VK_F3, 0, 2047)); Ex.camMineKey = keyOk(num("x_key_cam_mine", 0, 0, 2047)); Ex.camOppKey = keyOk(num("x_key_cam_opp", 0, 0, 2047));
    Ex.camDevice = getValue("VoiceChat", "x_cam_device", ""); Ex.camCapRes = num("x_cam_res", 1, 0, 4); Ex.camCapFps = num("x_cam_fps", 30, 5, 60);
    Ex.camSendMax = num("x_cam_send_max", 2, 0, 4); Ex.camRxMax = num("x_cam_rx_max", 2, 0, 4); Ex.camAuto = flag("x_cam_auto", true); Ex.camSendFps = num("x_cam_send_fps", 1, 0, 4); Ex.camAskFps = num("x_cam_ask_fps", 1, 0, 4); Ex.partGreyMuted = flag("x_part_grey_muted", false); Ex.netLog = flag("x_net_log", false); Ex.netLogDir = getValue("VoiceChat", "x_net_log_dir", ""); Ex.masterFile = getValue("VoiceChat", "x_master_file", ""); Ex.presetOpen = std::clamp(std::atoi(getValue("VoiceChat", "x_last_preset_open", "0").c_str()), 0, 255); Ex.audioLog = getValue("VoiceChat", "x_last_audio_log", "false") == "true"; Ex.meterMethod = std::clamp(std::atoi(getValue("VoiceChat", "x_last_meter_method4", "0").c_str()), 0, 3); Ex.audioLogDir = getValue("VoiceChat", "x_last_audio_log_dir", ""); Ex.masterZoom = num("x_master_zoom", 100, 10, 500); Ex.rememberPage = flag("x_remember_page", false); Ex.rememberSession = flag("x_remember_session", true); Ex.lastPage = num("x_last_page", 2, 0, 14); Ex.lastTab = num("x_last_tab", 0, 0, 4); Ex.camUpCap = num("x_cam_up_cap", 150, 30, 1000); Ex.camRxCap = num("x_cam_rx_cap", 150, 30, 1000); Ex.camPvSec = num("x_cam_pv_sec", 30, 10, 60); Ex.camAutoStyle = num("x_cam_auto_style", 1, 0, 2);
    Ex.webRes = num("x_web_res3", 2, 0, 6); Ex.webFps = num("x_web_fps3", 30, 1, 60); Ex.webMax = num("x_web_max", 8, 1, 16); Ex.webKey = keyOk(num("x_web_key", 0, 0, 2047)); Ex.blockKM = flag("x_block_km", true); Ex.blockPads = flag("x_block_pads", false); Ex.webHoverKeys = flag("x_web_hover_keys", true); Ex.webHoverPads = flag("x_web_hover_pads", false); Ex.webAutoStart = flag("x_web_autostart", false); Ex.webLayout = getValue("VoiceChat", "x_web_layout", ""); Ex.webSizePct = num("x_web_size", 22, 10, 45); Ex.webRemember = flag("x_web_remember", false); Ex.webPos = getValue("VoiceChat", "x_web_pos", ""); Ex.webLive = flag("x_web_live2", true); Ex.webKeys = flag("x_web_keys2", true); Ex.webKeyPreset = num("x_web_key_preset2", 3, 0, 3); Ex.webBar = flag("x_web_bar", true); Ex.webResize = flag("x_web_resize", true); Ex.webLogin = flag("x_web_login", true); Ex.webBarHold = num("x_web_bar_hold", 0, 0, 5); Ex.webLog = flag("x_web_log", false); Ex.webLayer = num("x_web_layer", 0, 0, 2); Ex.webLogDir = getValue("VoiceChat", "x_web_log_dir", ""); Ex.webProgMode = num("x_web_prog_mode", 1, 0, 2); Ex.progMax = num("x_web_prog_max", 8, 1, 16);
    Ex.fovUnlimited = flag("x_fov_unlimited", false); Ex.camShare = flag("x_cam_share", true); Ex.camHideOpp = flag("x_cam_hide_opp", false); Ex.camShowMine = flag("x_cam_show_mine", true); Ex.statusBox = flag("x_status_box", true); Ex.camNoModWhen = num("x_cam_nomod_when", 0, 0, 2);
    Ex.camMirrorView = flag("x_cam_mirror_view", true); Ex.camShowNoMod = flag("x_cam_show_nomod_v2", true); Ex.camAllowVirtual = flag("x_cam_allow_virtual", true);
    Ex.camHideNameUi = flag("x_cam_hide_name_ui", false); Ex.camHideNamePopup = flag("x_cam_hide_name_popup", true);
    Ex.camStatusPopup = flag("x_cam_status_popup", true); Ex.camLagPopup = flag("x_cam_lag_popup", true); Ex.camLoadPrompt = flag("x_cam_load_prompt", true); Ex.camFoundPrompt = flag("x_cam_found_prompt", true); Ex.camLiveBadge = flag("x_cam_live_badge", true);
    Ex.camAspect = num("x_cam_aspect", 0, 0, 2); Ex.camSize = num("x_cam_size", 100, 40, 300); Ex.camAlpha = num("x_cam_alpha", 100, 20, 100); Ex.camSwap = flag("x_cam_swap", false);
    Ex.camPosMode = num("x_cam_pos_mine", 1, 0, 7); Ex.camOppPosMode = num("x_cam_pos_opp", 1, 0, 7); Ex.camMarkKey = keyOk(num("x_key_cam_mark", 0, 0, 2047)); Ex.camLogOn = flag("x_cam_log_on", false); Ex.camPrevOn = flag("x_cam_prev_on", false); Ex.camPrevLive = flag("x_cam_prev_live", false); Ex.camPreviewAuto = flag("x_cam_preview_auto", true); Ex.camPrevMeP2 = flag("x_cam_prev_me_p2", false); Ex.tilePreviewKeep = flag("x_tile_preview_keep", false); Ex.camPrevHideOffTab = flag("x_cam_prev_hide_tab", true); Ex.camPreviewOppAuto = flag("x_cam_preview_opp_auto", true); Ex.camOppPreviewOwn = flag("x_cam_opp_preview_own", false); Ex.camPrevOppOwn = flag("x_cam_prev_opp_own_v2", false); Ex.camPrevTiles = flag("x_cam_prev_tiles", true); Ex.camPrevMoves = flag("x_cam_prev_moves", false); Ex.camPrevBg = getValue("VoiceChat", "x_cam_prev_bg", ""); Ex.camPrevX = num("x_cam_prev_x", -1, -1, 20000); Ex.camPrevY = num("x_cam_prev_y", -1, -1, 20000); Ex.camPrevW = num("x_cam_prev_w", -1, -1, 20000); Ex.camPrevH = num("x_cam_prev_h", -1, -1, 20000); Ex.camQualDownKey = keyOk(num("x_key_cam_qdown", 0, 0, 2047)); Ex.camQualUpKey = keyOk(num("x_key_cam_qup", 0, 0, 2047)); Ex.camQualPanicKey = keyOk(num("x_key_cam_qpanic", 0, 0, 2047)); Ex.camLogSummary = flag("x_cam_log_summary", false); Ex.camRemember = flag("x_cam_remember", false); Ex.camLoadSafe = flag("x_cam_load_safe", false); Ex.camInfoOn = flag("x_cam_info_on", false); Ex.camInfoMode = num("x_cam_info_mode", 0, 0, 3); Ex.camLogDir = getValue("VoiceChat", "x_cam_log_dir", ""); Ex.camMineX = num("x_cam_mine_x", 12, 0, 100); Ex.camMineY = num("x_cam_mine_y", 45, 0, 95); Ex.camOppX = num("x_cam_opp_x", 88, 0, 100); Ex.camOppY = num("x_cam_opp_y", 45, 0, 95);
    Ex.camShape = num("x_cam_shape", 1, 0, 2); Ex.camRadius = num("x_cam_radius", 14, 0, 60); Ex.camBorder = num("x_cam_border", 1, 0, 2);
    Ex.camPreset = num("x_cam_preset", 0, 0, kCamPresetCount - 1); Ex.camBright = num("x_cam_bright", 0, -50, 50); Ex.camContrast = num("x_cam_contrast", 100, 50, 150); Ex.camSat = num("x_cam_sat", 100, 0, 200);
    Ex.camTint = num("x_cam_tint", 0, 0, 100); Ex.camVig = num("x_cam_vig", 0, 0, 100); Ex.camPoster = num("x_cam_poster", 0, 0, 8); if (Ex.camPoster == 1) Ex.camPoster = 0;
    Ex.camPixel = num("x_cam_pixel", 0, 0, 8); Ex.camBlur = num("x_cam_blur", 0, 0, 3);
    Ex.camMirrorSent = flag("x_cam_mirror_sent", false); Ex.camRxGrey = flag("x_cam_rx_grey", false); Ex.camRxPixel = num("x_cam_rx_pixel", 0, 0, 8);
    Ex.camOppAlpha = num("x_cam_opp_alpha", Ex.camAlpha, 20, 100); Ex.camLayerTiles = num("x_cam_layer_tiles_v2", 1, 0, 1);
    Ex.camMineBlur = num("x_cam_mine_blur", 0, 0, 3); Ex.camOppBlur = num("x_cam_opp_blur", 0, 0, 3); Ex.camLockBlur = flag("x_cam_lock_blur", false); Ex.camLimitBlur = flag("x_cam_limit_blur", false); Ex.camBlurMin = num("x_cam_blur_min", 0, 0, 3); Ex.camBlurMax = num("x_cam_blur_max", 3, 0, 3); Ex.camLayerPrompts = num("x_cam_layer_prompts", 1, 0, 1); Ex.camLayerPopups = num("x_cam_layer_popups", 1, 0, 1);
    Ex.camLockAlpha = flag("x_cam_lock_alpha", false); Ex.camLimitAlpha = flag("x_cam_limit_alpha", false); Ex.camAlphaMin = num("x_cam_alpha_min", 40, 20, 100); Ex.camAlphaMax = num("x_cam_alpha_max", 100, 20, 100); Ex.camStreamHide = flag("x_cam_stream_hide", false); Ex.camBlurAnnounce = flag("x_cam_blur_announce", false);
    Ex.camRulesLocked = flag("x_cam_rules_locked", true); Ex.camRulesLimited = flag("x_cam_rules_limited", true); Ex.camRulesBlurStart = flag("x_cam_rules_blurstart", false); Ex.camRulesStyle = num("x_cam_rules_style", 0, 0, 3);
    Ex.camOppSize = num("x_cam_opp_size", Ex.camSize, 40, 300);
    Ex.ovMouseMode = num("x_ov_mouse", 0, 0, 1); Ex.camCount = num("x_cam_count", 1, 1, 3); Ex.camSendCount = num("x_cam_send_count", 3, 1, 3); Ex.camWatchCount = num("x_cam_watch_count", 3, 1, 3); Ex.camMultiSend = num("x_cam_multi_send", 2, 0, 3); Ex.camMultiRecv = num("x_cam_multi_recv", 2, 0, 3);
    for (int k = 0; k < 2; ++k) {
        CamExtraCfg& c = Ex.camEx[k]; const std::string p = "x_cam" + std::to_string(k + 2) + "_";
        const auto fl = [&](const char* name, bool def) { return getValue("VoiceChat", p + name, def ? "true" : "false") == "true"; };
        const auto nm = [&](const char* name, int def, int lo, int hi) { return num(p + name, def, lo, hi); };
        c.device = getValue("VoiceChat", p + "dev", ""); c.allowPhone = fl("phone", true); c.share = fl("share", true); c.show = fl("show", true);
        c.mirrorView = fl("mirror_view", true); c.mirrorSent = fl("mirror_sent", false); c.pin = fl("pin", false);
        c.capRes = nm("res", 0, 0, 4); c.capFps = nm("fps", 15, 5, 60); c.aspect = nm("aspect", 0, 0, 2); c.size = nm("size", 70, 40, 300); c.alpha = nm("alpha", 100, 20, 100);
        c.posMode = nm("pos", 0, 0, 1); c.x = nm("x", 12, 0, 100); c.y = nm("y", 60, 0, 95);
        c.bright = nm("bright", 0, -50, 50); c.contrast = nm("contrast", 100, 50, 150); c.sat = nm("sat", 100, 0, 200); c.tint = nm("tint", 0, 0, 100);
        c.vig = nm("vig", 0, 0, 100); c.poster = nm("poster", 0, 0, 8); if (c.poster == 1) c.poster = 0; c.pixel = nm("pixel", 0, 0, 8); c.blur = nm("blur", 0, 0, 3); c.winBlur = nm("winblur", 0, 0, 3);
        c.tintCol[0] = nm("tint_r", 255, 0, 255); c.tintCol[1] = nm("tint_g", 180, 0, 255); c.tintCol[2] = nm("tint_b", 80, 0, 255);
        c.sendMax = nm("send_max", 2, 0, 4); c.sendFps = nm("send_fps", 1, 0, 4);
        c.oppShow = fl("opp_show", true); c.oppPin = fl("opp_pin", false); c.oppSize = nm("opp_size", 70, 40, 300); c.oppAlpha = nm("opp_alpha", 100, 20, 100);
        c.oppPosMode = nm("opp_pos", 0, 0, 1); c.oppX = nm("opp_x", 88, 0, 100); c.oppY = nm("opp_y", 60, 0, 95); c.oppBlur = nm("opp_blur", 0, 0, 3);
        c.rxMax = nm("rx_max", 2, 0, 4); c.askFps = nm("ask_fps", 1, 0, 4);
    }
    Ex.camPinMine = flag("x_cam_pin_mine", false); Ex.camPinOpp = flag("x_cam_pin_opp", false); Ex.camHoverBar = flag("x_cam_hover_bar", true);   // older settings that already used the free position stay draggable   // not saved yet (older settings): same size as my window, exactly as before
    Ex.camLockResize = flag("x_cam_lock_resize", false); Ex.camLimitResize = flag("x_cam_limit_resize", false); Ex.camLimitPct = num("x_cam_limit_pct", 200, 20, 300);
    Ex.camHiddenWarn = flag("x_cam_hidden_warn", true); Ex.micTestAutoOff = flag("x_mic_test_auto_off", true); Ex.camHiddenPlaceholder = flag("x_cam_hidden_ph", false); Ex.camHiddenLive = flag("x_cam_hidden_live", false);
    Ex.camBlurStart = flag("x_cam_blur_start", false); Ex.camOppStartBlur = flag("x_cam_opp_start_blur", false); Ex.camOppStartLevel = num("x_cam_opp_start_level", 2, 1, 3); Ex.camOppStartSecs = num("x_cam_opp_start_secs", 5, 1, 30); Ex.camBlurSecs = num("x_cam_blur_secs", 3, 1, 30); Ex.camBlockPrompt = flag("x_cam_block_prompt", true); Ex.camResizePrompt = flag("x_cam_resize_prompt", true);
    for (int i = 0; i < 3; ++i) { const char* c = i == 0 ? "r" : i == 1 ? "g" : "b"; Ex.camBorderCol[i] = num(std::string("x_cam_border_") + c, 255, 0, 255); Ex.camTintCol[i] = num(std::string("x_cam_tint_") + c, i == 0 ? 255 : i == 1 ? 180 : 80, 0, 255); }
    static bool camFirstLoad = true;   // later loads (importing a profile) must not flip a camera state the player set with the hotkeys
    if (camFirstLoad) { camFirstLoad = false; VoiceChat::camMaster = Ex.camOn; VoiceChat::camWatch = !Ex.camHideOpp; VoiceChat::camMyOn = true; }
    Ex.loungeLimit = flag("x_lounge_limit", false); Ex.loungeRadius = num("x_lounge_radius", 3000, 200, 10000); Ex.loungeFade = num("x_lounge_fade", 25, 10, 90); Ex.loungeEdge = num("x_lounge_edge", 0, 0, 80); Ex.loungeFriends = flag("x_lounge_friends", false); Ex.loungeShowDist = flag("x_lounge_show_dist", false); Ex.loungeRangePopup = flag("x_lounge_range_popup", false); Ex.loungeKey = keyOk(num("x_key_lounge", 0, 0, 2047));
    {   // GRAPHICS chapter
        GfxCfg& g = Ex.gfx;
        g.on = flag("x_gfx_on", false); g.look = num("x_gfx_look", 0, 0, 20); g.bright = num("x_gfx_bright", 0, -50, 50); g.contrast = num("x_gfx_contrast", 100, 50, 150); g.sat = num("x_gfx_sat", 100, 0, 200);
        g.gamma = num("x_gfx_gamma", 100, 50, 150); g.warm = num("x_gfx_warm", 0, -50, 50); g.tint = num("x_gfx_tint", 0, -50, 50); g.sharp = num("x_gfx_sharp", 0, 0, 100); g.vig = num("x_gfx_vig", 0, 0, 100);
        g.vigSoft = num("x_gfx_vig_soft", 50, 0, 100); g.grain = num("x_gfx_grain", 0, 0, 100); g.scan = num("x_gfx_scan", 0, 0, 100); g.bars = num("x_gfx_bars", 0, 0, 25);
        g.cb = num("x_gfx_cb", 0, 0, 3); g.cbStr = num("x_gfx_cb_str", 100, 0, 100); g.split = flag("x_gfx_split", false); g.splitPos = num("x_gfx_split_pos", 50, 5, 95);
        g.fpsCap = num("x_gfx_fps_cap", 0, 0, 1000); g.fpsShow = flag("x_gfx_fps_show", false); g.fpsCorner = num("x_gfx_fps_corner", 1, 0, 3); g.graph = flag("x_gfx_graph", true);
        g.key = keyOk(num("x_gfx_key", 0, 0, 2047)); g.shotKey = keyOk(num("x_gfx_shot_key", 0, 0, 2047)); g.peekKey = keyOk(num("x_gfx_peek_key", 0, 0, 2047)); g.nextKey = keyOk(num("x_gfx_next_key", 0, 0, 2047));
        g.strength = num("x_gfx_strength", 100, 0, 100); g.vibrance = num("x_gfx_vibrance", 0, -100, 100); g.hue = num("x_gfx_hue", 0, -180, 180); g.shadows = num("x_gfx_shadows", 0, -50, 50); g.highlights = num("x_gfx_highlights", 0, -50, 50);
        g.blackPt = num("x_gfx_black", 0, 0, 40); g.whitePt = num("x_gfx_white", 100, 60, 100); g.gainR = num("x_gfx_gain_r", 0, -50, 50); g.gainG = num("x_gfx_gain_g", 0, -50, 50); g.gainB = num("x_gfx_gain_b", 0, -50, 50); g.fade = num("x_gfx_fade", 0, 0, 50);
        g.tone = num("x_gfx_tone", 0, 0, 3); g.toneStr = num("x_gfx_tone_str", 100, 0, 100); g.duoA = num("x_gfx_duo_a", 0x14203C, 0, 0xFFFFFF); g.duoB = num("x_gfx_duo_b", 0xFFD27F, 0, 0xFFFFFF);
        g.chroma = num("x_gfx_chroma", 0, 0, 100); g.pixel = num("x_gfx_pixel", 0, 0, 40); g.poster = num("x_gfx_poster", 0, 0, 16); g.outline = num("x_gfx_outline", 0, 0, 100); g.vigShape = num("x_gfx_vig_shape", 0, 0, 1); g.vigCol = num("x_gfx_vig_col", 0, 0, 0xFFFFFF);
        g.zoom = num("x_gfx_zoom", 100, 100, 400); g.panX = num("x_gfx_pan_x", 0, -100, 100); g.panY = num("x_gfx_pan_y", 0, -100, 100); g.mirror = num("x_gfx_mirror", 0, 0, 5);
        g.crtCurve = num("x_gfx_crt_curve", 0, 0, 100); g.crtMask = num("x_gfx_crt_mask", 0, 0, 100); g.crtGlow = num("x_gfx_crt_glow", 0, 0, 100); g.wobble = num("x_gfx_wobble", 0, 0, 100); g.flicker = num("x_gfx_flicker", 0, 0, 100); g.pulse = num("x_gfx_pulse", 0, 0, 100);
        g.monoAmt = num("x_gfx_mono_amt", 0, 0, 100); g.monoR = num("x_gfx_mono_r", 30, -100, 200); g.monoG = num("x_gfx_mono_g", 59, -100, 200); g.monoB = num("x_gfx_mono_b", 11, -100, 200); g.monoPreset = num("x_gfx_mono_preset", 0, 0, 9);
        g.cbSim = num("x_gfx_cb_sim", 0, 0, 4); g.cbSimStr = num("x_gfx_cb_sim_str", 100, 0, 100);
        g.gmAmt = num("x_gfx_gm_amt", 0, 0, 100); g.gmMid = num("x_gfx_gm_mid", 50, 10, 90); g.gmPreset = num("x_gfx_gm_preset", 0, 0, 20); g.gmA = num("x_gfx_gm_a", 0x000000, 0, 0xFFFFFF); g.gmB = num("x_gfx_gm_b", 0x808080, 0, 0xFFFFFF); g.gmC = num("x_gfx_gm_c", 0xFFFFFF, 0, 0xFFFFFF);
        g.stAmt = num("x_gfx_st_amt", 0, 0, 100); g.stBal = num("x_gfx_st_bal", 0, -50, 50); g.stSh = num("x_gfx_st_sh", 0x3373B3, 0, 0xFFFFFF); g.stHi = num("x_gfx_st_hi", 0xFFBF73, 0, 0xFFFFFF); g.dither = num("x_gfx_dither", 0, 0, 100);
        g.blurSoft = num("x_gfx_blur_soft", 0, 0, 100); g.blurSize = num("x_gfx_blur_size", 15, 10, 40); g.clarity = num("x_gfx_clarity", 0, -100, 100); g.glow = num("x_gfx_glow", 0, 0, 100); g.glowThr = num("x_gfx_glow_thr", 60, 0, 95);
        g.lutAmt = num("x_gfx_lut_amt", 100, 0, 100); g.lutFile = getValue("VoiceChat", "x_gfx_lut_file_dir", ""); g.smooth = flag("x_gfx_smooth", true);
        g.guides = flag("x_gfx_guides", false); g.gThirds = flag("x_gfx_g_thirds", false); g.gCross = flag("x_gfx_g_cross", false); g.gDot = flag("x_gfx_g_dot", false); g.gSafe = flag("x_gfx_g_safe", false);
        g.gAspect = num("x_gfx_g_aspect", 0, 0, 4); g.gCol = num("x_gfx_g_col", 0x66FF99, 0, 0xFFFFFF); g.gAlpha = num("x_gfx_g_alpha", 60, 10, 100); g.gSize = num("x_gfx_g_size", 14, 3, 80); g.gThick = num("x_gfx_g_thick", 2, 1, 4);
        g.shotFmt = num("x_gfx_shot_fmt", 0, 0, 1); g.jpgQ = num("x_gfx_jpg_q", 92, 50, 100); g.shotClip = flag("x_gfx_shot_clip", false); g.shotPattern = getValue("VoiceChat", "x_gfx_shot_pattern", "Tekken8_{date}_{time}"); if (g.shotPattern.empty() || g.shotPattern.size() > 80) g.shotPattern = "Tekken8_{date}_{time}";
        g.shotDirOwn = getValue("VoiceChat", "x_gfx_shot_folder_dir", ""); g.shotN = num("x_gfx_shot_n_dir", 1, 1, 999999);
        g.logFx = flag("x_gfx_log_fx", false); g.logFxDir = getValue("VoiceChat", "x_gfx_log_fx_dir", ""); g.logFrames = flag("x_gfx_log_frames", false); g.logFramesDir = getValue("VoiceChat", "x_gfx_log_frames_dir", ""); g.logSetup = flag("x_gfx_log_setup", false); g.logSetupDir = getValue("VoiceChat", "x_gfx_log_setup_dir", ""); g.logEng = flag("x_gfx_log_eng", false); g.logEngCnt = flag("x_gfx_log_eng_cnt", false); g.logEngDir = getValue("VoiceChat", "x_gfx_log_eng_dir", "");
    }
    {   // MATCHES & HISTORY and TOURNAMENT & TOOLS chapters
        const auto ov = [&](const std::string& p, OvCfg& o, const OvCfg& d) { o.on = flag((p + "_on").c_str(), d.on); o.x = num(p + "_x", d.x, 0, 100); o.y = num(p + "_y", d.y, 0, 95); o.size = num(p + "_size", d.size, 50, 400); o.alpha = num(p + "_alpha", d.alpha, 10, 100); o.col = num(p + "_col", d.col, 0, 0xFFFFFF); o.bg = num(p + "_bg", d.bg, 0, 0xFFFFFF); o.bgAlpha = num(p + "_bg_alpha", d.bgAlpha, 0, 100); o.round = num(p + "_round", d.round, 0, 30); o.border = flag((p + "_border").c_str(), d.border); o.borderCol = num(p + "_border_col", d.borderCol, 0, 0xFFFFFF); o.drag = flag((p + "_drag2").c_str(), true); o.pin = flag((p + "_pin").c_str(), false); o.w = num(p + "_w", 0, 0, 100); o.fstyle = num(p + "_fnt", 10, 0, 10); o.layout = num(p + "_layout", 0, 0, 2); o.align = num(p + "_align", d.align, 0, 2); };
        MhCfg& h = Ex.mh; const MhCfg hd;
        h.on = flag("x_mh_on2", true); h.recChars = flag("x_mh_rec_chars", true); h.recVoice = flag("x_mh_rec_voice", true); h.recName = flag("x_mh_rec_name", true); h.keepMax = num("x_mh_keep_max", 500, 20, 10000); h.keepNoLimit = flag("x_mh_keep_nolimit", false); h.keepDays = num("x_mh_keep_days", 0, 0, 3650); h.minSecs = num("x_mh_min_secs", 10, 0, 300); h.dir = getValue("VoiceChat", "x_mh_data_dir", "");
        ov("x_mh_lab", h.lab, hd.lab); h.labShow = num("x_mh_lab_show", 0, 0, 1); h.labSecs = num("x_mh_lab_secs", 12, 3, 60); h.labPlays = flag("x_mh_lab_plays", true); h.labNote = flag("x_mh_lab_note", true); h.labRecord = flag("x_mh_lab_record", true);
        ov("x_mh_ask", h.ask, hd.ask); h.askSecs = num("x_mh_ask_secs", 15, 3, 120); h.keyWin = keyOk(num("x_mh_key_win", 0, 0, 2047)); h.keyLoss = keyOk(num("x_mh_key_loss", 0, 0, 2047)); h.autoRes = num("x_mh_auto_res", 1, 0, 1); h.keySwapTiles = keyOk(num("x_mh_key_swap", 0, 0, 2047)); h.keySideDetect = keyOk(num("x_mh_key_side", 0, 0, 2047)); h.keyRec = keyOk(num("x_mh_key_rec", 0, 0, 2047)); h.keyAuto = keyOk(num("x_mh_key_auto", 0, 0, 2047)); h.rsLog = flag("x_mh_rs_log", false); h.offAuto = flag("x_mh_off_auto", true); h.offLink = flag("x_mh_off_link", true); h.offMe = num("x_mh_off_me", 0, 0, 1); h.roundsNeed = num("x_mh_rounds_need", 0, 0, 9); h.roundsLearned = num("x_mh_rounds_learned", 0, 0, 9); if (h.roundsLearned > 5) h.roundsLearned = 0;   // 9 was saved by a miscounted fight in build 274 and blocked every automatic result h.keyMark = keyOk(num("x_mh_key_mark", 0, 0, 2047)); h.keyLab = keyOk(num("x_mh_key_lab", 0, 0, 2047)); h.pins = getValue("VoiceChat", "x_mh_live_pins", ""); h.log = flag("x_mh_log", false); h.logDir = getValue("VoiceChat", "x_mh_log_dir", "");
        TtCfg& t = Ex.tt; const TtCfg td;
        t.meSide = num("x_tt_me_side", 0, 0, 1); t.linkResult = flag("x_tt_link_result2", true); t.linkSet = flag("x_tt_link_set2", true); t.offSets = flag("x_tt_off_sets", true); t.askWinner = flag("x_tt_ask_winner", false); t.firstTo = num("x_tt_first_to2", -1, -1, 30); t.autoNext = flag("x_tt_auto_next", true);
        t.round = getValue("VoiceChat", "x_tt_live_round", ""); t.p1 = getValue("VoiceChat", "x_tt_live_p1", ""); t.p2 = getValue("VoiceChat", "x_tt_live_p2", ""); t.roster = getValue("VoiceChat", "x_tt_live_roster", ""); t.s1 = num("x_tt_live_s1", 0, 0, 99); t.s2 = num("x_tt_live_s2", 0, 0, 99); t.gameOffset = num("x_tt_live_offset", 0, 0, 99);
        const auto unesc = [](std::string v) { std::string o; for (size_t i = 0; i < v.size(); ++i) { if (v[i] == '\\' && i + 1 < v.size() && v[i + 1] == 'n') { o += '\n'; ++i; } else o += v[i]; } return o; };
        t.notes = unesc(getValue("VoiceChat", "x_tt_notes", "")); t.picks = unesc(getValue("VoiceChat", "x_tt_picks", ""));
        t.resetMode = num("x_tt_reset_mode", 0, 0, 3); t.picShow = flag("x_tt_pic_show", true); t.hideMeName = flag("x_tt_hide_me", false); t.hideOppName = flag("x_tt_hide_opp", false); t.picBorder = flag("x_tt_pic_border", true); t.picThick = flag("x_tt_pic_thick", false);
        t.picBorderCol = num("x_tt_pic_border_col", 0xFFFFFF, 0, 0xFFFFFF); t.picSize = num("x_tt_pic_size", 100, 50, 200); t.picAlpha = num("x_tt_pic_alpha", 100, 10, 100); t.picTint = num("x_tt_pic_tint", 0, 0, 100); t.picTintCol = num("x_tt_pic_tint_col", 0x66FF99, 0, 0xFFFFFF); t.kCycle = keyOk(num("x_tt_key_cycle", 0, 0, 2047)); t.kRefresh = keyOk(num("x_tt_key_refresh", 0, 0, 2047)); t.kPics = keyOk(num("x_tt_key_pics", 0, 0, 2047));
        for (int m = 0; m < 2; ++m) { t.mtype[m] = num("x_tt_mtype" + std::to_string(m), 0, 0, 10); t.mcustom[m] = unesc(getValue("VoiceChat", "x_tt_mcustom" + std::to_string(m), "")).substr(0, 40); for (int w = 0; w < 2; ++w) t.overLvl[m][w] = num("x_tt_over" + std::to_string(m) + std::to_string(w), 0, 0, 3); }
        for (int m = 0; m < 2; ++m) for (int w = 0; w < 2; ++w) { const std::string k = std::to_string(m) + std::to_string(w); t.nameSrc[m][w] = num("x_tt_nsrc" + k, 0, 0, 2); t.picSrc[m][w] = num("x_tt_psrc" + k, 0, 0, 2); t.picSel[m][w] = num("x_tt_psel" + k, 0, 0, 9); t.nameMan[m][w] = unesc(getValue("VoiceChat", "x_tt_nman" + k, "")).substr(0, 40); }
        for (int l = 0; l < 4; ++l) for (int i = 0; i < 10; ++i) { std::string f = getValue("VoiceChat", "x_tt_lib" + std::to_string(l) + "_" + std::to_string(i), ""); if (f.find_first_of("\\/:") != std::string::npos || f.size() > 80) f.clear(); t.lib[l][i] = f; }
        { OvCfg labDef(88, 30, 90); labDef.on = true; ov("x_lab_box", Ex.labBox, labDef); }
        { FdNetCfg& f = Ex.fdn; const FdNetCfg d; ov("x_fd_box", f.box, d.box); f.promptWhen = num("x_fd_prompt_when", 0, 0, 3); f.preAccept = flag("x_fd_preaccept", true); f.keyMaster = keyOk(num("x_fd_key_master", 0, 0, 2047)); f.keyCentre = keyOk(num("x_fd_key_centre", 0, 0, 2047)); f.keyDetail = keyOk(num("x_fd_key_detail", 0, 0, 2047)); f.keyAllow = keyOk(num("x_fd_key_allow", 0, 0, 2047)); f.keyEmoji = keyOk(num("x_fd_key_emoji", 0, 0, 2047)); f.prompts = flag("x_fd_prompts", true); f.hold = num("x_fd_hold", 12, 5, 40); f.slide = num("x_fd_slide", 1, 0, 5); f.log = flag("x_fd_log", false); f.logDir = getValue("VoiceChat", "x_fd_log_dir", ""); }
        StageLoad(flag, num, keyOk); HudLoad(flag, num, keyOk);
        { EngNetCfg& e = Ex.enet; const EngNetCfg d; ov("x_gfx_net_box", e.box, d.box); e.on = flag("x_gfx_net_on", false); e.showOnline = flag("x_gfx_net_online", true); e.offlineNote = flag("x_gfx_net_offline", true); e.detail = num("x_gfx_net_detail", 0, 0, 2); e.sync = flag("x_gfx_net_sync", false); e.syncFps = flag("x_gfx_net_sync_fps", true); e.syncDelay = flag("x_gfx_net_sync_delay", true); e.hold = num("x_gfx_net_hold", 15, 5, 60); e.fightSend = num("x_gfx_net_fightsend", 0, 0, 3); e.keep = num("x_gfx_net_keep", 0, 0, 3); e.slide = num("x_gfx_net_slide", 1, 0, 5); e.key = keyOk(num("x_gfx_net_key", 0, 0, 2047)); }
        if (getValue("VoiceChat", "x_prompt_size_v2", "") != "1") { if (Ex.fdn.box.size == 90) Ex.fdn.box.size = 140; if (Ex.enet.box.size == 90) Ex.enet.box.size = 140; }   // the prompts were too small: the old default size moves once to the new one
        { EngOvCfg& e = Ex.eov; const EngOvCfg d; ov("x_gfx_ov_box", e.box, d.box); if (getValue("VoiceChat", "x_gfx_ov_sz_v2", "") != "1" && e.box.size == 90) e.box.size = 200;   /* the new default size (the old one, 90, was too small) */ e.rows = getValue("VoiceChat", "x_gfx_ov_rows", ""); e.rows.erase(std::remove_if(e.rows.begin(), e.rows.end(), [](char c) { return c != '0' && c != '1'; }), e.rows.end()); if (e.rows.size() > 128) e.rows.resize(128);
          e.layout = num("x_gfx_ov_layout", 0, 0, 1); e.labels = flag("x_gfx_ov_labels", true); e.titles = flag("x_gfx_ov_titles", false); e.warn = flag("x_gfx_ov_warn", false); e.liveDrag = flag("x_gfx_ov_live", false); e.slide = num("x_gfx_ov_slide", 1, 0, 5); e.upd = num("x_gfx_ov_upd", 250, 100, 2000); e.graphH = num("x_gfx_ov_graph", 100, 50, 300); e.key = keyOk(num("x_gfx_ov_key", 0, 0, 2047)); }
        ov("x_tt_sb", t.sb, td.sb); ov("x_tt_tm", t.tm, td.tm); ov("x_tt_nt", t.nt, td.nt); ov("x_tt_wn", t.wn, td.wn);
        for (int m = 0; m < 2; ++m) { t.myNamePick[m] = num("x_tt_mynamepick" + std::to_string(m), 0, 0, 1); for (int w = 0; w < 2; ++w) { const std::string k = std::to_string(m) + std::to_string(w); ov("x_tt_lb" + k, t.lb[m][w], td.lb[m][w]); t.lbSrc[m][w] = num("x_tt_lbsrc" + k, 1, 0, 4); t.lbCustom[m][w] = unesc(getValue("VoiceChat", "x_tt_lbcus" + k, "")).substr(0, 40); } }
        t.sbStyle = num("x_tt_sb_style", 0, 0, 2); t.sbNames = num("x_tt_sb_names", 1, 0, 2); t.sbMax = num("x_tt_sb_max", 18, 6, 40); t.sbSpacing = num("x_tt_sb_spacing", 450, 0, 3000); if (getValue("VoiceChat", "x_tt_sbsp_v2", "") != "1" && t.sbSpacing == 220) t.sbSpacing = 450;   // the new default (once) if (getValue("VoiceChat", "x_tt_sb_spacing_v2", "") != "1" && t.sbSpacing == 100) t.sbSpacing = 220;   /* v0.68_201: the old default 100 covered the round lights, so it moves once to the new default */ t.sbInfoMode = num("x_tt_sb_infomode", 0, 0, 3); t.sbScoreNear = num("x_tt_sb_scorenear", 70, 0, 100); t.sbBgMode = num("x_tt_sb_bgmode", 0, 0, 2); t.sbFade = num("x_tt_sb_fade", 50, 0, 100); t.sbBorderMode = num("x_tt_sb_bordermode", 0, 0, 2); t.sbBorderThick = num("x_tt_sb_borderthick", 100, 25, 400); t.sbNameSz = num("x_tt_sb_namesz", 100, 30, 300); t.sbScoreSz = num("x_tt_sb_scoresz", 100, 30, 300); t.sbInfoSz = num("x_tt_sb_infosz", 100, 30, 300); t.nameWait = num("x_tt_name_wait", 2, 0, 6); t.oppNameCon = num("x_tt_oppname_con", 0, 0, 2); t.oppNameSteam = num("x_tt_oppname_pc", 0, 0, 2); t.prevKeep = flag("x_tt_prev_keep", false); t.oppNameFb = flag("x_tt_oppname_fb", true); t.sbRound = flag("x_tt_sb_round", true); t.sbFt = flag("x_tt_sb_ft", true); t.sbScores = flag("x_tt_sb_scores", true); t.sbGame = flag("x_tt_sb_game", true); t.sbRounds = flag("x_tt_sb_rounds", true); t.winSecs = num("x_tt_win_secs", 8, 2, 60);
        t.tmMode = num("x_tt_tm_mode", 0, 0, 1); t.tmMin = num("x_tt_tm_min", 5, 0, 180); t.tmSec = num("x_tt_tm_sec", 0, 0, 59); t.tmBeep = flag("x_tt_tm_beep", false); t.tmFlash = flag("x_tt_tm_flash", true); t.tmWarn = num("x_tt_tm_warn", 30, 0, 600);
        t.ntLines = num("x_tt_nt_lines", 4, 1, 12);
        t.obs = flag("x_tt_obs", false); t.dir = getValue("VoiceChat", "x_tt_data_dir", ""); t.setLog = flag("x_tt_set_log3", true); t.setSeries = flag("x_tt_set_series2", true); t.kSetLog = keyOk(num("x_tt_key_setlog", 0, 0, 2047)); t.setKeep = num("x_tt_set_keep2", 500, 20, 10000); t.setNoLimit = flag("x_tt_set_nolimit", false); t.log = flag("x_tt_log", false); t.logDir = getValue("VoiceChat", "x_tt_log_dir", "");
        t.kP1Up = keyOk(num("x_tt_key_p1up", 0, 0, 2047)); t.kP1Dn = keyOk(num("x_tt_key_p1dn", 0, 0, 2047)); t.kP2Up = keyOk(num("x_tt_key_p2up", 0, 0, 2047)); t.kP2Dn = keyOk(num("x_tt_key_p2dn", 0, 0, 2047)); t.kNew = keyOk(num("x_tt_key_new", 0, 0, 2047)); t.kTm = keyOk(num("x_tt_key_timer", 0, 0, 2047)); t.kTmReset = keyOk(num("x_tt_key_timer_reset", 0, 0, 2047)); t.kSb = keyOk(num("x_tt_key_sb", 0, 0, 2047)); t.kHide = keyOk(num("x_tt_key_hide", 0, 0, 2047)); t.kMaster = keyOk(num("x_tt_key_master", 0, 0, 2047)); t.master = flag("x_tt_master2", false); t.myKey = std::strtoull(getValue("VoiceChat", "x_tt_my_key", "0").c_str(), nullptr, 10); t.serOn = flag("x_tt_ser_on", true); t.serOff = flag("x_tt_ser_off", true); t.endOn = num("x_tt_end_on", 0, 0, 4); t.sbWhere = num("x_tt_where", 0, 0, 4); if (getValue("VoiceChat", "x_tt_whereV", "") != "2") { static const int mv[5] = {0, 0, 1, 3, 4}; t.sbWhere = mv[t.sbWhere]; }   /* builds before 263 numbered the choices differently: moved over once (old default "off in the main menu" and "only fight or warm-up" both became "only in a fight, warm-up, practice or match") */ t.endOff = num("x_tt_end_off", 0, 0, 3); t.startMode = num("x_tt_start_mode", 0, 0, 1); t.kTmBox = keyOk(num("x_tt_key_tmbox", 0, 0, 2047)); t.kNtBox = keyOk(num("x_tt_key_ntbox", 0, 0, 2047)); t.kWnBox = keyOk(num("x_tt_key_wnbox", 0, 0, 2047)); t.kCoin = keyOk(num("x_tt_key_coin", 0, 0, 2047)); t.kPick = keyOk(num("x_tt_key_pick", 0, 0, 2047));
    }
    {   // MOVESET SELECTOR chapter
        MvsCfg& m = Ex.mvs;
        m.exe = getValue("VoiceChat", "x_mvs_exe_dir", ""); m.lib = getValue("VoiceChat", "x_mvs_lib_dir", ""); m.polDir = getValue("VoiceChat", "x_mvs_pol_dir", ""); m.codec = num("x_mvs_codec", 0, 0, 3); m.cats = num("x_mvs_cats", 1, 0, 2); m.noArchive = flag("x_mvs_noarch", false);
        m.dryFirst = flag("x_mvs_check", false); m.ack = flag("x_mvs_ack", true); m.sort = num("x_mvs_sort", 0, 0, 7); m.hide7 = flag("x_mvs_hide7", false);
        m.oppGames = num("x_mvs_opp_games", 0, 0, 2); m.oppFmt = num("x_mvs_opp_fmt", 1, 1, 3);
        for (int sc = 0; sc < 2; ++sc) {
            const std::string pf = "x_mvs_pre" + std::to_string(sc);
            m.preN[sc] = num(pf + "_n", 0, 0, 10); m.preAct[sc] = num(pf + "_act", -1, -1, 9); m.preWhere[sc] = num(pf + "_where", sc == 0 ? 0 : 1, 0, 2);
            for (int i = 0; i < 10; ++i) {
                const std::string v = getValue("VoiceChat", pf + "_" + std::to_string(i), ""); const size_t bar = v.find('|');
                m.pre[sc][i] = {}; if (bar != std::string::npos) { m.pre[sc][i].mode = std::clamp(atoi(v.c_str()), 1, 2); m.pre[sc][i].file = v.substr(bar + 1); }
                m.preKey[sc][i] = keyOk(num("x_mvs_pkey" + std::to_string(sc) + "_" + std::to_string(i), 0, 0, 2047));
            }
            for (int i = 0; i < m.preN[sc]; ++i) if (m.pre[sc][i].file.empty() && m.pre[sc][i].mode == 2) { m.preN[sc] = i; break; }
            if (m.preAct[sc] >= m.preN[sc]) m.preAct[sc] = -1;
        }
        m.log = flag("x_mvs_log", false); m.logDir = getValue("VoiceChat", "x_mvs_log_dir", "");
        m.gameDir = getValue("VoiceChat", "x_mvs_game_dir", ""); m.game = getValue("VoiceChat", "x_mvs_game", ""); m.autoBuild = flag("x_mvs_auto", false); m.autoCats = num("x_mvs_auto_cats", 1, 0, 2); m.autoCodec = num("x_mvs_auto_codec", 0, 0, 3); m.autoUpd = num("x_mvs_auto_upd", 0, 0, 1); m.checkWhen = num("x_mvs_check_when", 0, 0, 2); m.warnOld = flag("x_mvs_warn_old", true); m.offer = flag("x_mvs_offer", true); m.srcMask = num("x_mvs_src", 63, 0, 63); m.fmtFilter = num("x_mvs_fmt", 0, 0, 2); m.remPlayers = flag("x_mvs_rem_p", false); m.remChars = flag("x_mvs_rem_c", false); m.remWhich = num("x_mvs_rem_which", 0, 0, 2); m.remKeep = num("x_mvs_rem_keep", 0, 0, 1); if (m.remKeep == 0) { m.remPlayers = false; m.remChars = false; }   /* "until the game restarts": the two ticks start off again each game */  m.remMode = num("x_mvs_rem_mode", 0, 0, 2); m.remMenuIdx = num("x_mvs_rem_menu", 0, 0, 3); m.remFightIdx = num("x_mvs_rem_fight", 0, 0, 4); m.remLow = flag("x_mvs_rem_low", true); m.remGuardIdx = num("x_mvs_rem_guard", 2, 0, 4); m.resOn = flag("x_mvs_res_on", false); m.resLive = flag("x_mvs_res_live", true); m.recFast = flag("x_mvs_rec_fast", true); m.keyRecGo = keyOk(num("x_mvs_key_rec", 0, 0, 2047)); m.keyRecStop = keyOk(num("x_mvs_key_recstop", 0, 0, 2047)); m.keyP1 = keyOk(num("x_mvs_key_p1", 0, 0, 2047)); m.chgMode[0] = num("x_mvs_chg_mode0", 0, 0, 2); m.chgMode[1] = num("x_mvs_chg_mode1", 0, 0, 2); m.chgPick[0] = getValue("VoiceChat", "x_mvs_chg_pick0", ""); m.chgPick[1] = getValue("VoiceChat", "x_mvs_chg_pick1", ""); m.mokuNoRepeat = flag("x_mvs_moku_norep", true); m.mokuPool = num("x_mvs_moku_pool", 0, 0, 1); m.onTiming = num("x_mvs_on_timing", 0, 0, 1); m.offDelayIdx = num("x_mvs_off_delay", 4, 0, 6); m.offIntro = num("x_mvs_off_intro", 0, 0, 1); m.onlIntro = num("x_mvs_onl_intro", 0, 0, 1); m.onlIntroTied = flag("x_mvs_onl_intro_tied", true); m.allowFly = flag("x_mvs_allow_fly", true); m.allowMoku = flag("x_mvs_allow_moku", true); m.onPlay = flag("x_mvs_on_play", true); m.keyRestore = keyOk(num("x_mvs_key_restore", 0, 0, 2047)); m.badge = flag("x_mvs_badge", false); m.charNumOnly = flag("x_mvs_char_numonly", false); m.badgeSize = num("x_mvs_badge_size", 170, 100, 400); m.badgeWhen = num("x_mvs_badge_when", 0, 0, 4); m.badgePrevKeep = flag("x_mvs_badge_prev", false); if (getValue("VoiceChat", "x_mvs_badge_v", "").empty() && m.badgeSize == 150) m.badgeSize = 170;   // the old default (150) becomes the new default (170) once; any other size you chose stays for (int q = 0; q < 4; ++q) m.stepKey[q / 2][q % 2] = keyOk(num("x_mvs_pkeystep" + std::to_string(q), 0, 0, 2047)); m.onWatch = num("x_mvs_on_watch", 0, 0, 1); m.onlMode = num("x_mvs_onl_mode", 0, 0, 2); m.onlPool = num("x_mvs_onl_pool", 0, 0, 1); m.onlTiming = num("x_mvs_onl_timing", 0, 0, 1); m.onlPick = getValue("VoiceChat", "x_mvs_onl_pick", ""); m.onlNoRepeat = flag("x_mvs_onl_norep", true); m.keyOnPlay = keyOk(num("x_mvs_key_onplay", 0, 0, 2047)); m.keyP2 = keyOk(num("x_mvs_key_p2", 0, 0, 2047));
    }
    EngineLoadSettings();
    ExtrasApplyRuntime();
}

// Streamer mode: long numbers (Steam IDs) and opponent names are hidden in the overlay, pop-ups and chat.
static std::string HideIds(const std::string& s) {
    if (!Ex.streamer) return s;
    std::string out;
    for (size_t i = 0; i < s.size();) {
        if (std::isdigit(static_cast<unsigned char>(s[i]))) {
            size_t j = i; while (j < s.size() && std::isdigit(static_cast<unsigned char>(s[j]))) ++j;
            if (j - i >= 15) out += "<hidden>"; else out.append(s, i, j - i);
            i = j;
        } else out += s[i++];
    }
    return out;
}
static std::string HideName(const std::string& s) { return Ex.streamer ? std::string("Player") : s; }

// While a preview is showing and the menu is open, an overlay element can be dragged with the left mouse button
// (drag it where the menu does not cover it). xPct is the horizontal centre, yPct the top edge, both in % of the screen.
// "Also with the menu closed" (Camera tab > mouse for camera windows and boxes): while the game window is in front and the menu is closed, the mouse position and left button are read here
// and fed to the camera windows and overlay boxes. The game only loses the mouse while the pointer is over one of them (the same hook the browser windows use).
static bool ovLiveActive = false, ovLiveOk = false;
static std::vector<std::pair<ImVec2, ImVec2>> ovLiveRects, ovLiveRectsPrev;   // the windows / boxes that registered themselves last frame and this frame
static void OvLiveRegister(ImVec2 a, ImVec2 b) { if (ovLiveActive) ovLiveRects.emplace_back(a, b); }
// Every overlay box that is drawn reports where it is (this frame's list; last frame's list is what the Info overlay slides away from). Cheap: a few rectangles, no allocation after the first frames.
static std::vector<std::pair<ImVec2, ImVec2>> ovBusy, ovBusyPrev;
static int tileHotFrame = -10;   // the frame in which the mouse was over my in-fight tile (the menu is open): the camera windows do not start a drag then
static bool sideMenuOpen = false;   // the side menu of a panel icon (SideCore.h) is open: panels do not take drags or clicks meanwhile
static ImVec2 ovLastMn{}, ovLastMx{};   // the box of the overlay that was drawn last (the scoreboard reads it for its side icon)
static void OvBusyAdd(ImVec2 a, ImVec2 b) { ovLastMn = a; ovLastMx = b; if (b.x > a.x + 2.0f && b.y > a.y + 2.0f && ovBusy.size() < 64) ovBusy.emplace_back(a, b); }
static void OvLiveMouseTick(ImGuiIO& io) {
    static bool prevDown = false, wasOver = false;
    ovLiveRectsPrev.swap(ovLiveRects); ovLiveRects.clear();
    ovBusyPrev.swap(ovBusy); ovBusy.clear();
    HWND hw = static_cast<HWND>(globals::mainWindow);
    if (Ex.ovMouseMode != 1 || isOpen || !hw || GetForegroundWindow() != hw) { ovLiveActive = false; prevDown = false; wasOver = false; return; }
    POINT pt{}; if (!GetCursorPos(&pt) || !ScreenToClient(hw, &pt)) { ovLiveActive = false; return; }
    const ImVec2 pos(static_cast<float>(pt.x), static_cast<float>(pt.y));
    const bool down = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    bool over = false; for (const auto& r : ovLiveRectsPrev) if (pos.x >= r.first.x - 4 && pos.x <= r.second.x + 4 && pos.y >= r.first.y - 4 && pos.y <= r.second.y + 4) { over = true; break; }
    if (down && wasOver) over = true;   // dragging: the game stays blocked even if the pointer slips off the window
    ovLiveActive = true;
    io.MousePos = pos; io.MouseDown[0] = down; io.MouseClicked[0] = down && !prevDown; io.MouseReleased[0] = !down && prevDown; io.MouseClickedPos[0] = pos; io.WantCaptureMouse = false;
    if (over) { webBlockMouse = true; webHoverMask = true; }   // (the browser-window code clears these again at the start of every frame)
    prevDown = down; wasOver = over;
}
static void PreviewDrag(ImVec2 mn, ImVec2 mx, int& xPct, int& yPct, int yMin, float mirrorW = 0.0f) {   // mirrorW > 0: the box is drawn mirrored (me on the right): the saved percent is the mirrored one
    if (!isOpen && !(ovLiveActive && ovLiveOk)) return;
    if (sideMenuOpen) return;
    const ImGuiIO& io = ImGui::GetIO();
    static int* active = nullptr;
    const bool over = io.MousePos.x >= mn.x && io.MousePos.x <= mx.x && io.MousePos.y >= mn.y && io.MousePos.y <= mx.y;
    if (!active && over && ImGui::IsMouseClicked(0) && !io.WantCaptureMouse && ImGui::GetFrameCount() - tileHotFrame > 1) active = &xPct;
    if (active == &xPct) {
        if (ImGui::IsMouseDown(0) && io.DisplaySize.x > 0 && io.DisplaySize.y > 0) {
            xPct = std::clamp(static_cast<int>(std::lround((mirrorW > 0.0f ? io.DisplaySize.x - mirrorW - io.MousePos.x : io.MousePos.x) / io.DisplaySize.x * 100.0f)), 0, 100);
            yPct = std::clamp(static_cast<int>(std::lround((io.MousePos.y - (mx.y - mn.y) * 0.5f) / io.DisplaySize.y * 100.0f)), yMin, 90);
        } else { active = nullptr; SaveAllSettings(); }
    }
}
