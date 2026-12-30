#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "engine/texture.h"
#include "slus.h"

/* Animates the Pulunpa of the Ghosh encounter and keeps its direction frames and horizontal flip matched to its
 * facing as the camera sees it. */
void update_facing_sprite_actor(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    ActorRecord *entity;
    u8 *direction_flags;
    s16 calculated_direction;
    s32 direction;

    entity = NODE_BODY(ghosh_pulunpa_node);
    advance_sprite_animation_and_textures(sprite);
    if (ghosh_pulunpa_node != NULL) {
        calculated_direction =
            VIEW_DIRECTION(entity->creature.facing);
        direction = calculated_direction;

        if (actor->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            set_sprite_group_frame(sprite,
                                   facing_frames[direction],
                                   sprite->frame_index);
            actor->sprite_direction = calculated_direction;
        }

        direction_flags = dir_sprite_flag;
        if (direction_flags[direction] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
    }
}
