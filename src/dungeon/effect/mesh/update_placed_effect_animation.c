#include "dungeon/effect/spell_effect.h"
#include "shared/audio_commands.h"
#include "dungeon/effect/screen.h"
#include "common.h"
#include "dungeon/actor/ability_eligibility.h"
#include "shared/tile_object.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "slus.h"

#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* spell.phase of the spell that draws a line to its target. */
enum LineSpellPhase {
    LINE_SPELL_BEGIN = 0, /* create the sprite at the caster */
    LINE_SPELL_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    LINE_SPELL_AIM = 2, /* wait ten ticks, then create the line */
    LINE_SPELL_WAIT_LINE = 3, /* wait 16 ticks */
    LINE_SPELL_HIT = 4, /* tint the target for 25 ticks, then do the damage; at once with the player off screen */
    LINE_SPELL_FINISH = 5, /* wait until the line has ended, then remove */
};

/* Runs the player's water line spell: aims at the first actor up to 8 tiles ahead, draws the line, then tints and
 * hits that actor. */
void update_snow_wave_spell(PlacedEffectSpellBody *spell, ObjectPosition *position_out, SpriteFrameState *unused_sprite)
{
    ObjectPosition *target_pos;
    s32 step_count;
    SpriteFrameState *tile_map;
    SpriteFrameState *tint_data;
    ObjectPosition fallback_pos;
    ActorRecord *spawned_object;
    s32 step_x;
    s32 step_y;
    s32 tile_step_3;
    s32 tile_step_4;
    ActorRecord *start_player;
    u16 wait_frames;
    u16 phase_or_timer;
    ActorRecord *child_object;
    ActorRecord *tinted_object;

    spell->counter++;
    switch (spell->spell.phase) {
    case LINE_SPELL_BEGIN:
        {
            ActorRecord *init_page;

            init_page = primary_actor_record;
            spell->counter = 0; spell->spell.phase++;
            ((PlayerRecord *)init_page)->trail_sprite_source = 0;
            create_random_angle_sprite_effect(NODE_HEADER(spell->spell.caster), spell->spell.context);
        }
    /* fallthrough */
    case LINE_SPELL_WAIT_RELEASE:
        {
            ActorRecord *player_state;
            ActorRecord *facing_player;

            if ((*spell->spell.context & ACTION_SPELL_RELEASED) == 0) {
                break;
            }
            player_state = primary_actor_record;
            spell->timer = 10;
            player_state->action_timer = 8;
            player_state->action_data.halves.high--;
            player_state->tail.player.attack_spell_id = spell->spell.spell_id;
            facing_player = primary_actor_record;
            spell->angle = facing_player->creature.facing;
            spell->spell.phase++;
            if (read_sound_mode_blocking_status(SOUND_KIND_STREAM) != SOUND_STATUS_PAUSED) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                break;
            }
            play_sound_if_enabled(AUDIO_RESUME_CD);
            break;
        }

    case LINE_SPELL_AIM:
        spell->timer--;
        if (spell->timer > 0) {
            break;
        }

        start_player = primary_actor_record;
        position_out->x.v = view_reference_entity.x.v;
        position_out->y.v = view_reference_entity.y.v;
        position_out->z.v = start_player->creature.ground_height << 16;
        tile_map = &reference_tile_object;
        spawned_object = scan_actor_along_heading(start_player, tile_map->tile_x, tile_map->tile_y, start_player->creature.facing, 8);
        spell->target = spawned_object;
        if (spawned_object != 0) {
            target_pos = NODE_HEADER(spawned_object)->position;
        } else {
            target_pos = &fallback_pos;

            target_pos->x.w.i = tile_center(tile_map->tile_x);
            target_pos->y.w.i = tile_center(tile_map->tile_y);

            for (step_count = 0; step_count < 8; step_count++) {
                ActorRecord *step_player;

                step_player = primary_actor_record;
                step_x = dir_step_x[FACING_DIRECTION(step_player->creature.facing)];
                target_pos->x.w.i += step_x << TILE_SHIFT;
                step_y = dir_step_y[FACING_DIRECTION(step_player->creature.facing)];
                target_pos->y.w.i += step_y << TILE_SHIFT;
                target_pos->z.w.i = step_player->creature.ground_height;
                target_pos->z.w.i = get_surface_height_at_record(target_pos);
                if (target_pos->z.w.i >= 0x201) {
                    ActorRecord *player;
                    player = primary_actor_record;
                    target_pos->z.w.i = player->creature.ground_height;
                }

                if (is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i,
                                    target_pos->z.w.i) != 0) {
                    ActorRecord *player;

                    player = primary_actor_record;
                    tile_step_3 = dir_step_x[FACING_DIRECTION(player->creature.facing)];
                    target_pos->x.w.i -= tile_step_3 << TILE_SHIFT;
                    tile_step_4 = dir_step_y[FACING_DIRECTION(player->creature.facing)];
                    target_pos->y.w.i -= tile_step_4 << TILE_SHIFT;
                    target_pos->z.w.i = player->creature.ground_height;
                    target_pos->z.w.i = get_surface_height_at_record(target_pos);
                    if (target_pos->z.w.i >= 0x201) {
                        ActorRecord *height_player;
                        height_player = primary_actor_record;
                        target_pos->z.w.i = height_player->creature.ground_height;
                    }
                    break;
                }
            }
        }

        create_interpolated_line_effect(spell, position_out, target_pos);
        wait_frames = 0x10;
        spell->timer = wait_frames;
        spell->spell.phase++;
        break;

    case LINE_SPELL_WAIT_LINE:
        spell->timer--;
        if (spell->timer > 0) {
            break;
        }
        phase_or_timer = 0x18;

        spell->timer = phase_or_timer;
        child_object = spell->target; spell->spell.phase++;
        if (child_object != 0) {
            func_80025508(spell, NODE_HEADER(child_object)->position);
        }
        break;

    case LINE_SPELL_HIT:
        tinted_object = spell->target;

        if (tinted_object != 0) {
            ActorRecord *reloaded_object;
            s16 tint_timer;

            tinted_object->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            tint_timer = spell->timer;
            reloaded_object = spell->target;
            tint_data = NODE_HEADER(reloaded_object)->sprite;
            if (tint_timer >= 0xC) {
                u8 blue = tint_data->color.c.b + 8;
                tint_data->color.c.b = blue;
                if (tint_data->color.c.r >= 0xE1) {
                    tint_data->color.c.r = 0xE0;
                }
            } else {
                u8 blue = tint_data->color.c.b - 8;
                tint_data->color.c.b = blue;
                if (blue < COLOR_NEUTRAL_LEVEL) {
                    tint_data->color.c.b = COLOR_NEUTRAL_LEVEL;
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            spell->timer--;
            if (spell->timer >= 0) {
                break;
            }
        }

        if (spell->target != 0) {
            u32 clear_tint_mask;
            u32 neutral_color;
            ActorRecord *reset_object;
            apply_attack_power_and_element_effects(spell->target, 10, spell->spell.variant, ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                          (spell->angle << 9) + ANGLE_HALF_TURN, spell->spell.caster, 1);
            clear_tint_mask = ~ACTOR_NO_STATUS_TINT;
            neutral_color = COLOR_NEUTRAL;
            reset_object = spell->target;
            tint_data = NODE_HEADER(reset_object)->sprite;

            reset_object->creature.state_flags &= clear_tint_mask;
            tint_data->color.word = neutral_color;
        }
        if (spell->child_updates != 0) {
            spell->spell.phase++;
            break;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(spell);
        return;

    case LINE_SPELL_FINISH:
        if (spell->child_updates != 0) {
            break;
        }

        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(spell);
        return;
    }
    spell->child_updates = 0;
}
