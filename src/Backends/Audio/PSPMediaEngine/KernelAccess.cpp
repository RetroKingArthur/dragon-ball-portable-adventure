// Lets the Media Engine be started.
//
// Only the system itself (its kernel) may start the second processor; a game may not. Custom firmware such as ARK or PRO has a door for this: kuKernelCall() runs one of our functions
// with the rights of the system. ThirdParty/psp-me-core wants three functions that go through such a door and leaves it to us how: they are at the end of this file (kernel/kcall.h).
//
// Without custom firmware every call fails. Then the game has no sound, and the log says why.
#include <kernel/kcall.h>

#include <kubridge.h>
#include <pspkernel.h>
#include <pspsysevent.h>
#include <systemctrl.h>

#include <cstdint>

namespace {

using Address = std::uint32_t;
using HandlerList = PspSysEventHandler* (*)();

constexpr int failed = -1;

template <typename Function>
Address address_of(Function* function) {
    return reinterpret_cast<Address>(function);
}

// Runs a function with the rights of the system and returns what it returns. Slow, because the processor forgets all code that it has at hand: only for starting something.
int run_in_kernel(Address function, Address first = 0, Address second = 0) {
    KernelCallArg call{};
    call.arg1 = first;
    call.arg2 = second;
    sceKernelIcacheInvalidateAll();
    const bool is_done = kuKernelCall(reinterpret_cast<void*>(function), &call) >= 0;
    return is_done ? static_cast<int>(call.ret1) : failed;
}

// The system tells a list of handlers when the PSP falls asleep and wakes up. The one called "sceMeRpc" belongs to the Media Engine.
bool is_of_media_engine(const PspSysEventHandler& handler) { return handler.name[3] == 'M' && handler.name[4] == 'e' && handler.name[5] == 'R'; }

// After sleep that handler would start the Media Engine for the system's own music and films. Ours takes its place.
// This function runs inside of the system, where nothing of the C++ library may be called.
int replace_wake_up_handler(Address ours, Address handler_list) {
    for (PspSysEventHandler* handler = reinterpret_cast<HandlerList>(handler_list)(); handler != nullptr; handler = handler->next) {
        if (!is_of_media_engine(*handler)) continue;
        handler->handler = reinterpret_cast<PspSysEventHandlerFunc>(ours);
        return 0;
    }
    return failed;
}

// The system's functions have no names at run time, only numbers. This is sceKernelReferSysEventHandler, which returns the first handler of the list.
Address find_handler_list() {
    constexpr std::uint32_t refer_sys_event_handler = 0x68D55505;
    return sctrlHENFindFunction("sceSystemMemoryManager", "sceSysEventForKernel", refer_sys_event_handler);
}

}  // namespace

// What psp-me-core calls. The names are its own.
// `segment` is added to the address of the function: the same memory is there several times, and the upper bits say whether the processor reads it directly or through its cache.

int kcall_2(const FCall function, const unsigned int segment) { return run_in_kernel(address_of(function) | segment); }

int kcall_3(const FPCall function, const unsigned int segment, void* const parameter) { return run_in_kernel(address_of(function) | segment, address_of(parameter)); }

int kinit(const void* const handler) {
    const Address handler_list = find_handler_list();
    if (handler_list == 0) return failed;
    return run_in_kernel(address_of(replace_wake_up_handler), address_of(handler), handler_list);
}
