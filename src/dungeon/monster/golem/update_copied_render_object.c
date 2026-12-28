#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/golem_frames.h"




/*
 * Keeps an effect sprite at its source, offset by the followed frame's attachment point, while that frame is from
 * golem_charged_direction_frames, playing it, hiding it for a while and replaying it; else removes it.
 */
void update_golem_charge_sprite(CopiedRenderObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    SVECTOR offsets;
    SpriteFrameState *object;
    s32 copy_word_a;
    s32 offset_mode;
    struct SpritePartCommand *object_id;
    s32 phase;
    u16 old_ticks;
    s32 signed_ticks;
    u16 target_flags;

    if (body->render_data->frameTable != golem_charged_direction_frames) {
        NODE_MARK_REMOVE(body);
        return;
    }

    *position = *body->source_state;

    object = body->render_data;
    offset_mode = 0;
    object_id = object->source;
    if (get_sprite_attachment_offset(object_id, object,
                      &offsets, offset_mode) != 0) {
        position->x.w.i += offsets.vx;
        position->y.w.i += offsets.vy;
        position->z.w.i += offsets.vz;
    }

    old_ticks = body->frames;
    phase = body->phase;
    copy_word_a = old_ticks + 1;
    body->frames = copy_word_a;

    switch (phase) {
    case 0:
        advance_sprite_animation_and_textures(sprite);
        target_flags = sprite->flags;
        if ((target_flags & SPRITE_ANIM_DONE) == 0) {
            return;
        }
        sprite->flags = target_flags | SPRITE_HIDDEN;
        body->frames = 0;
        body->phase++;
        break;
    case 1:
        signed_ticks = (s16)copy_word_a;
        if (signed_ticks < 0x40) {
            return;
        }
        sprite->flags &= ~SPRITE_HIDDEN;
        select_sprite_entry(sprite, 0x38, 0);
        body->frames = 0;
        body->phase = 0;
        break;
    }
}
