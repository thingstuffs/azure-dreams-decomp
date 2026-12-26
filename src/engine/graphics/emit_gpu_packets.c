#include "common.h"

#include "engine/graphics.h"
#include "sdk/memory.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "slus/data.h"
#include "slus/display_commands.h"


/* Emit GPU packets, link them into the ordering table, and optionally clear the anchor. */
void *emit_gpu_packets(u32 *ot, SpriteFrameState *sprite, DisplayCommand **anchor, GpuLinkTag *packet) {
    DisplayCommand descriptor;
    s32 packets_left;
    DisplayCommand *anchor_value;

    packets_left = 1;
    memcpy(&descriptor, *anchor, 12);
    *anchor = apply_command_colors(&sprite->color, &shared_primitive_color, packet, *anchor, &descriptor, &packets_left);

    while (--packets_left != -1) {
        addPrim(ot, packet);
        packet = packet + packet->len + 1;
    }

    if (descriptor.flags & DISPLAY_LAST) {
        anchor_value = 0;
    } else {
        anchor_value = *anchor;
        *anchor = anchor_value + 1;
    }
    *anchor = anchor_value;
    return packet;
}
