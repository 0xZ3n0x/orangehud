#include "proc.h"

// Standard library
#include <stdlib.h>

// SDK
#include <ps5/kernel.h>
#include <unistd.h>

struct proc* get_proc_by_pid(pid_t pid)
{
    uintptr_t next = 0;

    kernel_copyout(KERNEL_ADDRESS_ALLPROC, &next, sizeof(uintptr_t));
    struct proc* proc = (struct proc*)malloc(sizeof(struct proc));
    do
    {
        kernel_copyout(next, proc, sizeof(struct proc));

        if (proc->pid == pid)
        {
            return proc;
        }

        kernel_copyout(next, &next, sizeof(uint64_t));

    } while (next);

    free(proc);
    return NULL;
}

//
// Handle of a loaded module of `pid` by file name. Reads the kernel's dynlib
// list directly, so the caller needs no debugger authid (sys_dl_get_list
// does). Returns 0 when the module is not loaded.
//
int get_module_handle(pid_t pid, const char* module_name)
{
    uint32_t handle = 0;
    if (kernel_dynlib_handle(pid, module_name, &handle) != 0 || handle == (uint32_t)-1)
    {
        return 0;
    }
    return (int)handle;
}
