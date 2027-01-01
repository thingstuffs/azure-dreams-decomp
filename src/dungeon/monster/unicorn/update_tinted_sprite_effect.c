/* Unicorn effect completion, tinted sprite creation, orbiting, and fading. */
#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect.h"
#include "shared/direction.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "dungeon/monster/unicorn/update_tinted_sprite_effect.h"
#include "shared/object_flags.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/unicorn.h"

/* Move the effect sprite one unit down per update while animating it, then mark it for removal once its countdown
 * runs out. */
void update_tinted_sprite_effect(TintedSpriteEffectBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    position->z.v += WORLD_UNITS(1);
    advance_sprite_animation_and_textures(sprite);
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Create a tinted sprite effect at the supplied position with a random variant. */
void create_tinted_sprite_effect_at(AngularOffsetEffectBody *unused, ObjectPosition *position,
                                    SpriteFrameState *unused_sprite) {
    TintedSpriteEffectBody *effect_state;
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    ObjectPosition *effect_pos;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->remaining_ticks = 15;
        effect->update_callback = &update_tinted_sprite_effect;
        register_node(effect, project_sprite_chain);
        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_pos = effect->position;
        effect_state->origin_x = position->x.v;
        effect_state->origin_y = position->y.v;
        effect_pos->x.w.i = position->x.w.i;
        effect_pos->y.w.i = position->y.w.i;
        effect_pos->z.w.i = position->z.w.i;
        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 2;
        sprite->color.c.b = UNICORN_SPARK_BLUE;
        sprite->color.c.g = COLOR_CHANNEL_MAX;
        sprite->color.c.r = COLOR_CHANNEL_MAX;
        effect_state->red = COLOR_CHANNEL_MAX;
        effect_state->green = sprite->color.c.g;
        effect_state->blue = sprite->color.c.b;
        select_record_entry_and_value(sprite, &shared_sprite_entries, rand() & 1);
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
    }
}

/* Update the effect's orbit and height, fade its color, and mark it for removal when its life expires. */
void update_orbit_height_and_fade_effect(AngularOffsetEffectBody *effect, ObjectPosition *position,
                                         SpriteFrameState *sprite) {
    s16 life;
    s16 angle;

    angle = effect->angle - 0x12C;
    effect->angle = angle;
    position->x.v = effect->center_x + (rcos(angle) * 0x280);
    position->y.v = effect->center_y + (rsin(effect->angle) * 0x280);
    position->z.v += WORLD_UNITS(-10);
    advance_sprite_animation_and_textures(sprite);
    if ((effect->remaining_ticks < 17) && (effect->suppress_sparks == 0) && !(rand() & 0xF)) {
        create_tinted_sprite_effect_at(effect, position, sprite);
    }
    life = effect->remaining_ticks;
    if (life < 10) {
        sprite->color.c.r = (effect->red * life) / 9;
        sprite->color.c.g = (effect->green * effect->remaining_ticks) / 9;
        sprite->color.c.b = (effect->blue * effect->remaining_ticks) / 9;
    }
    effect->remaining_ticks--;
    if (effect->remaining_ticks <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates a yellow Unicorn effect on a circular offset, with supplied height, random texture variant, and
 * orbit callback. */
void create_orbiting_tinted_sprite(ActorRecord *unused_body, ObjectPosition *origin, SpriteFrameState *unused_sprite,
                                   ActorRecord *unused_actor, s16 angle, u16 height_offset) {
    ObjectNodeHeader *effect;
    AngularOffsetEffectBody *effect_state;
    SpriteFrameState *sprite;
    ObjectPosition *position;
    s16 wrapped_angle;

    effect = alloc_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
    wrapped_angle = angle;
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->remaining_ticks = 20;
        effect_state->angle = angle;
        effect->update_callback = &update_orbit_height_and_fade_effect;
        register_node(effect, project_sprite_chain);

        sprite = effect->sprite;
        sprite->tpage_abr = BLEND_ADD;
        sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;

        position = effect->position;
        effect_state->center_x = origin->x.v;
        effect_state->center_y = origin->y.v;

        while (wrapped_angle >= 0x1001) {
            wrapped_angle -= ANGLE_FULL_TURN;
        }

        position->x.v = effect_state->center_x + rcos(wrapped_angle) * 0x280;
        position->y.v = effect_state->center_y + rsin(wrapped_angle) * 0x280;
        position->z.w.i = origin->z.w.i + height_offset;

        sprite = effect->sprite;
        sprite->scale_x = sprite->scale_y = ONE / 4;
        sprite->color.c.b = UNICORN_SPARK_BLUE;
        sprite->color.c.g = COLOR_CHANNEL_MAX;
        sprite->color.c.r = COLOR_CHANNEL_MAX;
        effect_state->red = COLOR_CHANNEL_MAX;
        effect_state->green = sprite->color.c.g;
        effect_state->blue = sprite->color.c.b;

        select_record_entry_and_value(sprite, directional_sprite_entries, rand() & 1);
        sprite->clut = CLUT_ID(DUNGEON_EFFECT_CLUT_X, DUNGEON_EFFECT_CLUT_Y);
        sprite->flags |= SPRITE_OWN_CLUT;
    }
}
