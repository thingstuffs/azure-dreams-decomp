#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/effect.h"



#include "dungeon/level/unlink_entity_node_api.h"

typedef struct S_800CB600_3 {
    u8 pad_00[0x10];
    s32 unk_10;
} S_800CB600_3;

/* Updates a pulsing effect through growth, activation, and shrinkage before marking it for removal. */
void update_owner_linked_pulsing_effect(OwnerLinkedPulseBody *effect, ObjectPosition *position, SpriteFrameState *appearance) {
    u16 next_brightness;
    u16 height_offset;
    u16 frames_left;
    s8 brightness;
    s32 pulse_boost;
    s32 phase;
    s16 grow_frames;
    s16 shrink_frames;
    s16 scale_step;
    u16 old_scale;
    u16 grown_scale;
    u16 shrunk_scale;
    S_800CB600_3 *owner;

    next_brightness = effect->brightness + 1;
    effect->brightness = next_brightness;
    if ((s16)next_brightness >= 0x41) {
        effect->brightness = 0x40;
    }

    pulse_boost = ((s16)effect->brightness) * 2;
    pulse_boost *= effect->pulse_tick & 1;
    brightness = (u8)effect->brightness + pulse_boost;
    appearance->color.c.r = brightness;
    appearance->color.c.b = brightness;
    appearance->color.c.g = brightness;

    phase = effect->phase;
    effect->pulse_tick = effect->pulse_tick + 1;
    if (phase == 0) {
        height_offset = effect->height_offset - 8;
        effect->height_offset = height_offset;
        if ((s16)height_offset < -0x80) {
            effect->height_offset = -0x80;
        }

        position->z.w.i =
            (s16)(effect->start_z.w.i + effect->height_offset);

        old_scale = appearance->scale_x;
        grow_frames = ((s16)effect->scale_ticks);
        grown_scale = old_scale + ((0x1000 - old_scale) / grow_frames);
        appearance->scale_x = grown_scale;
        appearance->scale_y = grown_scale;

        frames_left = effect->scale_ticks - 1;
        effect->scale_ticks = frames_left;
        if ((s16)frames_left > 0) {
            return;
        }

        effect->scale_ticks = 0;
        if (g_dungeon_status.active_actor != 0) {
            return;
        }
        if (g_dungeon_status.pending_display_owner != 0) {
            return;
        }
        if (g_dungeon_status.flags & 8) {
            return;
        }

        g_dungeon_status.active_actor = effect;
        effect->action_flags |= 0x80;
        effect->phase++;
        return;
    }

    if (phase == 1) {
        if ((g_dungeon_status.active_actor) != 0) {
            return;
        }

        unlink_entity_node((ActorRecord *)effect);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
        owner = (u8 *)effect - 0x20;
        owner->unk_10 |= 0x80000000;
        effect->scale_ticks = 0x10;
        effect->phase++;
        return;
    }

    shrunk_scale = appearance->scale_x;
    shrink_frames = ((s16)effect->scale_ticks);
    scale_step = shrunk_scale / shrink_frames;
    shrunk_scale -= scale_step;
    appearance->scale_x = shrunk_scale;
    appearance->scale_y = shrunk_scale;

    frames_left = effect->scale_ticks - 1;
    effect->scale_ticks = frames_left;
    if ((s16)frames_left > 0) {
        return;
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_HEADER(effect)->flags |= 0x8000;
    object_flag_block.flags |= OBJECT_REMOVE_PENDING;
}
