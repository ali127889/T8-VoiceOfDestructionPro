// HIT EFFECTS: the user's own pictures and sounds (v0.68_251). Included INSIDE namespace menu (after HitFxCore.h and HitFxSound.h); the system headers
// (<wincodec.h>, <commdlg.h>) are included at the top of menu.cpp.
// A helper thread reads the two folders (pictures: PNG, JPG, BMP, decoded by Windows itself, each scaled to fit a 128 x 128 cell; sounds: 16-bit WAV).
// The game thread only picks up the finished result. Nothing is loaded while the hit effects have never been switched on and the chapter was never opened.
// The mod never deletes or renames a file of the user's.
static std::filesystem::path HfDir(int which) {   // 0 pictures, 1 sounds
    const std::string& d = which ? hitfx::cfg.sndDir : hitfx::cfg.picDir;
    if (!d.empty()) return WidenUtf8(d);
    return SettingsDir() / L"HitEffects" / (which ? L"Sounds" : L"Pictures");
}
static std::string HfLower(std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
static bool HfPicExt(const std::filesystem::path& p) { const std::string e = HfLower(Utf8(p.extension().wstring())); return e == ".png" || e == ".jpg" || e == ".jpeg" || e == ".bmp"; }
static bool HfSndExt(const std::filesystem::path& p) { return HfLower(Utf8(p.extension().wstring())) == ".wav"; }

static std::filesystem::path hfDirP, hfDirS;   // the two folders, read on the game thread before a scan starts
static std::atomic<int> hfScanState{0};   // 0 never, 1 running, 2 done
static std::atomic<bool> hfRescan{false}, hfWanted{false};
static std::mutex hfResMx; static bool hfResReady = false;
static std::vector<hitfx::PicInfo> hfResPics; static std::shared_ptr<std::vector<uint8_t>> hfResSheet; static std::vector<hitfx::SndInfo> hfResSnds; static std::string hfResNote;
static std::string hfNote;   // a line under the lists ("3 pictures, 1 sound could not be read")

static bool HfDecode(const std::filesystem::path& f, int& w, int& h, uint8_t* cell) {   // fills one 128 x 128 RGBA cell of the sheet (the picture centred in it)
    IWICImagingFactory* fac = nullptr; IWICBitmapDecoder* dec = nullptr; IWICBitmapFrameDecode* fr = nullptr; IWICBitmapScaler* sc = nullptr; IWICFormatConverter* cv = nullptr; bool ok = false;
    do {
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&fac)))) break;
        if (FAILED(fac->CreateDecoderFromFilename(f.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &dec))) break;
        if (FAILED(dec->GetFrame(0, &fr))) break;
        UINT iw = 0, ih = 0; if (FAILED(fr->GetSize(&iw, &ih)) || !iw || !ih || iw > 8192 || ih > 8192) break;
        const double k = (std::min)(static_cast<double>(hitfx::kCell) / iw, static_cast<double>(hitfx::kCell) / ih);
        const UINT tw = (std::max)(1u, (std::min)(static_cast<UINT>(hitfx::kCell), static_cast<UINT>(iw * k + 0.5))), th = (std::max)(1u, (std::min)(static_cast<UINT>(hitfx::kCell), static_cast<UINT>(ih * k + 0.5)));
        if (FAILED(fac->CreateBitmapScaler(&sc)) || FAILED(sc->Initialize(fr, tw, th, WICBitmapInterpolationModeFant))) break;
        if (FAILED(fac->CreateFormatConverter(&cv)) || FAILED(cv->Initialize(sc, GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom))) break;
        std::vector<uint8_t> px(static_cast<size_t>(tw) * th * 4);
        if (FAILED(cv->CopyPixels(nullptr, tw * 4, static_cast<UINT>(px.size()), px.data()))) break;
        const UINT ox = (hitfx::kCell - tw) / 2, oy = (hitfx::kCell - th) / 2;
        for (UINT y = 0; y < th; ++y) for (UINT x = 0; x < tw; ++x) {
            const uint8_t* s = &px[(static_cast<size_t>(y) * tw + x) * 4]; uint8_t* d = cell + (static_cast<size_t>(y + oy) * hitfx::kAtlas + (x + ox)) * 4;   // a cell is read inside the big sheet: the row step is the sheet's width
            d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; d[3] = s[3];
        }
        w = static_cast<int>(tw); h = static_cast<int>(th); ok = true;
    } while (false);
    if (cv) cv->Release(); if (sc) sc->Release(); if (fr) fr->Release(); if (dec) dec->Release(); if (fac) fac->Release();
    return ok;
}
static void HfScanThread() {
    const bool coOk = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED));
    std::vector<hitfx::PicInfo> np; std::vector<hitfx::SndInfo> ns; auto sheet = std::make_shared<std::vector<uint8_t>>(static_cast<size_t>(hitfx::kAtlas) * hitfx::kAtlas * 4, 0);
    int badP = 0, badS = 0, extraP = 0; std::error_code ec;
    try {
        const auto pd = hfDirP; std::filesystem::create_directories(pd, ec);
        std::vector<std::filesystem::path> files; for (const auto& e : std::filesystem::directory_iterator(pd, ec)) { if (ec) break; if (e.is_regular_file(ec) && HfPicExt(e.path())) files.push_back(e.path()); }
        std::sort(files.begin(), files.end(), [](const auto& a, const auto& b) { return HfLower(Utf8(a.filename().wstring())) < HfLower(Utf8(b.filename().wstring())); });
        for (const auto& f : files) {
            if (np.size() >= static_cast<size_t>(hitfx::kMaxPics)) { ++extraP; continue; }
            hitfx::PicInfo pi; pi.name = Utf8(f.filename().wstring()); const auto sz = std::filesystem::file_size(f, ec);
            const int idx = static_cast<int>(np.size());
            if (ec) pi.why = "the file cannot be read"; else if (sz > 8u * 1024u * 1024u) pi.why = "bigger than 8 MB"; else if (!coOk) pi.why = "Windows picture reader not available"; else if (HfDecode(f, pi.w, pi.h, sheet->data() + (static_cast<size_t>(idx / 8) * hitfx::kCell * hitfx::kAtlas + static_cast<size_t>(idx % 8) * hitfx::kCell) * 4)) pi.ok = true; else pi.why = "Windows could not open it as a PNG / JPG / BMP picture";
            if (!pi.ok) ++badP;
            np.push_back(std::move(pi));
        }
        const auto sd = hfDirS; std::filesystem::create_directories(sd, ec);
        std::vector<std::filesystem::path> sf; for (const auto& e : std::filesystem::directory_iterator(sd, ec)) { if (ec) break; if (e.is_regular_file(ec) && HfSndExt(e.path())) sf.push_back(e.path()); }
        std::sort(sf.begin(), sf.end(), [](const auto& a, const auto& b) { return HfLower(Utf8(a.filename().wstring())) < HfLower(Utf8(b.filename().wstring())); });
        size_t totalBytes = 0;
        for (const auto& f : sf) {
            if (ns.size() >= static_cast<size_t>(hitfx::kMaxSnds)) break;
            hitfx::SndInfo si; si.name = Utf8(f.filename().wstring()); const auto sz = std::filesystem::file_size(f, ec);
            if (ec) { si.why = "cannot be read"; }
            else if (sz > 2u * 1024u * 1024u) si.why = "bigger than 2 MB";
            else if (totalBytes + sz > 24u * 1024u * 1024u) si.why = "too many sounds loaded (24 MB limit)";
            else {
                std::ifstream in(f, std::ios::binary); si.wav.assign(static_cast<size_t>(sz), 0); in.read(reinterpret_cast<char*>(si.wav.data()), static_cast<std::streamsize>(sz));
                if (in && hfsnd::Parse16(si.wav, si.why, si.ms)) { si.ok = true; totalBytes += static_cast<size_t>(sz); } else { if (si.why.empty()) si.why = "cannot be read"; si.wav.clear(); si.wav.shrink_to_fit(); }
            }
            if (!si.ok) ++badS; ns.push_back(std::move(si));
        }
    } catch (...) {}
    std::string note; if (badP) note += std::to_string(badP) + " picture(s) could not be read. "; if (extraP) note += std::to_string(extraP) + " picture(s) over the limit of 64 are not loaded. "; if (badS) note += std::to_string(badS) + " sound(s) cannot be used (see the list).";
    { std::lock_guard<std::mutex> lk(hfResMx); hfResPics = std::move(np); hfResSheet = sheet; hfResSnds = std::move(ns); hfResNote = note; hfResReady = true; }
    if (coOk) CoUninitialize();
    hfScanState = 2;
}
// ---- the user's files: delete (to the Recycle Bin, so it can be taken back), rename, show in Explorer. Only plain file names inside the mod's own picture / sound folder are accepted.
static bool HfPlainName(const std::string& n) { return !n.empty() && n.find_first_of("\\/:*?\"<>|") == std::string::npos && n != "." && n != ".."; }
static bool HfDeleteFile(int which, const std::string& name) {
    if (!HfPlainName(name)) return false; std::error_code ec; const auto f = HfDir(which) / std::filesystem::path(WidenUtf8(name)); if (!std::filesystem::is_regular_file(f, ec)) return false;
    std::wstring from = f.wstring(); from.push_back(L'\0'); from.push_back(L'\0');
    SHFILEOPSTRUCTW op{}; op.wFunc = FO_DELETE; op.pFrom = from.c_str(); op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;
    return SHFileOperationW(&op) == 0 && !op.fAnyOperationsAborted;
}
static bool HfRenameFile(int which, const std::string& oldName, std::string newBase) {   // the new name keeps the old extension
    if (!HfPlainName(oldName) || !HfPlainName(newBase)) return false; const std::filesystem::path o = std::filesystem::path(WidenUtf8(oldName)); const std::wstring ext = o.extension().wstring();
    std::wstring nb = WidenUtf8(newBase); if (nb.size() < ext.size() || _wcsicmp(nb.c_str() + nb.size() - ext.size(), ext.c_str()) != 0) nb += ext;
    std::error_code ec; const auto d = HfDir(which); const auto from = d / o, to = d / std::filesystem::path(nb);
    if (!std::filesystem::is_regular_file(from, ec) || std::filesystem::exists(to, ec)) return false;
    return MoveFileW(from.c_str(), to.c_str()) != 0;
}
static void HfShowFile(int which, const std::string& name) { if (!HfPlainName(name)) { return; } const auto f = HfDir(which) / std::filesystem::path(WidenUtf8(name)); const std::wstring a = L"/select,\"" + f.wstring() + L"\""; ShellExecuteW(nullptr, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); }
static void HfStartScan() { int exp = 0; if (hfScanState.load() == 1) { hfRescan = true; return; } hfDirP = HfDir(0); hfDirS = HfDir(1); hfScanState = 1; hfRescan = false; std::thread(HfScanThread).detach(); (void)exp; }
static void HfTick() {   // every frame (cheap): start the first scan when something needs the files, and pick up a finished scan
    if (hfScanState.load() == 0 && (hitfx::cfg.on || hitfx::cfg.sndOn || hfWanted.load())) HfStartScan();
    if (hfScanState.load() == 2 && hfRescan.exchange(false)) HfStartScan();
    if (!hfResReady) return;
    std::vector<hitfx::PicInfo> np; std::shared_ptr<std::vector<uint8_t>> sheet; std::vector<hitfx::SndInfo> ns; std::string note;
    { std::lock_guard<std::mutex> lk(hfResMx); if (!hfResReady) return; np = std::move(hfResPics); sheet = hfResSheet; ns = std::move(hfResSnds); note = hfResNote; hfResReady = false; }
    for (auto& p : np) { const auto it = hitfx::cfg.picSet.find(p.name); if (it != hitfx::cfg.picSet.end()) p.s = it->second; }
    for (auto& s : ns) { const auto it = hitfx::cfg.sndSet.find(s.name); if (it != hitfx::cfg.sndSet.end()) s.s = it->second; }
    int okP = 0; for (const auto& p : np) if (p.ok) ++okP;
    { std::lock_guard<std::mutex> lk(hitfx::dataMx); hitfx::pics = std::move(np); hitfx::snds = std::move(ns); hitfx::atlas = sheet; ++hitfx::atlasVer; hitfx::parts.clear(); }
    hitfx::picCount = okP; hfNote = note;
}

