#pragma once
// Hotkeys with modifiers. A hotkey is ONE int: the low 8 bits are the Windows virtual-key code (8..254), the bits above are the modifiers that must be held:
//   0x100 = Ctrl, 0x200 = Alt, 0x400 = Shift  (so Ctrl + Alt + F7 = VK_F7 | 0x300).  0 = not assigned.
// Old settings files only hold plain key codes (0..254), which are still valid and mean "that key with no modifier".
// Pressed keys (toggles) fire when the key goes down while EXACTLY the assigned modifiers are held (F7 does not fire on Ctrl + F7, and the other way round).
// Held keys (push-to-talk, hold-to-peek) work while the key is down and at least the assigned modifiers are held.
#include <Windows.h>
namespace hk {
constexpr int kCtrl = 0x100, kAlt = 0x200, kShift = 0x400, kModMask = 0x700, kVkMask = 0xFF, kMax = 0x7FF;
inline int Vk(int k) { return k & kVkMask; }
inline int Mods(int k) { return k & kModMask; }
inline bool IsModifierVk(int vk) { return vk == VK_SHIFT || vk == VK_CONTROL || vk == VK_MENU || (vk >= VK_LSHIFT && vk <= VK_RMENU); }
inline bool Down(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }
inline int HeldMods() { return (Down(VK_CONTROL) ? kCtrl : 0) | (Down(VK_MENU) ? kAlt : 0) | (Down(VK_SHIFT) ? kShift : 0); }
inline bool ModsExact(int k) { return Mods(k) == HeldMods(); }                                  // for a key that was just pressed
inline bool ModsHeld(int k) { const int m = Mods(k); return m == 0 || (HeldMods() & m) == m; }  // for a key that is held
inline bool Forbidden(int k) {                                                                  // combinations that would close the game or Windows
    const int v = Vk(k), m = Mods(k);
    return ((m & kAlt) && (v == VK_F4 || v == VK_TAB || v == VK_ESCAPE)) || ((m & kCtrl) && v == VK_ESCAPE) || ((m & kCtrl) && (m & kAlt) && v == VK_DELETE);
}
inline bool Valid(int k) { return k > 0 && k <= kMax && Vk(k) >= 8 && Vk(k) <= 254 && !IsModifierVk(Vk(k)); }
inline bool Held(int k) { return Valid(k) && Down(Vk(k)) && ModsHeld(k); }
}   // namespace hk
