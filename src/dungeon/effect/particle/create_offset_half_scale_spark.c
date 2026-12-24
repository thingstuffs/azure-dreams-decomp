#include "shared/object_node.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/slus_callbacks.h"
#include "dungeon/effect/particle.h"
#include "slus.h"

#include "engine/node.h"
#include "dungeon/effect/motion.h"

/* Creates a gray half-scale spark at the source position plus the supplied offsets. */
void create_offset_half_scale_spark(ObjectPosition *source_position, s32 x_offset, s32 y_offset, s32 z_offset) {
    ObjectNodeHeader *obj;
    SpriteFrameState *sprite;
    s32 z_fixed;
    u16 x;
    u16 y;

    obj = allocate_flagged_object_node(0x212);
    if (obj != 0) {
        ObjectPosition *position;

        obj->update_callback = retire_finished_sprite_effect;
        register_node(obj, project_sprite_chain);
        sprite = obj->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->depth_bias = 6;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = obj->position;
        position->x.v = source_position->x.v;
        position->y.v = source_position->y.v;
        x = position->x.w.i;
        z_fixed = source_position->z.v;
        position->x.w.i = x + x_offset;
        y = position->y.w.i;
        position->z.v = z_fixed;
        z_fixed = ((u16)(position->z.w.i)) + z_offset;
        position->y.w.i = y + y_offset;
        position->z.w.i = z_fixed;
        sprite = obj->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        select_record_entry_and_value(sprite, effect_sprite_sources, 0);
    }
}
