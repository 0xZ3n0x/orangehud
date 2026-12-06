#include "toggle.hpp"

// Standard library
#include <cstdint>

// SDK
#include <fcntl.h>
#include <unistd.h>

// Project
#include "contract/hud_frame.h"
#include "input/core/combo.hpp"
#include "input/pad.hpp"
#include "platform/clock.h"
#include "platform/log.h"

namespace
{

/* Fast enough not to miss a quick Mute tap (a press lasts ~100 ms). */
constexpr useconds_t kPollUs = 30 * 1000;
/* No combo configured or no daemon: only watch for that to change. */
constexpr useconds_t kIdleUs = 500 * 1000;

} // namespace

void run_toggle_loop()
{
    orange::input::ToggleCombo combo;
    while (true)
    {
        /* Only with a fresh frame: the daemon must be running to take the request.
         * orange_hud_read() is static inline, so this file has its own mapping
         * and shares no state with the UI thread's reads. */
        OrangeHudFrame frame;
        const int configured = orange_hud_read(&frame) == 0 ? frame.toggle_combo : orange::kToggleComboNone;
        const bool watching = orange::input::combo_buttons(configured) != 0;
        const uint64_t now_ms = monotonic_ns() / 1000000;
        uint32_t pressed = 0;
        if (watching && !pad_read_buttons(&pressed, now_ms))
        {
            pressed = 0; /* an unreadable pad ends a hold */
        }
        if (combo.feed(pressed, configured, now_ms))
        {
            const int fd = open(ORANGE_SYSTEM_TMP_TOGGLE_REQUEST, O_WRONLY | O_CREAT, 0666);
            if (fd >= 0)
            {
                close(fd);
            }
            LOG_INFO("toggle: combo fired (request %s)", fd >= 0 ? "written" : "not written");
        }
        usleep(watching ? kPollUs : kIdleUs);
    }
}
