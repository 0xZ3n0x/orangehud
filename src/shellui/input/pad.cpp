#include "pad.hpp"

// Standard library
#include <cstring>

// SDK
#include <ps5/kernel.h>

// Project
#include "platform/log.h"
#include "proc/proc.h"
#include "shellui.hpp"

namespace
{

int (*sceUserServiceGetForegroundUser)(int32_t* user_id) = nullptr;
int (*scePadGetHandle)(int32_t user_id, int32_t type, int32_t index) = nullptr;
int (*scePadOpen)(int32_t user_id, int32_t type, int32_t index, const void* param) = nullptr;
int (*scePadReadState)(int32_t handle, void* data) = nullptr;
int (*scePadClose)(int32_t handle) = nullptr;

constexpr int32_t kPadTypeStandard = 0;
/* ScePadData is 0x78 bytes on the PS4; the PS5 layout is not known, so the
 * buffer is generous. Only the first word (the buttons) is used. */
constexpr size_t kPadDataBytes = 0x200;
/* How often to retry opening, and to check that the foreground user is still the same. */
constexpr uint64_t kUserCheckMs = 2000;

int32_t g_handle = -1;
int32_t g_user = -1;
/* True when g_handle came from scePadOpen: ours to close. A handle from
 * scePadGetHandle is SceShellUI's own and must stay open. */
bool g_opened = false;
uint64_t g_next_check_ms = 0;
int g_last_error = 0;
uint32_t g_last_buttons = 0;

/** Log a failure once, not on every retry. */
void report(const char* what, int rc)
{
    if (rc == g_last_error)
    {
        return;
    }
    g_last_error = rc;
    LOG_WARN("pad: %s failed: %#x", what, static_cast<unsigned>(rc));
}

void drop_pad()
{
    if (g_opened && g_handle >= 0)
    {
        scePadClose(g_handle);
    }
    g_handle = -1;
    g_opened = false;
}

bool open_pad(int32_t user)
{
    drop_pad();
    int h = scePadGetHandle(user, kPadTypeStandard, 0);
    const bool opened = h < 0;
    if (opened)
    {
        report("scePadGetHandle", h);
        h = scePadOpen(user, kPadTypeStandard, 0, nullptr);
        if (h < 0)
        {
            report("scePadOpen", h);
            return false;
        }
    }
    g_handle = h;
    g_opened = opened;
    g_user = user;
    g_last_error = 0;
    LOG_INFO("pad: user %#x handle %#x", static_cast<unsigned>(user), static_cast<unsigned>(h));
    return true;
}

} // namespace

bool pad_resolve_symbols(pid_t pid)
{
    const int user_service = get_module_handle(pid, "libSceUserService.sprx");
    const int pad = get_module_handle(pid, "libScePad.sprx");
    if (!user_service || !pad)
    {
        LOG_ERROR("pad: module missing (user service %#x, pad %#x)", user_service, pad);
        return false;
    }
    KERNEL_DLSYM(user_service, sceUserServiceGetForegroundUser);
    KERNEL_DLSYM(pad, scePadGetHandle);
    KERNEL_DLSYM(pad, scePadOpen);
    KERNEL_DLSYM(pad, scePadReadState);
    KERNEL_DLSYM(pad, scePadClose);
    const bool ok = sceUserServiceGetForegroundUser && scePadGetHandle && scePadOpen && scePadReadState && scePadClose;
    if (!ok)
    {
        LOG_ERROR("pad: symbols missing");
        scePadReadState = nullptr; /* keeps pad_read_buttons() off */
    }
    return ok;
}

bool pad_read_buttons(uint32_t* out, uint64_t now_ms)
{
    if (!scePadReadState)
    {
        return false;
    }
    if (now_ms >= g_next_check_ms)
    {
        g_next_check_ms = now_ms + kUserCheckMs;
        int32_t user = -1;
        const int rc = sceUserServiceGetForegroundUser(&user);
        if (rc != 0)
        {
            report("sceUserServiceGetForegroundUser", rc);
            drop_pad();
            return false;
        }
        if (g_handle < 0 || user != g_user)
        {
            if (!open_pad(user))
            {
                return false;
            }
        }
    }
    if (g_handle < 0)
    {
        return false;
    }

    /* ReadState returns the latest state and leaves the event queue that
     * SceShellUI reads with scePadRead alone. */
    alignas(16) uint8_t data[kPadDataBytes] = {};
    const int rc = scePadReadState(g_handle, data);
    if (rc < 0)
    {
        report("scePadReadState", rc);
        drop_pad();
        return false;
    }
    uint32_t buttons = 0;
    std::memcpy(&buttons, data, sizeof(buttons));
    /* Logging builds only: which bit each button sets. */
    if (buttons != g_last_buttons)
    {
        LOG_INFO("pad: buttons %#010x", buttons);
        g_last_buttons = buttons;
    }
    *out = buttons;
    return true;
}
