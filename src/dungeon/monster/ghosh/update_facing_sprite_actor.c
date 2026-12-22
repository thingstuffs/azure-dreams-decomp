#include "common.h"
#include "dungeon/monster/ghosh/entries.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "engine/texture.h"
#include "slus.h"



/* Updates the record's directional selection and flag from the entity's facing. */
void update_facing_sprite_actor(ActorRecord *actor, ObjectPosition *unused_position, SpriteFrameState *sprite)
{
    ActorRecord *entity;
    u8 *direction_flags;
    s16 calculated_direction;
    s32 direction;

    entity = NODE_BODY(ghosh_pulunpa_node);
    advance_sprite_animation_and_textures(sprite);
    if (ghosh_pulunpa_node != 0) {
        calculated_direction =
            VIEW_DIRECTION(entity->facing);
        direction = calculated_direction;

        if (actor->sprite_direction != direction) {
            u8 *facing_frames = sprite->frameTable;
            select_indirect_table_entry(sprite,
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
