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
void update_copied_render_object(CopiedRenderObjectBody *state, ObjectPosition *output, SpriteFrameState *target)
{
    GteOffset offsets;
    SpriteFrameState *object;
    s32 copy_word_a;
    s32 copy_word_b;
    s32 offset_mode;
    struct SpriteAttachmentEntry *object_id;
    s32 phase;
    u16 old_ticks;
    s32 signed_ticks;
    u16 target_flags;

    if (state->render_data->frameTable != golem_frame_set_3) {
        NODE_HEADER(state)->flags |= NODE_REMOVE;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }

    *output = *state->source_state;

    object = state->render_data;
    offset_mode = 0;
    object_id = object->source;
    if (resolve_record_orientation_or_fallback(object_id, object,
                      &offsets.orientation, offset_mode) != 0) {
        output->x.w.i += offsets.distance[0];
        output->y.w.i += offsets.distance[1];
        output->z.w.i += offsets.distance[2];
    }

    old_ticks = state->frames;
    phase = state->phase;
    copy_word_a = old_ticks + 1;
        state->frames = copy_word_a;

    switch (phase) {
    case 0:
        advance_sprite_animation_and_textures(target);
        target_flags = target->flags;
        if ((target_flags & 0x6000) == 0) {
            return;
        }
        target->flags = target_flags | 0x80;
        state->frames = 0;
        state->phase++;
        break;
    case 1:
        signed_ticks = (s16)copy_word_a;
        if (signed_ticks < 0x40) {
            return;
        }
        target->flags &= 0xFF7F;
        select_sprite_entry(target, 0x38, 0);
        state->frames = 0;
        state->phase = 0;
        break;
    }
}
