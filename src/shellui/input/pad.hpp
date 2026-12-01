/* The foreground user's controller, read from inside SceShellUI. A standalone
 * payload cannot open the pad (scePadOpen answers 0x809b0081); inside
 * SceShellUI scePadOpen works (scePadGetHandle answered 0x80920008 on 12.40).
 */
#pragma once

// Standard library
#include <cstdint>

// SDK
#include <sys/types.h>

/** Resolve the pad and user-service entry points; false when either library is missing. */
bool pad_resolve_symbols(pid_t pid);

/** Buttons pressed on the foreground user's controller; false while it cannot be read. */
bool pad_read_buttons(uint32_t* out, uint64_t now_ms);
