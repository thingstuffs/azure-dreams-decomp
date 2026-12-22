#include "common.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/player.h"
#include "engine/graphics.h"


/* Resets the player's sleep action state and installs the directional sleep animation. */
void begin_player_sleep_action(void *record_arg, ObjectPosition *unused, SpriteFrameState *object, ActorRecord *entity) {
    ActorRecord *record = record_arg;
    /* The shared data pointer is kept in the local data to match the original. */
    u8 *data;
    s32 mask;

    record->action_id = 0xD;
    record->action_phase = 0;
    record->unk_8C.handler = 0;
    record->action_timer = 0;
    clear_player_linked_action_flags();
    mask = ~0x20;
    /* mask is set before data is loaded because the original does it in this order. */
    data = &player_sleep_direction_frames;
    entity->flags1C = (entity->flags1C & mask);
    object->frameTable = data;
    set_sprite_animation_frame(object, *(VIEW_DIRECTION(entity->facing) + data), 0, 1);
}
