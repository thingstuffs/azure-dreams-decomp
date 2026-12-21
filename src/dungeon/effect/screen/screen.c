#include "shared/object_node.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "engine/node.h"
#include "engine/scene.h"
#include "shared/sprite_frame_state.h"


#include "dungeon/effect/sprite_effect_count_data.h"









/* Updates the effect's position, then brightens and fades its color. */
void advance_linked_segment_flash(ScreenTransitionEffectBody *effect, ObjectPosition *position, SpriteFrameState *color)
{
    s16 phase;
    u16 phase_value;
    ObjectPosition *base_position;
    SpriteFrameState *source;

    sprite_effect_update_count = sprite_effect_update_count + 1;
    phase = effect->phase;
    phase_value = effect->phase;

    if (phase == 0) {
        source = effect->owner->sprite;
        if (effect->offset_ready == 0) {
            if (resolve_record_orientation_or_fallback(source->source, source,
                              &effect->attachment_offset, 0) != 0) {
                effect->offset_ready = 1;
            } else if (source->flags & 0x8000) {
                effect->offset_ready = 1;
                effect->attachment_offset.vz = -0x40;
            }
            if (effect->offset_ready == 0) {
                return;
            }
        }

        base_position = effect->owner->position;
        position->x.w.i =
            base_position->x.w.i + effect->attachment_offset.vx;
        position->y.w.i =
            base_position->y.w.i + effect->attachment_offset.vy;
        position->z.w.i =
            base_position->z.w.i + effect->attachment_offset.vz;
        if (create_linked_effect_segments(position) != 0) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            effect->phase = effect->phase + 1;
            return;
        }
    } else if (phase == 1) {
        if ((u8)color->color.word < 0xC0) {
            color->color.word += 0x202020;
            return;
        }
        effect->phase = phase_value + 1;
        return;
    } else if (phase == 2) {
        color->color.word += 0xFFFBFBFC;
        if ((u8)color->color.word == 0) {
            NODE_HEADER(effect)->flags |= 0x8000;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        }
    }
}
