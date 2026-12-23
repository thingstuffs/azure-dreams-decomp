#include "dungeon/actor/motion.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/actor_status_flags.h"
#include "common.h"
#include "dungeon/actor.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/entity.h"
#include "dungeon/monster/hikewne_frames.h"

#include "dungeon/monster/hikewne.h"

/*
 * Alternates Hikewne's idle frames, updates its parent-relative motion, and restores its callback
 * after a floor trap.
 */
void update_directional_sprite_state_and_signals(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    u8 *direction_table;

    direction_table = sprite->frameTable;
    if (direction_table == hikewne_direction_frames) {
        if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
            sprite->frameTable = hikewne_alt_direction_frames;
            select_sprite_entry(
                sprite,
                hikewne_alt_direction_frames[
                    VIEW_DIRECTION(actor->facing)],
                0);
        }
    } else if (direction_table == hikewne_alt_direction_frames) {
        if (sprite->frame_index == 3 && sprite->frame_ticks == 1) {
            sprite->frameTable = hikewne_direction_frames;
            select_sprite_entry(
                sprite,
                hikewne_direction_frames[
                    VIEW_DIRECTION(actor->facing)],
                0);
        }
    }

    if (update_actor_transform_from_parent(body, position, sprite, actor) != 0) {
        if (check_actor_floor_trap(sprite, actor) > 0) {
            body->action_callback.handler = update_hikewne_actor_behavior;
        }
    } else if ((sprite->frameTable == hikewne_frame_set_2) &&
               !(actor->flags1C & (ACTOR_MP_EMPTY | ACTOR_ASLEEP))) {
        sprite->frameTable = hikewne_direction_frames;
        select_sprite_entry(
            sprite,
            hikewne_direction_frames[VIEW_DIRECTION(actor->facing)],
            0);
    }
}
