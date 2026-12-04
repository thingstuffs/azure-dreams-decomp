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
void apply_countdown_scaled_effect_intensity(void *record_data, void *unused, SpriteFrameState *color_target) {
    s16 remaining_ticks;
    s32 intensity;

    intensity = (s32) (((S_809750E8_0 *)((u8 *)record_data - 0x2))->unk_98
        << 7) / (s16) ((S_809750E8_0 *)((u8 *)record_data - 0x2))->unk_AC;
    color_target->color.c.b = (s8) intensity;
    color_target->color.c.g = (s8) intensity;
    color_target->color.c.r = (s8) intensity;
    advance_sprite_animation_and_textures(color_target);
    remaining_ticks = (u16) ((S_809750E8_0 *)((u8 *)record_data - 0x2))->unk_98 - 1;
    ((S_809750E8_0 *)((u8 *)record_data - 0x2))->unk_98 = remaining_ticks;
    if ((remaining_ticks << 0x10) <= 0) {
        ((S_809750E8_0 *)((u8 *)record_data - 0x2))->unk_00 = (u16) (((S_809750E8_0 *)((u8 *)record_data
            - 0x2))->unk_00 | 0x8000);
        object_flag_block.flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
    }
}

/* Follows the source position while growing and fading the sprite, then removes it when the timer expires. */
void grow_and_fade_tracking_sprite(HikewneExpandingFadeBody *effect_arg, ObjectPosition *transform, SpriteFrameState *render_state)
{
    HikewneExpandingFadeBody *effect = effect_arg;
    s16 ticks_left;
    s32 brightness;
    u16 render_offset;
    ObjectPosition *source_transform;

    source_transform = effect->source_position;
    transform->x.w.i = source_transform->x.w.i;
    transform->y.w.i = source_transform->y.w.i;
    transform->z.w.i = source_transform->z.w.i;

    render_offset = render_state->scale_y + 0x320;
    render_state->scale_y = render_offset;
    render_state->scale_x = render_offset;

    ticks_left = effect->ticks_left - 1;
    brightness = (s32)(ticks_left * 0x50) / (s16)effect->duration;
    effect->ticks_left = (u16)ticks_left;
    render_state->color.c.b = (s8)brightness;
    render_state->color.c.g = (s8)brightness;
    render_state->color.c.r = (s8)brightness;
    advance_sprite_animation_and_textures(render_state);

    if ((s16)effect->ticks_left <= 0) {
        NODE_HEADER(effect)->flags = (u16)(NODE_HEADER(effect)->flags | 0x8000);
        object_flag_block.flags = (s32)(object_flag_block.flags | OBJECT_REMOVE_PENDING);
    }
}

/* Copies a sprite template into a gray directional effect linked to the source position. */
void create_tracking_fade_sprite(void *unused, ObjectPosition *source_pos, void *sprite_template, ActorRecord *facing_source) {
    SpriteFrameState *sprite;
    ObjectNodeHeader *effect;
    HikewneExpandingFadeBody *effect_state;
    ObjectPosition *effect_pos;
    AlignedBlock *template_data;
    AlignedBlock *src;
    AlignedBlock *dst;
    AlignedBlock *end;

    effect = allocate_list_node(0x112, &scene_object_list_anchor.next);
    template_data = sprite_template;
    if (effect != NULL) {
        effect_state = NODE_BODY(effect);
        effect_state->ticks_left = 7;
        effect_state->duration = 7;
        effect->update_callback = grow_and_fade_tracking_sprite;
        effect_state->source_position = source_pos;
        sprite = effect->sprite;
        src = template_data;
        dst = (AlignedBlock *)sprite;
        end = src + 3;
        do {
            *dst = *src;
            src++;
            dst++;
        } while (src != end);
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.c.b = 0x50;
        sprite->color.c.g = 0x50;
        sprite->color.c.r = 0x50;
        sprite->tpage_abr = 0x20;
        sprite->clut = 0xFF80;
        sprite->offset_y = 0xFFF1;
        sprite->flags = (u16) (sprite->flags | 0xC);
        register_node(effect, project_sprite_chain);
        sprite->frameTable = hikewne_tracking_fade_direction_frames;
        select_sprite_entry(sprite, *((((s32) (g_game_work.view.camera_rotation.parts.viewAngle + facing_source->facing + 0x100) >> 9) & 7)
            + hikewne_tracking_fade_direction_frames), 0);
        effect_pos = effect->position;
        effect_pos->x.w.i = source_pos->x.w.i;
        effect_pos->y.w.i = source_pos->y.w.i;
        effect_pos->z.w.i = source_pos->z.w.i;
    }
}
