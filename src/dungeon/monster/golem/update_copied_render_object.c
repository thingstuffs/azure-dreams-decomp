#include "common.h"
#include "slus/imports.h"
#include "dungeon/monster/golem.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_flags.h"
#include "records/Rec_D_80082E80.h"
#include "engine/scene.h"
#include "engine/graphics.h"
#include "dungeon/monster/golem_frames.h"




/*
 * Copies the source position, offset by the render object's orientation, and cycles the 0x80 flag
 * of the target sprite on a timer; removes itself once the render data no longer uses the third
 * golem frame set.
 */
void update_copied_render_object(CopiedRenderObjectBody *body, ObjectPosition *position, SpriteFrameState *sprite)
{
    GteOffset offsets;
    SpriteFrameState *object;
    s32 copy_word_a;
    s32 offset_mode;
    struct SpriteAttachmentEntry *object_id;
    s32 phase;
    u16 old_ticks;
    s32 signed_ticks;
    u16 target_flags;

    if (body->render_data->frameTable != golem_frame_set_3) {
        NODE_MARK_REMOVE(body);
        return;
    }

    *position = *body->source_state;

    object = body->render_data;
    offset_mode = 0;
    object_id = object->source;
    if (resolve_record_orientation_or_fallback(object_id, object,
                      &offsets.orientation, offset_mode) != 0) {
        position->x.w.i += offsets.distance[0];
        position->y.w.i += offsets.distance[1];
        position->z.w.i += offsets.distance[2];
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
