#pragma once
// Small stand-ins for three helper classes of the original tool that the motbin reader does not really need here
// (move / animation NAME lookup and a few game constants). Names are only used for display, never for the data.
#include <cstdint>
#include <string>
#include <vector>
class AnimNameDB { public: bool Load(const std::string&) { return false; } bool IsLoaded() const { return false; } std::string AnimKeyToName(uint32_t) const { return {}; } };
class LabelDB { public: static LabelDB& Get() { static LabelDB d; return d; } const char* GetMoveName(uint32_t) const { return nullptr; } };
struct GameStaticData { uint32_t groupCancelStart = 0x8012, groupCancelEnd = 0x8013, inputSeqStart = 0x8014, reqListEnd = 1100; };
class GameStatic { public: static GameStatic& Get() { static GameStatic g; return g; } GameStaticData data; };
