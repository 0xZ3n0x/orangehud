#pragma once

// Standard library
#include <stdint.h>

// SDK
#include <sys/types.h>

/*
 * Kernel `struct proc` as laid out by the PS5 kernel. Only the fields
 * OrangeHUD reads are named; the rest is padding up to the copied size.
 */
struct proc
{
    char _pad0[0x40];
    void* p_ucred;
    char _pad1[0xBC - 0x48];
    int pid;
    char _pad2[0x800 - 0xC0];
};

#ifdef __cplusplus
extern "C"
{
#endif

    struct proc* get_proc_by_pid(pid_t pid);
    int get_module_handle(pid_t pid, const char* module_name);

/** Dynlib handle of libkernel in every process (for kernel_dynlib_dlsym). */
#define ORANGE_LIBKERNEL_HANDLE 0x2001

#ifdef __cplusplus
}
#endif
