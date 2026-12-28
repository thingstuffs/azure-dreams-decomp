#include "common.h"
#include "dungeon/monster/beldo_large_overlay_object_data.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/object_node.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "dungeon/monster/beldo_large.h"
#include "shared/tile_object.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "shared/actor_status_flags.h"
#include "dungeon/effect/screen.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/actor/state_ids.h"
#include "shared/spell_ids.h"

/* Update a staged particle effect, ramping emission and brightness before fading out. */
/* Brightens the player sprite while ramping particle emission, then emits projectile bursts, restores
 * gray, and ends the action. */
void update_player_breath_burst_against_beldo(EncounterBurstBody *effect) {
    ActorRecord *beldo;
    s16 center[4];
    RECT clip = { 832, 256, 64, 64 };
    ObjectNodeHeader *burst_context;
    ActorRecord *render_state;
    SpriteFrameState *particle;
    s32 timer_snapshot;
    ActorRecord * actor;
    s16 state;
    u16 old_timer;
    u16 next_state;
    u8 shade;
    u8 particle_level;
    u32 render_flags;
    s32 burst_x;
    s32 burst_y;
    s32 burst_kind;
    s32 ramp_count;
    s32 late_count;
    s32 early_count;
    u32 flag_mask;

    burst_context = &scene_object_list_anchor;
    state = effect->phase;
    render_state = NODE_BODY(burst_context);

    switch (state) {
    case ENCOUNTER_BURST_WAIT:
        actor = dungeon_player_actor;
        if (actor->action_id != ACTOR_STATE_ATTACK) {
            return;
        }
        actor->action_timer += 0x3C;
        effect->ticks = 0;
        effect->phase++;
        actor->tail.player.attack_spell_id = SPELL_BREATH;
        beldo = NODE_BODY(beldo_actor_node);
        beldo->creature.current_defense = 0;
        return;
    case ENCOUNTER_BURST_BRIGHTEN:
        effect->ticks++;
        if (effect->ticks == 6) {
            center[0] = clip.x + (clip.w >> 1);
            center[1] = clip.y + 0x30;
            draw_transformed_sprite_with_clip_rect(primary_actor_record, &clip, center, 1, state);
        }
        if (effect->ticks >= 7) {
            if ((effect->ticks & 3) == 3) {
                burst_kind = (rand() & 0xFF) | 0x80;
                burst_x = (s16)((rand() & 0x7F) - 0x40);
                burst_y = (s16)((rand() & 0x7F) - 0x40);
                create_timed_offset_motion_effect(burst_context, burst_kind, burst_x, burst_y,
                    (s16)((rand() & 0x7F) - 0x40));
            }
        }
        flag_mask = ACTOR_NO_STATUS_TINT;
        particle = &reference_tile_object;
        particle_level = particle->color.c.r;
        render_state->creature.state_flags |= flag_mask;
        if (particle_level < 0xFC) {
            shade = particle->color.c.b + 3;
            particle->color.c.r = particle->color.c.g = particle->color.c.b = shade;
        }

        timer_snapshot = effect->ticks;
        ramp_count = 0;
        if (timer_snapshot >= 10) {
            ramp_count = 1;
            if (timer_snapshot >= 20) {
                ramp_count = 2;
                if (timer_snapshot >= 30) {
                    ramp_count = 3;
                    if (timer_snapshot >= 40) {
                        ramp_count = 5;
                        if (timer_snapshot < 50) {
                            ramp_count = 4;
                        }
                    }
                }
            }
        }
        timer_snapshot = effect->ticks;
        if (ramp_count > 0) {
            /* BYTES: the original tests this value but the branch left no code; the assignment inside is a stand-in that nothing reads. */
            if (timer_snapshot) {
                next_state = 0;
            }
            do {
                ramp_count--;
                create_offset_half_scale_sprite(&view_reference_entity, (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                    -(rand() & 0x3F) - 0x10);
            } while (ramp_count > 0);
        }
        if (effect->ticks >= 0x3C) {
            effect->ticks = 0; effect->phase++;
        }
        return;
    case ENCOUNTER_BURST_EMIT:
        old_timer = effect->ticks++;
        if (old_timer >= 0xE && old_timer <= 0x16) {
            for (late_count = 8; late_count > 0; late_count--) {
                create_damped_directional_projectile(&view_reference_entity, (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                    -(rand() & 0x1F) - 0x18);
            }
        }
        if (effect->ticks < 0xE) {
            for (early_count = 5; early_count > 0; early_count--) {
                create_offset_half_scale_sprite(&view_reference_entity, (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                    -(rand() & 0x3F) - 0x10);
            }
        } else {
        }
        if (reference_tile_object.color.c.r >= 0x81) {
            shade = reference_tile_object.color.c.b - 3;
            reference_tile_object.color.c.r = reference_tile_object.color.c.g =
                reference_tile_object.color.c.b = shade;
            return;
        }
        render_flags = render_state->creature.state_flags;
        reference_tile_object.color.c.r = reference_tile_object.color.c.g =
            reference_tile_object.color.c.b = COLOR_NEUTRAL_LEVEL;
        render_state->creature.state_flags = render_flags & ~ACTOR_NO_STATUS_TINT;

        next_state = effect->phase;
        effect->phase = next_state + 1;
        return;
    case ENCOUNTER_BURST_REMOVE:
        g_dungeon_status.active_actor = 0;
        NODE_MARK_REMOVE(effect);

        return;
    default:
        return;
    }
}
