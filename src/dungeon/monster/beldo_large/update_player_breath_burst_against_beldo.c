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

/* Waits for the player's attack, makes it a Breath with Beldo's defense at zero, then brightens the player amid
 * particle bursts, restores the color and ends the action. */
void update_player_breath_burst_against_beldo(EncounterBurstBody *effect) {
    ActorRecord *beldo;
    s16 draw_origin[4];
    RECT clip = { 832, 256, 64, 64 };
    ObjectNodeHeader *player_node;
    ActorRecord *player_body;
    SpriteFrameState *reference_sprite;
    s32 timer_snapshot;
    ActorRecord *player;
    s16 state;
    u16 old_timer;
    u16 phase;
    u8 shade;
    u8 red;
    u32 state_flags;
    s32 burst_x;
    s32 burst_y;
    s32 duration;
    s32 ramp_count;
    s32 late_count;
    s32 early_count;
    u32 no_tint_mask;

    player_node = &scene_object_list_anchor;
    state = effect->phase;
    player_body = NODE_BODY(player_node);

    switch (state) {
    case ENCOUNTER_BURST_WAIT:
        player = &dungeon_player_actor->actor;
        if (player->action_id != ACTOR_STATE_ATTACK) {
            return;
        }
        player->action_timer += 60;
        effect->ticks = 0;
        effect->phase++;
        player->tail.player.attack_spell_id = SPELL_BREATH;
        beldo = NODE_BODY(beldo_actor_node);
        beldo->creature.current_defense = 0;
        return;
    case ENCOUNTER_BURST_BRIGHTEN:
        effect->ticks++;
        if (effect->ticks == 6) {
            draw_origin[0] = clip.x + (clip.w >> 1);
            draw_origin[1] = clip.y + 0x30;
            draw_transformed_sprite_with_clip_rect(primary_actor_record, &clip, draw_origin, CLIP_CLEAR_BACKGROUND,
                                                   state);
        }
        if (effect->ticks >= 7) {
            if ((effect->ticks & 3) == 3) {
                duration = (rand() & 0xFF) | 0x80;
                burst_x = (s16)((rand() & 0x7F) - 0x40);
                burst_y = (s16)((rand() & 0x7F) - 0x40);
                create_timed_offset_motion_effect(player_node, duration, burst_x, burst_y,
                                                  (s16)((rand() & 0x7F) - 0x40));
            }
        }
        no_tint_mask = ACTOR_NO_STATUS_TINT;
        reference_sprite = &reference_tile_object;
        red = reference_sprite->color.c.r;
        player_body->creature.state_flags |= no_tint_mask;
        if (red < 0xFC) {
            shade = reference_sprite->color.c.b + 3;
            reference_sprite->color.c.r = reference_sprite->color.c.g = reference_sprite->color.c.b = shade;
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
                phase = 0;
            }
            do {
                ramp_count--;
                create_offset_half_scale_sprite(&view_reference_entity, (rand() & 0x3F) - 0x20, (rand() & 0x3F) - 0x20,
                                                -(rand() & 0x3F) - 0x10);
            } while (ramp_count > 0);
        }
        if (effect->ticks >= 60) {
            effect->ticks = 0;
            effect->phase++;
        }
        return;
    case ENCOUNTER_BURST_EMIT:
        old_timer = effect->ticks++;
        if (old_timer >= 14 && old_timer <= 22) {
            for (late_count = 8; late_count > 0; late_count--) {
                create_damped_directional_projectile(&view_reference_entity, (rand() & 0x3F) - 0x20,
                                                     (rand() & 0x3F) - 0x20, -(rand() & 0x1F) - 0x18);
            }
        }
        if (effect->ticks < 14) {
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
        state_flags = player_body->creature.state_flags;
        reference_tile_object.color.c.r = reference_tile_object.color.c.g =
            reference_tile_object.color.c.b = COLOR_NEUTRAL_LEVEL;
        player_body->creature.state_flags = state_flags & ~ACTOR_NO_STATUS_TINT;

        phase = effect->phase;
        effect->phase = phase + 1;
        return;
    case ENCOUNTER_BURST_REMOVE:
        g_dungeon_status.active_actor = NULL;
        NODE_MARK_REMOVE(effect);

        return;
    default:
        return;
    }
}
