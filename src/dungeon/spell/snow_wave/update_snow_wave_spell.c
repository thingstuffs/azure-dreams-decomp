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

static __inline__ void finish_snow_wave(PlacedEffectSpellBody *spell) {
    g_dungeon_status.active_actor = NULL;
    g_dungeon_status.activity_counts.parts.pending_action_count--;
    NODE_MARK_REMOVE(spell);
}

/* Snow Wave uses one tile range for its target scan and its fallback line. */
#define SNOW_WAVE_RANGE_TILES 8 /* Look ahead this far for an actor or stop at the last clear tile */

/* Scan up to eight tiles ahead of the player for an eligible target, checking height and obstacles. Draw the water
 * line, then tint and hit the target if one was found. */
void update_snow_wave_spell(PlacedEffectSpellBody *spell, ObjectPosition *position, SpriteFrameState *unused_sprite) {
    ObjectPosition *target_pos;
    s32 step_count;
    SpriteFrameState *reference_sprite;
    SpriteFrameState *target_sprite;
    ObjectPosition fallback_pos;
    ActorRecord *scanned_actor;
    ActorRecord *start_player;
    ActorRecord *hit_actor;

    spell->counter++;
    switch (spell->spell.phase) {
    case LINE_SPELL_BEGIN: {
        ActorRecord *player_record;

        player_record = primary_actor_record;
        spell->counter = 0;
        spell->spell.phase++;
        ((PlayerRecord *)player_record)->trail_sprite_source = NULL;
        create_random_angle_sprite_effect(NODE_HEADER(spell->spell.caster), spell->spell.context);
    }
    /* fallthrough */
    case LINE_SPELL_WAIT_RELEASE: {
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
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = start_player->creature.ground_height << 16;
        reference_sprite = &reference_tile_object;
        scanned_actor = scan_actor_along_heading(start_player, reference_sprite->tile_x, reference_sprite->tile_y,
                                                 start_player->creature.facing, SNOW_WAVE_RANGE_TILES);
        spell->target = scanned_actor;
        if (scanned_actor != NULL) {
            target_pos = NODE_HEADER(scanned_actor)->position;
        } else {
            target_pos = &fallback_pos;

            target_pos->x.w.i = tile_center(reference_sprite->tile_x);
            target_pos->y.w.i = tile_center(reference_sprite->tile_y);

            for (step_count = 0; step_count < SNOW_WAVE_RANGE_TILES; step_count++) {
                ActorRecord *step_player;

                step_player = primary_actor_record;
                target_pos->x.w.i += tile_origin(dir_step_x[FACING_DIRECTION(step_player->creature.facing)]);
                target_pos->y.w.i += tile_origin(dir_step_y[FACING_DIRECTION(step_player->creature.facing)]);
                target_pos->z.w.i = step_player->creature.ground_height;
                target_pos->z.w.i = get_surface_height_at_record(target_pos);
                if (target_pos->z.w.i > TERRAIN_NO_FLOOR) {
                    ActorRecord *player;
                    player = primary_actor_record;
                    target_pos->z.w.i = player->creature.ground_height;
                }

                if (is_position_blocked_or_without_floor(target_pos->x.w.i, target_pos->y.w.i,
                                                         target_pos->z.w.i) != 0) {
                    ActorRecord *player;

                    player = primary_actor_record;
                    target_pos->x.w.i -= tile_origin(dir_step_x[FACING_DIRECTION(player->creature.facing)]);
                    target_pos->y.w.i -= tile_origin(dir_step_y[FACING_DIRECTION(player->creature.facing)]);
                    target_pos->z.w.i = player->creature.ground_height;
                    target_pos->z.w.i = get_surface_height_at_record(target_pos);
                    if (target_pos->z.w.i > TERRAIN_NO_FLOOR) {
                        ActorRecord *height_player;
                        height_player = primary_actor_record;
                        target_pos->z.w.i = height_player->creature.ground_height;
                    }
                    break;
                }
            }
        }

        create_interpolated_line_effect(spell, position, target_pos);
        spell->timer = 16;
        spell->spell.phase++;
        break;

    case LINE_SPELL_WAIT_LINE:
        spell->timer--;
        if (spell->timer > 0) {
            break;
        }
        spell->timer = 24;
        hit_actor = spell->target;
        spell->spell.phase++;
        if (hit_actor != NULL) {
            func_80025508(spell, NODE_HEADER(hit_actor)->position);
        }
        break;

    case LINE_SPELL_HIT:
        if (spell->target != NULL) {
            s16 tint_timer;

            spell->target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            tint_timer = spell->timer;
            target_sprite = NODE_HEADER(spell->target)->sprite;
            if (tint_timer >= 12) {
                target_sprite->color.c.b += 8;
                if (target_sprite->color.c.r >= 0xE1) {
                    target_sprite->color.c.r = 0xE0;
                }
            } else {
                target_sprite->color.c.b -= 8;
                if (target_sprite->color.c.b < COLOR_NEUTRAL_LEVEL) {
                    target_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            spell->timer--;
            if (spell->timer >= 0) {
                break;
            }
        }

        if (spell->target != NULL) {
            ActorRecord *reset_object;
            apply_attack_power_and_element_effects(spell->target, 10, spell->spell.variant,
                                                   ACTOR_ELEMENT_WATER | HIT_NOT_REFLECTED,
                                                   (spell->angle << 9) + ANGLE_HALF_TURN, spell->spell.caster, 1);
            reset_object = spell->target;
            target_sprite = NODE_HEADER(reset_object)->sprite;

            reset_object->creature.state_flags &= ~ACTOR_NO_STATUS_TINT;
            target_sprite->color.word = COLOR_NEUTRAL;
        }
        if (spell->child_updates != 0) {
            spell->spell.phase++;
            break;
        }
        finish_snow_wave(spell);
        return;

    case LINE_SPELL_FINISH:
        if (spell->child_updates != 0) {
            break;
        }

        finish_snow_wave(spell);
        return;
    }
    spell->child_updates = 0;
}
