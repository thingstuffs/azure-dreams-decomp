#include "common.h"

#include "engine/graphics.h"
#include "sdk/libgpu.h"
#include "sdk/libgpu_packets.h"
#include "slus/data.h"
#include "slus/display_commands.h"

/* Emit GPU packets, link them into the ordering table, and clear the command cursor after the last command. */
void *emit_gpu_packets(u32 *ot, SpriteFrameState *sprite, CommandSlot **command_cursor, POLY_FT4 *quad) {
    u32 *packet = &quad->tag;
    CommandSlot descriptor;
    s32 packets_left;
    CommandSlot *output_command;

    packets_left = 1;
    /* Copy the full 12-byte command slot through its common member. */
    descriptor.common = (*command_cursor)->common;
    *command_cursor = build_tinted_command_packet(&sprite->color, &shared_primitive_color, packet, *command_cursor,
                                                  &descriptor, &packets_left);

    while (--packets_left != -1) {
        addPrim(ot, packet);
        packet = packet + getlen(packet) + 1;
    }

    if (descriptor.common.flags & DISPLAY_LAST) {
        output_command = NULL;
    } else {
        output_command = *command_cursor;
        *command_cursor = output_command + 1;
    }
    *command_cursor = output_command;
    return packet;
}
