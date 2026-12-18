#pragma once
// Bridge between the mod (menu code, which includes its headers inside namespace menu) and the motbin reader / converter in this folder.
// Only plain types here, so this header is safe to include at the top of menu.cpp, outside the namespace.
#include <cstdint>
#include <string>
namespace motbridge {
// Read moveset.motbin from a moveset folder (UTF-8 path), turn it into the form the game keeps in memory and put it on a fighter.
// slot 0/1 = player 1/2. playerAddr = the fighter's block in memory, motOff = where the fighter keeps its moveset pointer.
// The fighter's own moveset is kept so Restore can put it back. Only the moves are replaced (the animations stay the fighter's own).
bool Inject(const std::string& folderUtf8, int slot, uintptr_t playerAddr, uintptr_t motOff, std::string& msg);
bool Restore(int slot, uintptr_t playerAddr, uintptr_t motOff, std::string& msg);
bool CanRestore(int slot);
// Read the fighter's moveset out of the running game and save it as a moveset folder: moveset.motbin + moveset.ini (the loader format used by the Mods\\Movesets folder).
// destFolder is created. charaCode e.g. "grl", charName e.g. "Kazuya", gameVersion goes into moveset.ini. moves = number of moves saved.
bool Extract(uintptr_t playerAddr, uintptr_t motOff, const std::string& destFolder, const std::string& charaCode, const std::string& charName, const std::string& gameVersion, uint64_t& moves, std::string& msg);
// Read a moveset folder, rebuild it, and say whether the rebuilt file is byte for byte the file on disk (proves the file is read correctly). moves = number of moves.
bool CheckFolder(const std::string& folderUtf8, uint64_t& moves, bool& exact, std::string& msg);
}
