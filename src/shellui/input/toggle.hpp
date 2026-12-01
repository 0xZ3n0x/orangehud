/* The controller toggle loop. It runs on the module's keep-alive thread, so the
 * pad is never read on the UI thread that draws over the game.
 */
#pragma once

/** Never returns: polls the pad while a toggle combo is configured and asks the daemon to flip overlay.enabled. */
[[noreturn]] void run_toggle_loop();
