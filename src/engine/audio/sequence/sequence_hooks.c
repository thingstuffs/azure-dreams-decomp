/* Hooks of the sequence player that do nothing in this version. */
#include "common.h"
#include "slus.h"

/* Empty; no call or pointer to it was found. */
void func_80055E6C(void) {
}

/* Return without performing any work. */
void noop_voice_start_notification(s32 unused_arg0, s32 unused_arg1, s32 unused_arg2, s32 unused_arg3,
                                   s32 unused_arg4) {}

/* Return without performing any work. */
void noop_channel_control_notification(s32 kind, s32 channel, s32 value) {
}

/* Empty; no call or pointer to it was found. */
void func_80056D3C(void) {
}
