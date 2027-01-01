#include "common.h"
#include "shared/tile_object.h"
#include "town/player.h"
#include "shared/sprite_frame_state.h"
#include "town/player/sprite_group_attachment_callbacks.h"

/*
 * Part callback: stores the command in pending_sprite_part_commands and sends the drawer to the
 * place before the first command of reference_tile_object.
 */
void *save_sprite_command_and_jump_to_reference_sprite(void *unused_0, ObjectPosition *unused_position,
                                                       SpriteFrameState *unused_sprite, SpritePartCommand *part) {
    SpritePartCommand *commands;

    pending_sprite_part_commands[0] = part;
    commands = reference_tile_object.source;
    return SPRITE_PART_JUMP(commands - 1);
}
