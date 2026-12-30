#include "common.h"
#include "town/player.h"
#include "town/player/sprite_group_attachment_callbacks.h"

/* Part callback: clears the stored command and sends the drawer to it; the drawing goes on after that
 * command. */
void *take_pending_sprite_command(void) {
    SpritePartCommand *pending_command = pending_sprite_part_commands[0];

    pending_sprite_part_commands[0] = NULL;
    return SPRITE_PART_JUMP(pending_command);
}
