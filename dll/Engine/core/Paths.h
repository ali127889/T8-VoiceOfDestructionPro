#pragma once
// Where the engine part keeps its files: <folder of the mod>\T8FrameOfDestruction\engine\ (pattern cache, the optional FSR file).
#include <string>

namespace t8e::Paths {

void Initialize(void* dllModule);
const std::wstring& EngineDirectory();
std::wstring PatternsCache();
std::wstring FsrDll(); // AMD's file, found next to the mod (see the readme)
std::string Narrow(const std::wstring& wide);

} // namespace t8e::Paths
