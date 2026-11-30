#include "common.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "dungeon/player.h"
#include "dungeon/player/position.h"
#include "dungeon/player/object.h"
#include "engine/graphics.h"


/* Set the facing animation, reset actor state, and update the map entry. */
void reset_actor_motion_at_sprite_tile(void *actor_state, void *map_entry, SpriteFrameState *sprite, void *entity) {
    ActorRecord *state = actor_state;
    ObjectPosition *motion = map_entry;
    ActorRecord *actor = entity;

    sprite->frameTable = D_800DD120;
    set_sprite_animation_frame(sprite, D_800DD120[((g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0,
        1);
    state->action_id = 8;
    state->action_phase = 0;
    state->unk_8C.address = 0;
    clear_player_linked_action_flags();
    actor->flags1C &= ~0x1638;
    motion->velocity_y.v = 0;
    motion->velocity_x.v = 0;
    set_record_integer_tile_center(motion, sprite->tile_x, sprite->tile_y);
    g_dungeon_status.activity_counts.parts.pending_action_count += 1;
}
