#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/effect.h"



#include "dungeon/level/unlink_entity_node_api.h"


/* Updates a pulsing effect through growth, activation, and shrinkage before marking it for removal. */
void update_owner_linked_pulsing_effect(OwnerLinkedPulseBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 height_offset;
    s8 brightness;
    s32 pulse_boost;
    s32 phase;
    s16 grow_frames;
    s16 shrink_frames;
    s16 scale_step;
    u16 old_scale;
    u16 grown_scale;
    u16 shrunk_scale;
    ObjectNodeHeader *owner;

    effect->brightness++;
    if ((s16)effect->brightness >= 0x41) {
        effect->brightness = 0x40;
    }

    pulse_boost = ((s16)effect->brightness) * 2;
    pulse_boost *= effect->pulse_tick & 1;
    brightness = (u8)effect->brightness + pulse_boost;
    sprite->color.c.r = brightness;
    sprite->color.c.b = brightness;
    sprite->color.c.g = brightness;

    phase = effect->phase;
    effect->pulse_tick++;
    if (phase == 0) {
        effect->height_offset -= 8;
        if ((s16)effect->height_offset < -0x80) {
            effect->height_offset = -0x80;
        }

        position->z.w.i =
            (effect->start_z.w.i + effect->height_offset);

        old_scale = sprite->scale_x;
        grow_frames = ((s16)effect->scale_ticks);
        grown_scale = old_scale + ((0x1000 - old_scale) / grow_frames);
        sprite->scale_x = grown_scale;
        sprite->scale_y = grown_scale;

        effect->scale_ticks--;
        if ((s16)effect->scale_ticks > 0) {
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
        if (g_dungeon_status.active_actor != 0) {
            return;
        }

        unlink_entity_node((ActorRecord *)effect);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
        owner = NODE_HEADER(effect);
        *(u32 *)&owner->update_callback |= 0x80000000;
        effect->scale_ticks = 0x10;
        effect->phase++;
        return;
    }

    shrunk_scale = sprite->scale_x;
    shrink_frames = ((s16)effect->scale_ticks);
    scale_step = shrunk_scale / shrink_frames;
    shrunk_scale -= scale_step;
    sprite->scale_x = shrunk_scale;
    sprite->scale_y = shrunk_scale;

    effect->scale_ticks--;
    if ((s16)effect->scale_ticks > 0) {
        return;
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_MARK_REMOVE(effect);
}