// ---- folder tools (each on its own thread: a window that waits for the user must never stop the game)
static std::mutex hfDlgMx; static std::string hfDlgResult; static int hfDlgFor = -1, hfDlgMode = 0; static std::atomic<bool> hfDlgBusy{false};   // mode 0 choose the folder, 1 choose it and move my files there
static std::vector<std::string> hfAddResult; static int hfAddFor = 0;
static void HfOpenFolder(int which) { std::error_code ec; const auto d = HfDir(which); std::filesystem::create_directories(d, ec); ShellExecuteW(nullptr, L"open", d.c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
static void HfBrowse(int which, int mode) {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    wchar_t name[MAX_PATH]{}; BROWSEINFOW bi{}; bi.lpszTitle = which ? L"Folder for your own hit effect sounds" : L"Folder for your own hit effect pictures"; bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE; bi.pszDisplayName = name;
    std::string out;
    if (PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi)) { wchar_t path[MAX_PATH]{}; if (SHGetPathFromIDListW(pidl, path)) out = Utf8(std::wstring(path)); CoTaskMemFree(pidl); }
    { std::lock_guard<std::mutex> lk(hfDlgMx); hfDlgResult = out; hfDlgFor = which; hfDlgMode = mode; }
    CoUninitialize(); hfDlgBusy = false;
}
static void HfStartBrowse(int which, int mode) { if (hfDlgBusy.exchange(true)) return; std::thread(HfBrowse, which, mode).detach(); }
static void HfMoveFiles(int which, std::filesystem::path from, std::filesystem::path to) {   // copies the files over and removes the old copies only after the copy worked
    std::error_code ec; std::filesystem::create_directories(to, ec); int n = 0;
    for (const auto& e : std::filesystem::directory_iterator(from, ec)) {
        if (ec) break; if (!e.is_regular_file(ec)) continue; if (which == 0 ? !HfPicExt(e.path()) : !HfSndExt(e.path())) continue;
        const auto dst = to / e.path().filename(); if (std::filesystem::exists(dst, ec)) continue;
        std::filesystem::copy_file(e.path(), dst, ec); if (!ec) { std::filesystem::remove(e.path(), ec); ++n; }
    }
    hfRescan = true;
}
static void HfAdd(int which) {   // the normal "open files" window; the chosen files are COPIED into the folder (the originals stay where they are)
    wchar_t buf[8192]{}; OPENFILENAMEW ofn{}; ofn.lStructSize = sizeof(ofn); ofn.lpstrFile = buf; ofn.nMaxFile = 8191; ofn.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrFilter = which ? L"WAV sounds (*.wav)\0*.wav\0\0" : L"Pictures (*.png;*.jpg;*.jpeg;*.bmp)\0*.png;*.jpg;*.jpeg;*.bmp\0\0"; ofn.lpstrTitle = which ? L"Add your own sounds" : L"Add your own pictures";
    if (GetOpenFileNameW(&ofn)) {
        std::vector<std::filesystem::path> chosen; const std::wstring first(buf);
        const wchar_t* p = buf + first.size() + 1;
        if (*p == 0) chosen.emplace_back(first); else { const std::filesystem::path dir(first); while (*p) { chosen.push_back(dir / std::wstring(p)); p += wcslen(p) + 1; } }
        std::error_code ec; const auto to = HfDir(which); std::filesystem::create_directories(to, ec);
        for (const auto& f : chosen) {
            if (which == 0 ? !HfPicExt(f) : !HfSndExt(f)) continue;
            auto dst = to / f.filename(); for (int k = 2; std::filesystem::exists(dst, ec) && k < 100; ++k) dst = to / (f.stem().wstring() + L"_" + std::to_wstring(k) + f.extension().wstring());
            std::filesystem::copy_file(f, dst, ec);
        }
        hfRescan = true;
    }
    hfDlgBusy = false;
}
static void HfStartAdd(int which) { if (hfDlgBusy.exchange(true)) return; std::thread(HfAdd, which).detach(); }
static void HfDialogTick() {   // every frame while the chapter is open: act on a finished folder window
    std::string res; int which = -1, mode = 0; { std::lock_guard<std::mutex> lk(hfDlgMx); if (hfDlgFor >= 0) { res = hfDlgResult; which = hfDlgFor; mode = hfDlgMode; hfDlgFor = -1; hfDlgResult.clear(); } }
    if (which < 0 || res.empty()) return;
    const auto from = HfDir(which); std::string& slot = which ? hitfx::cfg.sndDir : hitfx::cfg.picDir; slot = res; SaveAllSettings();
    if (mode == 1) std::thread(HfMoveFiles, which, from, HfDir(which)).detach(); else hfRescan = true;
}
