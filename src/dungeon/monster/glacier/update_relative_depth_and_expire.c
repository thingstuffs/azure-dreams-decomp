#include "common.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/monster/saber.h"
#include "slus.h"
#include "dungeon/monster/glacier.h"
#include "sdk/libgte.h"
#include "sdk/libgte_matrix.h"

#include "modules/dungeon_ovl_7f43f800_p01.h"

/* Updates relative depth with a direction offset and flags expiration when the countdown ends. */
void update_relative_depth_and_expire(SelectedItemActionEffectBody *state, ObjectPosition *position, SpriteFrameState *entity) {
    SVECTOR coords;
    s32 transform_result[2];
    s32 transform_aux;
    s32 transform_flags;
    s32 position_depth;
    s32 reference_depth;
    s8 *direction_offset;
    u16 ticks_left;
    ObjectPosition *reference_pos;

    coords.vx = position->x.w.i;
    coords.vy = position->y.w.i;
    coords.vz = position->z.w.i;
    position_depth = RotTransPers(&coords, transform_result, &transform_aux, &transform_flags);
    reference_pos = state->reference_position;
    coords.vx = reference_pos->x.w.i;
    coords.vy = reference_pos->y.w.i;
    coords.vz = reference_pos->z.w.i;
    reference_depth = RotTransPers(&coords, transform_result, &transform_aux, &transform_flags);
    direction_offset = &view_direction_depth_biases[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + state->facing + 0x100)
        >> 9) & 7];
    entity->depth_bias = (s16) ((position_depth - reference_depth) - (*direction_offset * 2));
    advance_sprite_animation_and_textures(entity);
    ticks_left = state->ticks_remaining - 1;
    state->ticks_remaining = ticks_left;
    if ((ticks_left << 0x10) <= 0) {
        NODE_HEADER(state)->flags = (u16) (NODE_HEADER(state)->flags | 0x8000);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}
