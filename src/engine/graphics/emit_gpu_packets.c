#include "common.h"

#include "engine/graphics.h"
#include "sdk/memory.h"
#include "slus/data.h"
#include "slus/display_commands.h"


/* Emit GPU packets, link them into the ordering table, and optionally clear the anchor. */
void *emit_gpu_packets(u32 *ot, SpriteFrameState *sprite, DisplayCommand **anchor, u8 *packet) {
    DisplayCommand descriptor;
    s32 packets_left;
    DisplayCommand *anchor_value;
    s32 empty_count;
    s32 stop_count;
    u32 address_mask;
    u32 length_mask;

    packets_left = 1;
    memcpy(&descriptor, *anchor, 12);
    *anchor = apply_command_colors(&sprite->color, &shared_primitive_color, packet, *anchor, &descriptor, &packets_left);

    empty_count = -1;
    packets_left--;
    if (packets_left != empty_count) {
        address_mask = 0x00FFFFFF;
        length_mask = 0xFF000000;
        /* Keep empty_count live so the stop count is copied from it, not reloaded as a fresh constant. */
        stop_count = empty_count;
        do {
            s32 next_count;
            u8 payload_words;

            *(u32 *)packet = (*(u32 *)packet & length_mask) | (*ot & address_mask);
            *ot = (*ot & length_mask) | ((u32)packet & address_mask);
            next_count = packets_left;
            payload_words = packet[3];
            next_count--;
            packet = packet + (payload_words << 2) + 4;
            packets_left = next_count;
        } while (packets_left != stop_count);
    }

    if (descriptor.flags & 0x80) {
        anchor_value = 0;
    } else {
        anchor_value = *anchor;
        *anchor = anchor_value + 1;
    }
    *anchor = anchor_value;
    return packet;
}
