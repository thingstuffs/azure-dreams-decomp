#include "common.h"
#include "town/player.h"
#include "town/player/pending_record_values_g00577.h"

/* Part callback: clears the stored command and sends the drawer to it; the drawing goes on after that
 * command. */
void *take_pending_sprite_command(void) {
    SpritePartCommand *pending_command = pending_sprite_part_commands[0];

    pending_sprite_part_commands[0] = 0;
    return SPRITE_PART_JUMP(pending_command);
}
