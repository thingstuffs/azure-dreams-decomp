#include "shared/object_node.h"
#include "dungeon/effect.h"
#include "engine/node/registration.h"
#include "dungeon/actor/effect.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "dungeon/actor.h"
#include "sdk/libgte.h"

#include "dungeon/effect/screen.h"
#include "slus/data.h"

/* Creates four groups of 32 effect objects with angularly distributed motion. */
void *create_four_groups_of_angular_effects(s16 pos_x, s16 pos_y, s16 pos_z, s32 unused)
{
    GpuRectBuffer rect;
    u8 direction;
    u16 facing;
    s32 base_angle;
    s32 motion_angle;
    s32 scale_shift;
    s32 sample_angle;
    s32 sample_index;
    s32 group_index;
    ObjectNodeHeader *effect;
    ObjectPosition *positions;
    AngularSegmentBody *effect_state;
    SpriteFrameState *sprite;
    void *scratch;
    void *callback = advance_effect_positions_and_fade;

    rect.words[0] = RECT_WORD(0x380, 0x180);
    rect.words[1] = RECT_WORD(0x40, 0x40);
    direction = ((view_facing_angle_alias + 0x500) >> DIRECTION_SHIFT) & DIRECTION_MASK;
    facing = direction << DIRECTION_SHIFT;
    sprite = angular_effect_ellipse_source;
    scratch = &rect;
    draw_textured_ellipse(sprite, scratch, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
    base_angle = direction << DIRECTION_SHIFT;
    group_index = 0;
next_group:
    sample_index = 0;
    motion_angle = base_angle + ANGLE_QUARTER_TURN;
    scale_shift = 5 - group_index;
spawn:
    effect = allocate_flagged_object_node(NODE_SPRITE | NODE_EVICTABLE);
    if (effect != 0) {
        effect->update_callback = callback;
        scratch = draw_linked_segment_aligned_quads;
        register_node(effect, scratch);
        positions = effect->position;
        positions->x.w.i = pos_x;
        positions->velocity_x.w.i = pos_x;
        positions->y.w.i = pos_y;
        positions->velocity_y.w.i = pos_y;
        positions->z.w.i = pos_z;
        positions->velocity_z.w.i = pos_z;
        sample_angle = sample_index << 7;
        effect_state = NODE_BODY(effect);
        effect_state->step_x = (rcos(motion_angle) * rcos(sample_angle)) >> scale_shift;
        effect_state->step_y = (rsin(motion_angle) * rcos(sample_angle)) >> scale_shift;
        effect_state->step_z = rsin(sample_angle) << ((group_index >> 1) + 7);
        sprite = effect->sprite;
        /* BYTES: The color waits in the local that held the callback; a local of its own takes another register. */
        scratch = (void *)COLOR_NEUTRAL;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->source = angular_effect_sprite_source;
        sprite->tpage_abr = BLEND_ADD;
        sprite->color.word = (s32)scratch;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_state->fade_ticks = 0xC;
        effect_state->facing = facing;
    }
    sample_index++;
    if (sample_index < 0x20) {
        goto spawn;
    }
    group_index++;
    if (group_index < 4) {
        goto next_group;
    }
    return effect;
}
