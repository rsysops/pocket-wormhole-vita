// Port of app/src/main/java/xyz/znix/xftl/sys/Input.kt (Input), ported up
// to the parent's commit in UPSTREAM_PORTED.
//
// The key and mouse button codes are GLFW's numbers, as in Kotlin (GLFW's
// constants): the Vita's buttons are mapped to them.
#pragma once

#include "slick/InputListener.h"

namespace xftl::sys {

/**
 * A representation of all user input.
 *
 * This is based around Slick's Input class.
 */
class Input {
public:
    virtual ~Input() = default;

    virtual int mouseX() const = 0;
    virtual int mouseY() const = 0;

    /**
     * Check if a given mouse button is down
     *
     * @param button The index of the button to check (starting at 0)
     * @return True if the mouse button is down
     */
    virtual bool isMouseButtonDown(int button) const = 0;

    /**
     * Check if a particular key has been pressed since this method
     * was last called for the specified key
     *
     * @param key The key code of the key to check
     * @return True if the key has been pressed
     */
    virtual bool isKeyPressed(int key) = 0;

    /**
     * Check if a particular key is down
     *
     * @param key The key code of the key to check
     * @return True if the key is down
     */
    virtual bool isKeyDown(int key) const = 0;

    /**
     * Add a listener to be notified of input events
     *
     * @param listener The listener to be notified
     */
    // Not owned: the listener outlives its registration
    virtual void addListener(slick::InputListener *listener) = 0;

    /**
     * Remove all the listeners from this input
     */
    virtual void removeAllListeners() = 0;

    /**
     * Clear all unacknowledged inputs to [isKeyPressed].
     */
    virtual void clearInputPressedRecord() = 0;

    static constexpr int MOUSE_LEFT_BUTTON = 0;  // GLFW_MOUSE_BUTTON_LEFT
    static constexpr int MOUSE_RIGHT_BUTTON = 1; // GLFW_MOUSE_BUTTON_RIGHT

    static constexpr int KEY_F1 = 290, KEY_F2 = 291, KEY_F3 = 292, KEY_F4 = 293, KEY_F5 = 294, KEY_F6 = 295,
                         KEY_F7 = 296, KEY_F8 = 297, KEY_F9 = 298, KEY_F10 = 299, KEY_F11 = 300, KEY_F12 = 301,
                         KEY_F13 = 302, KEY_F14 = 303, KEY_F15 = 304;

    static constexpr int KEY_UP = 265, KEY_DOWN = 264, KEY_LEFT = 263, KEY_RIGHT = 262;

    static constexpr int KEY_ENTER = 257, KEY_ESCAPE = 256, KEY_SPACE = 32, KEY_TAB = 258;

    static constexpr int KEY_LBRACKET = 91, KEY_RBRACKET = 93;
    static constexpr int KEY_HASH = 92; // GLFW_KEY_BACKSLASH: UK (#) vs US (\) layouts differ
    static constexpr int KEY_SEMICOLON = 59, KEY_APOSTROPHE = 39, KEY_COMMA = 44, KEY_FULL_STOP = 46,
                         KEY_STROKE = 47;

    // ISO UK layout "|\" key (GLFW_KEY_WORLD_1)
    static constexpr int KEY_BAR = 161;

    static constexpr int KEY_LSHIFT = 340, KEY_RSHIFT = 344, KEY_LCTRL = 341, KEY_RCTRL = 345, KEY_LALT = 342,
                         KEY_RALT = 346, KEY_LSUPER = 343, KEY_RSUPER = 347;

    static constexpr int KEY_BACK = 259, KEY_DELETE = 261, KEY_INSERT = 260, KEY_END = 269, KEY_HOME = 268,
                         KEY_PG_UP = 266, KEY_PG_DN = 267, KEY_GRAVE = 96, KEY_MENU = 348;

    // GLFW_KEY_A to GLFW_KEY_Z: their ASCII capitals
    static constexpr int KEY_A = 'A', KEY_B = 'B', KEY_C = 'C', KEY_D = 'D', KEY_E = 'E', KEY_F = 'F', KEY_G = 'G',
                         KEY_H = 'H', KEY_I = 'I', KEY_J = 'J', KEY_K = 'K', KEY_L = 'L', KEY_M = 'M', KEY_N = 'N',
                         KEY_O = 'O', KEY_P = 'P', KEY_Q = 'Q', KEY_R = 'R', KEY_S = 'S', KEY_T = 'T', KEY_U = 'U',
                         KEY_V = 'V', KEY_W = 'W', KEY_X = 'X', KEY_Y = 'Y', KEY_Z = 'Z';

    // GLFW_KEY_0 to GLFW_KEY_9: their ASCII digits
    static constexpr int KEY_0 = '0', KEY_1 = '1', KEY_2 = '2', KEY_3 = '3', KEY_4 = '4', KEY_5 = '5', KEY_6 = '6',
                         KEY_7 = '7', KEY_8 = '8', KEY_9 = '9';

    static constexpr int KEY_KEYPAD_0 = 320, KEY_KEYPAD_1 = 321, KEY_KEYPAD_2 = 322, KEY_KEYPAD_3 = 323,
                         KEY_KEYPAD_4 = 324, KEY_KEYPAD_5 = 325, KEY_KEYPAD_6 = 326, KEY_KEYPAD_7 = 327,
                         KEY_KEYPAD_8 = 328, KEY_KEYPAD_9 = 329;

    static constexpr int KEY_KEYPAD_ADD = 334, KEY_KEYPAD_SUB = 333, KEY_KEYPAD_MUL = 332, KEY_KEYPAD_DIV = 331,
                         KEY_KEYPAD_DEC = 330, KEY_KEYPAD_ENTER = 335, KEY_KEYPAD_EQ = 336;
};

} // namespace xftl::sys
