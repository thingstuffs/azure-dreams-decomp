#include "sdk/libc.h"
#include "engine/graphics.h"
#include "slus.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "engine/node.h"
#include "dungeon/effect/sprite.h"

#include "dungeon/effect/sprite/shared_entries.h"
#include "dungeon/effect/sprite/node_update_callbacks.h"
#include "shared/slus_callbacks.h"


typedef struct S_80921B2C_4 {
    u8 pad_00[0x2A];
    u16 unk_2A;
} S_80921B2C_4;

/* Creates an effect at an offset position with direction-based motion and sprite settings. */
void create_damped_directional_projectile(ObjectPosition *position, s16 x_offset, s16 y_offset, s16 z_offset) {
    SignedPair16 direction_table[8];
    SignedPair16 *direction_source;
    s32 effect_type;
    ObjectNodeHeader *global_state;
    S_80921B2C_4 *direction_state;
    ObjectPosition *motion;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;

    direction_source = damped_projectile_direction_steps;
    memcpy(direction_table, direction_source, sizeof(direction_table));
    effect_type = 0x212;
    global_state = ((&scene_object_list_anchor));
    direction_state = NODE_BODY(global_state);
    effect = allocate_flagged_object_node(effect_type);
    if (effect != 0) {
        SpriteFrameState *render_state;

        effect->update_callback = &advance_gravity_damped_effect_motion;
        register_node(effect, project_sprite_chain);

        render_state = effect->sprite;
        render_state->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        render_state->tpage_abr = 0x20;
        render_state->depth_bias = 6;
        render_state->flags |= SPRITE_FLIP_Y;
        motion = effect->position;
        motion->x.v = (s32) position->x.v;
        motion->y.v = (s32) position->y.v;
        motion->z.v = (s32) position->z.v;
        motion->x.w.i = (u16) (((u16)(motion->x.w.i)) + x_offset);
        motion->y.w.i = (u16) (((u16)(motion->y.w.i)) + y_offset);
        motion->z.w.i = (u16) (((u16)(motion->z.w.i)) + z_offset);
        motion->velocity_x.v = direction_table[((u16)direction_state->unk_2A >> 9) & 7].x * 0x180000;
        motion->velocity_y.v = direction_table[((u16)direction_state->unk_2A >> 9) & 7].y * 0x180000;
        sprite = effect->sprite;
        sprite->scale_y = 0x800;
        sprite->scale_x = 0x800;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        select_record_entry_and_value(sprite, shared_sprite_entries, 0);
    }
}
