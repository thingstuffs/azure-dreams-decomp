#include "common.h"
#include "dungeon/monster/ghosh.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/game_work.h"
#include "records/Rec_D_80082E80.h"
#include "engine/texture.h"
#include "slus.h"


typedef struct S_801714B0_1 {
    u8 pad_00[0x94];
    s16 unk_94;
} S_801714B0_1;   /* arg0 in update_facing_sprite_actor */

/* Updates the record's directional selection and flag from the entity's facing. */
void update_facing_sprite_actor(S_801714B0_1 *state, void *unused, SpriteFrameState *record)
{
    ActorRecord *entity;
    u8 *direction_flags;
    s16 calculated_direction;
    s32 direction;

    entity = NODE_BODY(ghosh_pulunpa_node);
    advance_sprite_animation_and_textures(record);
    if (ghosh_pulunpa_node != 0) {
        calculated_direction =
            ((g_game_work.view.camera_rotation.parts.viewAngle + entity->facing + 0x100) >> 9) & 7;
        direction = calculated_direction;

        if (state->unk_94 != direction) {
            select_indirect_table_entry(record,
                (*(u8 * *)&record->frameTable)[direction],
                record->frame_index);
            state->unk_94 = calculated_direction;
        }

        direction_flags = dir_sprite_flag;
        if (direction_flags[direction] != 0) {
            record->flags |= 1;
        } else {
            record->flags &= 0xFFFE;
        }
    }
}
