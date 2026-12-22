/* Unicorn effect completion, tinted sprite creation, orbiting, and fading. */
#include "engine/graphics/sprite_animation.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/unicorn/update_tinted_sprite_effect.h"
#include "shared/object_flags.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/unicorn.h"

/* Advance state and decrement the record count, setting record and global flags at completion. */
void update_tinted_sprite_effect(TintedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += 0x10000;
    advance_sprite_animation_and_textures(sprite);
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Create a tinted sprite effect at the supplied position with a random variant. */
void create_tinted_sprite_effect_at(AngularOffsetEffectBody *unused, ObjectPosition *position_data, SpriteFrameState *unused_sprite) {
    TintedSpriteEffectBody *effect_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_pos;

    effect = allocate_flagged_object_node(0x212);
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect_state->remaining_ticks = 0xF;
        effect->update_callback = &update_tinted_sprite_effect;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->tpage_abr = 0x20;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        effect_pos = effect->position;
        effect_state->origin_x = (s32)position_data->x.v;
        effect_state->origin_y = (s32)position_data->y.v;
        effect_pos->x.w.i = position_data->x.w.i;
        effect_pos->y.w.i = position_data->y.w.i;
        effect_pos->z.w.i = position_data->z.w.i;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = 0x800;
        sprite->color.c.b = 0x60;
        sprite->color.c.g = 0xFF;
        sprite->color.c.r = 0xFF;
        effect_state->red = 0xFF;
        effect_state->green = sprite->color.c.g;
        effect_state->blue = sprite->color.c.b;
        select_record_entry_and_value(sprite, &shared_sprite_entries, rand() & 1);
        sprite->clut = 0x7DCF;
        sprite->flags |= SPRITE_OWN_CLUT;
    }
}

/* Update the effect's orbit and height, fade its color, and mark it for removal when its life expires. */
void update_orbit_height_and_fade_effect(AngularOffsetEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s16 life;
    s16 angle;

    angle = effect->angle - 0x12C;
    effect->angle = angle;
    position->x.v = (s32) (effect->center_x + (rcos(angle) * 0x280));
    position->y.v = (s32) (effect->center_y + (rsin((s16) effect->angle) * 0x280));
    position->z.v += -0xA0000;
    advance_sprite_animation_and_textures(sprite);
    if ((effect->remaining_ticks < 0x11) && (effect->pulse_state == 0) && !(rand() & 0xF)) {
        create_tinted_sprite_effect_at(effect, position, sprite);
    }
    life = effect->remaining_ticks;
    if (life < 0xA) {
        sprite->color.c.r = (effect->red * life) / 9;
        sprite->color.c.g = (effect->green * effect->remaining_ticks) / 9;
        sprite->color.c.b = (effect->blue * effect->remaining_ticks) / 9;
    }
    effect->remaining_ticks--;
    if ((s16)effect->remaining_ticks <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Creates a yellow effect at an angular offset from the supplied position. */
/* Creates a yellow Unicorn effect on a circular offset, with supplied height, random texture variant, and
 * orbit callback. */
void create_orbiting_tinted_sprite(ActorRecord *unused_body, ObjectPosition *origin, SpriteFrameState *unused_sprite, ActorRecord *unused_actor,
    s16 angle, u16 height_offset) {
    ObjectNodeHeader *effect;
    AngularOffsetEffectBody *effect_state;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s16 wrapped_angle;

    effect = allocate_flagged_object_node(0x212);
    wrapped_angle = angle;
    if (effect != 0) {
        effect_state = NODE_BODY(effect);
        effect_state->remaining_ticks = 0x14;
        effect_state->angle = angle;
        effect->update_callback = &update_orbit_height_and_fade_effect;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = 0x20;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = effect->position;
        effect_state->center_x = origin->x.v;
        effect_state->center_y = origin->y.v;

        while (wrapped_angle >= 0x1001) {
            wrapped_angle -= 0x1000;
        }

        position->x.v = effect_state->center_x + rcos(wrapped_angle) * 0x280;
        position->y.v = effect_state->center_y + rsin(wrapped_angle) * 0x280;
        position->z.w.i = origin->z.w.i + height_offset;

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = 0x400;
        sprite->color.c.b = 0x60;
        sprite->color.c.g = 0xFF;
        sprite->color.c.r = 0xFF;
        effect_state->red = 0xFF;
        effect_state->green = sprite->color.c.g;
        effect_state->blue = sprite->color.c.b;

        select_record_entry_and_value(sprite, directional_sprite_entries, rand() & 1);
        sprite->clut = 0x7DCF;
        sprite->flags |= SPRITE_OWN_CLUT;
    }
}
