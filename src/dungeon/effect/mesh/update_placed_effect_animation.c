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

extern void func_800243C0(void *, void *);
#include "dungeon/item/actor_target.h"
#include "dungeon/item.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/system.h"
#include "shared/actor_status_flags.h"

extern s16 get_surface_height_at_record(void *);

/* Advances the object effect through placement, animation, and cleanup states. */
void update_placed_effect_animation(PlacedEffectSpellBody *spell, ObjectPosition *position_out)
{
    ObjectPosition *target_pos;
    s32 step_count;
    SpriteFrameState *tile_map;
    SpriteFrameState *tint_data;
    ObjectPosition fallback_pos;
    ActorRecord *spawned_object;
    u16 timer;
    s32 state_index;
    s32 step_x;
    s32 step_y;
    s32 tile_step_3;
    s32 tile_step_4;
    ActorRecord *start_player;
    u16 wait_frames;
    u16 phase_or_timer;
    ActorRecord *child_object;
    ActorRecord *tinted_object;

    state_index = spell->spell.phase; spell->counter++;
    switch (state_index) {
    case 0:
        {
            ActorRecord *init_page;

            init_page = primary_actor_record;
            spell->counter = 0; spell->spell.phase++;
            ((PlayerRecord *)init_page)->trail_sprite_source = 0;
            func_800243C0(NODE_HEADER(spell->spell.caster), spell->spell.context);
        }
    /* fallthrough */
    case 1:
        {
            ActorRecord *player_state;
            ActorRecord *facing_player;

            if ((*spell->spell.context & 0x80) == 0) {
                break;
            }
            player_state = primary_actor_record;
            spell->timer = 10;
            player_state->action_timer = 8;
            player_state->action_data.halves.high--;
            player_state->tail.player.attack_spell_id = spell->spell.spell_id;
            facing_player = primary_actor_record;
            spell->angle = facing_player->facing;
            spell->spell.phase++;
            if (read_sound_mode_blocking_status(4) != 2) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                break;
            }
            play_sound_if_enabled(AUDIO_RESUME_CD);
            break;
        }

    case 2:
        spell->timer--;
        if ((s16)((u32)(s16)spell->timer) > 0) {
            break;
        }

        start_player = primary_actor_record;
        position_out->x.v = view_reference_entity.x.v;
        position_out->y.v = view_reference_entity.y.v;
        position_out->z.v = (s32)start_player->ground_height << 16;
        tile_map = &reference_tile_object;
        spawned_object = scan_actor_along_heading(start_player, tile_map->tile_x, tile_map->tile_y, start_player->facing, 8);
        spell->object = spawned_object;
        if (spawned_object != 0) {
            target_pos = NODE_HEADER(spawned_object)->position;
        } else {
            target_pos = &fallback_pos;

            target_pos->x.w.i = (tile_map->tile_x << 6) + 0x20;
            target_pos->y.w.i = (tile_map->tile_y << 6) + 0x20;

            for (step_count = 0; step_count < 8; step_count++) {
                ActorRecord *step_player;

                step_player = primary_actor_record;
                step_x = dir_step_x[(step_player->facing >> 9) & 7];
                target_pos->x.w.i += step_x << 6;
                step_y = dir_step_y[(step_player->facing >> 9) & 7];
                target_pos->y.w.i += step_y << 6;
                target_pos->z.w.i = step_player->ground_height;
                target_pos->z.w.i = get_surface_height_at_record(target_pos);
                if (target_pos->z.w.i >= 0x201) {
                    ActorRecord *player;
                    player = primary_actor_record;
                    target_pos->z.w.i = player->ground_height;
                }

                if (check_left_tile_and_center_height(target_pos->x.w.i, target_pos->y.w.i,
                                    target_pos->z.w.i) != 0) {
                    ActorRecord *player;

                    player = primary_actor_record;
                    tile_step_3 = dir_step_x[(player->facing >> 9) & 7];
                    target_pos->x.w.i -= tile_step_3 << 6;
                    tile_step_4 = dir_step_y[(player->facing >> 9) & 7];
                    target_pos->y.w.i -= tile_step_4 << 6;
                    target_pos->z.w.i = player->ground_height;
                    target_pos->z.w.i = get_surface_height_at_record(target_pos);
                    if (target_pos->z.w.i >= 0x201) {
                        ActorRecord *height_player;
                        height_player = primary_actor_record;
                        target_pos->z.w.i = height_player->ground_height;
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

    case 3:
        spell->timer--;
        if ((s32)((u32)(s16)spell->timer << 16) > 0) {
            break;
        }
        phase_or_timer = 0x18;

        spell->timer = phase_or_timer;
        child_object = spell->object; spell->spell.phase++;
        if (child_object != 0) {
            func_80025508(spell, NODE_HEADER(child_object)->position);
        }
        break;

    case 4:
        tinted_object = spell->object;

        if (tinted_object != 0) {
            ActorRecord *reloaded_object;
            s16 tint_timer;

            tinted_object->flags1C |= ACTOR_NO_STATUS_TINT;
            tint_timer = spell->timer;
            reloaded_object = spell->object;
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
                if (blue < 0x80) {
                    tint_data->color.c.b = 0x80;
                }
            }
        }

        if ((reference_tile_object.flags & SPRITE_OFFSCREEN) == 0) {
            spell->timer--;
            if ((s32)((u32)(s16)spell->timer << 16) >= 0) {
                break;
            }
        }

        if (spell->object != 0) {
            u32 clear_tint_mask;
            u32 neutral_color;
            ActorRecord *reset_object;
            apply_attack_power_and_element_effects(spell->object, 10, spell->spell.variant, 10,
                          (s16)((spell->angle << 9) + 0x800), spell->spell.caster, 1);
            clear_tint_mask = 0xEFFFFFFF;
            neutral_color = 0x00808080;
            reset_object = spell->object;
            tint_data = NODE_HEADER(reset_object)->sprite;

            reset_object->flags1C &= clear_tint_mask;
            tint_data->color.word = neutral_color;
        }
        if (spell->line_activity != 0) {
            spell->spell.phase++;
            break;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(spell);
        return;

    case 5:
        if (spell->line_activity != 0) {
            break;
        }

        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(spell);
        return;
    }
    spell->line_activity = 0;
}
