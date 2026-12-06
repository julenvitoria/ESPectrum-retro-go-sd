/* Minimal FabGL names used by the emulation sources (no PS/2 here). */
#pragma once
#include "gw_espcompat.h"

namespace fabgl {
typedef int VirtualKey;
enum { VK_NONE = 0 };
struct VirtualKeyItem { VirtualKey vk; bool down; };
struct MouseDelta { int deltaX, deltaY; struct { bool left, right; } buttons; };
struct Mouse {
    bool deltaAvailable() { return false; }
    bool getNextDelta(MouseDelta *) { return false; }
};
struct Keyboard {
    bool getNextVirtualKey(VirtualKeyItem *) { return false; }
    void setLEDs(bool, bool, bool) {}
};
struct PS2Controller {
    Mouse *mouse() { static Mouse m; return &m; }
    Keyboard *keyboard() { static Keyboard k; return &k; }
    Keyboard *keybjoystick() { static Keyboard k; return &k; }
};
}
using fabgl::MouseDelta;
