#include "common.h"
#include "m2c_compat.h"
#include "town/devkit.h"
#include "town/devkit/flag_test_imports.h"

/* Set the slot's bitmap bit once the query allows it and return the notifier's result. */
s32 set_slot_bit_when_allowed(s32 slot, s32 query_b, s32 query_c, s32 query_d) {
    s32 raw_bit;
    s32 scratch;
    u8 *byte_ptr;
    DevkitPageState *state;
    u8 status_byte;

    if (func_80700304(slot, query_b, query_c, query_d) >= 2) {
        raw_bit = *(s16 *)(devkit_overlay_page + (slot * 2) + 0xF34);
        if (raw_bit >= 0) {
            scratch = raw_bit;
        } else {
            scratch = raw_bit + 0x1F;
        }
        scratch >>= 5;
        byte_ptr = *(u8 **)(devkit_overlay_page + 0xF40);
        byte_ptr += scratch;
        scratch <<= 5;
        scratch = raw_bit - scratch;
        *byte_ptr |= 1 << scratch;
        return func_80700590(scratch, byte_ptr);
    }

    (*(DevkitServiceTable **)(devkit_overlay_page + 0xF58))->request(2);
    state = *(void **)(devkit_overlay_page + 0xF40);
    status_byte = state->status;
    state->status = status_byte;
    /* BYTES: sched1/sched2 region barrier or tie: unwrap reorders independent insns (no memory dependence) (ledger/onetrip_loadbearing.jsonl: town/func_808B2CB0). */
    do {
        return slot;
    } while (0);
}
