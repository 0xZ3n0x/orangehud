/* When a controller combo fires the HUD toggle. Pure, so the host tests cover
 * it; input/toggle.cpp feeds it the buttons input/pad.cpp reads.
 */
#pragma once

// Standard library
#include <cstdint>

// Project
#include "contract/overlay_defs.hpp"

namespace orange::input
{

/* ScePadData button bits (Mute read on the console: it follows every MicMuteKeyPressed). */
inline constexpr uint32_t kPadButtonL3 = 0x00000002;
inline constexpr uint32_t kPadButtonR3 = 0x00000004;
inline constexpr uint32_t kPadButtonMute = 0x00200000;

/** Buttons `combo` (kToggleCombo*) watches; 0 for none. */
inline uint32_t combo_buttons(int combo)
{
    if (combo == kToggleComboL3R3)
    {
        return kPadButtonL3 | kPadButtonR3;
    }
    if (combo == kToggleComboMuteDouble)
    {
        return kPadButtonMute;
    }
    return 0u;
}

/**
 * Fires once per hold, after the buttons were held for kHoldMs. Games see
 * L3 and R3 too, so a short press must not toggle the HUD. Other buttons may
 * be held at the same time.
 */
class ComboHold
{
  public:
    static constexpr uint64_t kHoldMs = 1000;

    /** `pressed`: the current button mask; `buttons`: combo_buttons(). True when the toggle fires. */
    bool feed(uint32_t pressed, uint32_t buttons, uint64_t now_ms)
    {
        if (buttons == 0 || (pressed & buttons) != buttons)
        {
            held_ = false;
            return false;
        }
        if (!held_)
        {
            held_ = true;
            fired_ = false;
            since_ms_ = now_ms;
            return false;
        }
        if (fired_ || now_ms - since_ms_ < kHoldMs)
        {
            return false;
        }
        fired_ = true;
        return true;
    }

  private:
    bool held_ = false;
    bool fired_ = false;
    uint64_t since_ms_ = 0;
};

/**
 * Fires on the second press of `button` within kWindowMs of the first. Games
 * do not see Mute; the system toggles the microphone on each press, so a
 * double press leaves it as it was.
 */
class DoublePress
{
  public:
    static constexpr uint64_t kWindowMs = 700;

    bool feed(uint32_t pressed, uint32_t button, uint64_t now_ms)
    {
        const bool down = button != 0 && (pressed & button) == button;
        const bool new_press = down && !down_;
        down_ = down;
        if (!new_press)
        {
            return false;
        }
        if (armed_ && now_ms - first_ms_ <= kWindowMs)
        {
            armed_ = false;
            return true;
        }
        armed_ = true;
        first_ms_ = now_ms;
        return false;
    }

  private:
    bool down_ = false;
    bool armed_ = false;
    uint64_t first_ms_ = 0;
};

/** The detector for whichever combo is configured. */
class ToggleCombo
{
  public:
    /** `pressed`: the current button mask (0 when the pad cannot be read). True when the toggle fires. */
    bool feed(uint32_t pressed, int combo, uint64_t now_ms)
    {
        const uint32_t buttons = combo_buttons(combo);
        const bool hold = hold_.feed(pressed, combo == kToggleComboL3R3 ? buttons : 0u, now_ms);
        const bool twice = double_.feed(pressed, combo == kToggleComboMuteDouble ? buttons : 0u, now_ms);
        return hold || twice;
    }

  private:
    ComboHold hold_;
    DoublePress double_;
};

} // namespace orange::input
