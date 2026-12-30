#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/object_node.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/actor/effect.h"

#include "dungeon/level/unlink_entity_node_api.h"

/* Values of OwnerLinkedPulseBody.phase. */
enum OwnerPulsePhase {
    OWNER_PULSE_GROW = 0, /* Grow to full size, then claim the action as soon as it is free */
    /* Wait for the active actor to clear, then unlink the temporary caster and start its 16-tick shrink */
    OWNER_PULSE_WAIT_FOR_SPELL = 1,
    /* Shrink to zero over 16 ticks, decrement the pending action count and remove the pulse */
    OWNER_PULSE_SHRINK = 2,
};

/* Updates a pulsing effect through growth, activation, and shrinkage before marking it for removal. */
void update_owner_linked_pulsing_effect(OwnerLinkedPulseBody *effect, ObjectPosition *position,
                                        SpriteFrameState *sprite) {
    s8 brightness;
    s32 pulse_boost;
    s32 phase;
    s16 grow_frames;
    s16 shrink_frames;
    s16 scale_step;
    u16 old_scale;
    u16 grown_scale;
    u16 shrunk_scale;
    ObjectNodeHeader *effect_node;

    effect->brightness++;
    if (effect->brightness >= 0x41) {
        effect->brightness = 0x40;
    }

    pulse_boost = effect->brightness * 2;
    pulse_boost *= effect->pulse_tick & 1;
    brightness = effect->brightness + pulse_boost;
    sprite->color.c.r = brightness;
    sprite->color.c.b = brightness;
    sprite->color.c.g = brightness;

    phase = effect->phase;
    effect->pulse_tick++;
    if (phase == OWNER_PULSE_GROW) {
        effect->height_offset -= 8;
        if (effect->height_offset < -128) {
            effect->height_offset = -128;
        }

        position->z.w.i =
            (effect->start_z.w.i + effect->height_offset);

        old_scale = sprite->scale_x;
        grow_frames = effect->scale_ticks;
        grown_scale = old_scale + ((ONE - old_scale) / grow_frames);
        sprite->scale_x = grown_scale;
        sprite->scale_y = grown_scale;

        effect->scale_ticks--;
        if (effect->scale_ticks > 0) {
            return;
        }

        effect->scale_ticks = 0;
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }
        if (g_dungeon_status.pending_display_owner != NULL) {
            return;
        }
        if (g_dungeon_status.flags & TURN_PLAYER_STEP) {
            return;
        }

        g_dungeon_status.active_actor = effect;
        effect->action_flags |= ACTION_SPELL_RELEASED;
        effect->phase++;
        return;
    }

    if (phase == OWNER_PULSE_WAIT_FOR_SPELL) {
        if (g_dungeon_status.active_actor != NULL) {
            return;
        }

        unlink_entity_node((ActorRecord *)effect);  /* ring-member view: this body is a live actor-list node (joined by insert_node_before_primary_actor) seen through the callback's own view */
        effect_node = NODE_HEADER(effect);
        *(u32 *)&effect_node->update_callback |= NODE_CALLBACK_RUNS;
        effect->scale_ticks = 0x10;
        effect->phase++;
        return;
    }

    shrunk_scale = sprite->scale_x;
    shrink_frames = effect->scale_ticks;
    scale_step = shrunk_scale / shrink_frames;
    shrunk_scale -= scale_step;
    sprite->scale_x = shrunk_scale;
    sprite->scale_y = shrunk_scale;

    effect->scale_ticks--;
    if (effect->scale_ticks > 0) {
        return;
    }

    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_MARK_REMOVE(effect);
}
