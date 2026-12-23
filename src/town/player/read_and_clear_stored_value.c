#include "common.h"
#include "town/player.h"
#include "town/player/pending_record_values_g00577.h"

/* Part callback: clears the stored command and returns its physical address, where drawing resumes. */
void *read_and_clear_stored_value(void *unused_0, ObjectPosition *unused_position, SpriteFrameState *unused_sprite, SpritePartCommand *unused_3,
                                  void *unused_4) {
    SpritePartCommand *stored_value = pending_record_value[0];

    pending_record_value[0] = 0;
    return (void *)((u32)stored_value & 0x7FFFFFFF);
}
