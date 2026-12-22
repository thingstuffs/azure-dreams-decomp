#include "engine/graphics/sprite_animation.h"
#include "dungeon/effect/particle/display_copy_records.h"
#include "shared/entity.h"
/* Hikewne effect intensity, transformed effect animation, and directional effect creation. */
#include "shared/object_node.h"
#include "dungeon/monster/hikewne/apply_countdown_scaled_effect_intensity.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/monster/hikewne.h"

/* Sets sprite brightness from the remaining lifetime, advances animation, and flags the expired effect. */
void apply_countdown_scaled_effect_intensity(HikewneCountdownBody *effect, ObjectPosition *unused_position, SpriteFrameState *sprite) {
    s32 intensity;

    intensity = (effect->ticks_left << 7) / effect->duration;
    sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = intensity;
    advance_sprite_animation_and_textures(sprite);
    effect->ticks_left--;
    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Follows the source position while growing and fading the sprite, then removes it when the timer expires. */
void grow_and_fade_tracking_sprite(HikewneExpandingFadeBody *effect, ObjectPosition *transform, SpriteFrameState *render_state)
{
    s16 ticks_left;
    s32 brightness;
    u16 render_offset;
    ObjectPosition *source_transform;

    source_transform = effect->source_position;
    transform->x.w.i = source_transform->x.w.i;
    transform->y.w.i = source_transform->y.w.i;
    transform->z.w.i = source_transform->z.w.i;

    render_offset = render_state->scale_y + 0x320;
    render_state->scale_x = render_state->scale_y = render_offset;

    ticks_left = effect->ticks_left - 1;
    brightness = (s32)(ticks_left * 0x50) / (s16)effect->duration;
    effect->ticks_left = (u16)ticks_left;
    render_state->color.c.r = render_state->color.c.g = render_state->color.c.b = brightness;
    advance_sprite_animation_and_textures(render_state);

    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
    }
}

/* Copies a sprite template into a gray directional effect linked to the source position. */
void create_tracking_fade_sprite(ActorRecord *unused_body, ObjectPosition *source_pos, SpriteFrameState *sprite_template, ActorRecord *actor) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    HikewneExpandingFadeBody *effect_state;
    ObjectPosition *effect_pos;

    effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 7;
        effect_state->duration = 7;
        effect->update_callback = grow_and_fade_tracking_sprite;
        effect_state->source_position = source_pos;
        sprite = effect->sprite;
        *sprite = *sprite_template;
        sprite->scale_x = sprite->scale_y = 0x1000;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x50;
        sprite->tpage_abr = 0x20;
        sprite->clut = 0xFF80;
        sprite->offset_y = -0xF;
        sprite->flags = sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        register_node(effect, project_sprite_chain);
        sprite->frameTable = hikewne_tracking_fade_direction_frames;
        select_sprite_entry(sprite, hikewne_tracking_fade_direction_frames[VIEW_DIRECTION(actor->facing)], 0);
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
    }
}
