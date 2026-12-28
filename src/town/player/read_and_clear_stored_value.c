#include "common.h"
#include "town/player.h"
#include "town/player/pending_record_values_g00577.h"

/* Part callback: clears the stored command and returns its physical address; the drawing goes on after that
 * command. */
void *take_pending_sprite_command(void) {
    SpritePartCommand *stored_value = pending_sprite_part_commands[0];

    pending_sprite_part_commands[0] = 0;
    return (void *)((u32)stored_value & 0x7FFFFFFF);
}
