// Project
#include "input/core/combo.hpp"
#include "test_harness.h"

namespace
{

using orange::input::combo_buttons;
using orange::input::ComboHold;
using orange::input::DoublePress;
using orange::input::kPadButtonL3;
using orange::input::kPadButtonMute;
using orange::input::kPadButtonR3;
using orange::input::ToggleCombo;

constexpr uint32_t kL3R3 = kPadButtonL3 | kPadButtonR3;
constexpr uint32_t kCross = 0x00004000;

int test_combo_names_map_onto_buttons()
{
    TEST_ASSERT_EQ_U64(0, combo_buttons(orange::kToggleComboNone));
    TEST_ASSERT_EQ_U64(kL3R3, combo_buttons(orange::kToggleComboL3R3));
    TEST_ASSERT_EQ_U64(kPadButtonMute, combo_buttons(orange::kToggleComboMuteDouble));
    TEST_ASSERT_EQ_U64(0, combo_buttons(99));
    return 0;
}

int test_fires_once_after_the_hold_time()
{
    ComboHold h;
    TEST_ASSERT_TRUE(!h.feed(kL3R3, kL3R3, 5000));
    TEST_ASSERT_TRUE(!h.feed(kL3R3, kL3R3, 5000 + ComboHold::kHoldMs - 1));
    TEST_ASSERT_TRUE(h.feed(kL3R3, kL3R3, 5000 + ComboHold::kHoldMs));
    /* Still held: no second toggle. */
    TEST_ASSERT_TRUE(!h.feed(kL3R3, kL3R3, 5000 + 10 * ComboHold::kHoldMs));
    return 0;
}

int test_a_release_rearms_it()
{
    ComboHold h;
    h.feed(kL3R3, kL3R3, 0);
    TEST_ASSERT_TRUE(h.feed(kL3R3, kL3R3, ComboHold::kHoldMs));
    TEST_ASSERT_TRUE(!h.feed(0, kL3R3, ComboHold::kHoldMs + 10));
    TEST_ASSERT_TRUE(!h.feed(kL3R3, kL3R3, ComboHold::kHoldMs + 20));
    TEST_ASSERT_TRUE(h.feed(kL3R3, kL3R3, 2 * ComboHold::kHoldMs + 20));
    return 0;
}

int test_a_short_press_or_half_combo_does_nothing()
{
    ComboHold h;
    h.feed(kL3R3, kL3R3, 0);
    h.feed(kPadButtonL3, kL3R3, 500); /* R3 let go: the hold restarts */
    h.feed(kL3R3, kL3R3, 600);
    TEST_ASSERT_TRUE(!h.feed(kL3R3, kL3R3, 600 + ComboHold::kHoldMs - 1));
    TEST_ASSERT_TRUE(!h.feed(kPadButtonR3, kL3R3, 5000));
    return 0;
}

int test_other_buttons_may_be_held_too()
{
    ComboHold h;
    h.feed(kL3R3 | kCross, kL3R3, 0);
    TEST_ASSERT_TRUE(h.feed(kL3R3 | kCross, kL3R3, ComboHold::kHoldMs));
    return 0;
}

int test_no_combo_never_fires()
{
    ComboHold h;
    for (uint64_t t = 0; t < 5 * ComboHold::kHoldMs; t += 100)
    {
        TEST_ASSERT_TRUE(!h.feed(0xFFFFFFFFu, 0, t));
    }
    return 0;
}

/* One Mute tap: down at `t`, up 100 ms later. */
bool tap(DoublePress& d, uint64_t t)
{
    const bool fired = d.feed(kPadButtonMute, kPadButtonMute, t);
    return d.feed(0, kPadButtonMute, t + 100) || fired;
}

int test_two_mute_taps_in_the_window_fire()
{
    DoublePress d;
    TEST_ASSERT_TRUE(!tap(d, 1000));
    TEST_ASSERT_TRUE(tap(d, 1000 + 500));
    /* The pair is used up: a third tap starts a new pair. */
    TEST_ASSERT_TRUE(!tap(d, 1000 + 900));
    TEST_ASSERT_TRUE(tap(d, 1000 + 1300));
    return 0;
}

int test_taps_too_far_apart_do_not_fire()
{
    DoublePress d;
    TEST_ASSERT_TRUE(!tap(d, 0));
    TEST_ASSERT_TRUE(!tap(d, DoublePress::kWindowMs + 1));
    /* ...but that late tap opens a new window. */
    TEST_ASSERT_TRUE(tap(d, DoublePress::kWindowMs + 400));
    return 0;
}

int test_a_held_mute_counts_as_one_press()
{
    DoublePress d;
    for (uint64_t t = 0; t < 2000; t += 30)
    {
        TEST_ASSERT_TRUE(!d.feed(kPadButtonMute, kPadButtonMute, t));
    }
    return 0;
}

int test_the_configured_combo_picks_the_detector()
{
    ToggleCombo c;
    /* Mute taps do nothing while l3_r3 is configured. */
    TEST_ASSERT_TRUE(!c.feed(kPadButtonMute, orange::kToggleComboL3R3, 0));
    TEST_ASSERT_TRUE(!c.feed(0, orange::kToggleComboL3R3, 100));
    TEST_ASSERT_TRUE(!c.feed(kPadButtonMute, orange::kToggleComboL3R3, 300));
    /* A long L3+R3 hold does nothing while mute_double is configured. */
    ToggleCombo m;
    TEST_ASSERT_TRUE(!m.feed(kL3R3, orange::kToggleComboMuteDouble, 0));
    TEST_ASSERT_TRUE(!m.feed(kL3R3, orange::kToggleComboMuteDouble, 5000));
    TEST_ASSERT_TRUE(!m.feed(kPadButtonMute, orange::kToggleComboMuteDouble, 6000));
    TEST_ASSERT_TRUE(!m.feed(0, orange::kToggleComboMuteDouble, 6100));
    TEST_ASSERT_TRUE(m.feed(kPadButtonMute, orange::kToggleComboMuteDouble, 6400));
    return 0;
}

} // namespace

extern "C" int test_combo_suite(void)
{
    int failures = 0;
    failures += test_run("combo.names", test_combo_names_map_onto_buttons);
    failures += test_run("combo.fires_once", test_fires_once_after_the_hold_time);
    failures += test_run("combo.rearm", test_a_release_rearms_it);
    failures += test_run("combo.short_press", test_a_short_press_or_half_combo_does_nothing);
    failures += test_run("combo.other_buttons", test_other_buttons_may_be_held_too);
    failures += test_run("combo.none", test_no_combo_never_fires);
    failures += test_run("combo.mute_double", test_two_mute_taps_in_the_window_fire);
    failures += test_run("combo.mute_too_slow", test_taps_too_far_apart_do_not_fire);
    failures += test_run("combo.mute_held", test_a_held_mute_counts_as_one_press);
    failures += test_run("combo.picks_detector", test_the_configured_combo_picks_the_detector);
    return failures;
}
