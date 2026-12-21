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

extern s16 get_surface_height_at_record(void *);

/* Advances the object effect through placement, animation, and cleanup states. */
void update_placed_effect_animation(PlacedEffectSpellBody *state, ObjectPosition *position_out)
{
    PlacedEffectSpellBody *self = state;
    ObjectPosition *position = position_out;
    ObjectPosition *target_pos;
    s32 step_count;
    SpriteFrameState *tile_map;
    SpriteFrameState *tint_data;
    ObjectPosition fallback_pos;
    ActorRecord *spawned_object;
    u16 timer;
    s32 state_index;
    s32 tile_step;
    s32 tile_step_2;
    s32 tile_step_3;
    s32 tile_step_4;
    ActorRecord *player_2;
    u16 wait_frames;
    u16 next_state_2;
    ActorRecord *child_object;
    ActorRecord *tinted_object;

    timer = self->counter;
    state_index = self->spell.phase;
    timer++;
    self->counter = timer;
    switch (state_index) {
    case 0:
        {
            ActorRecord *init_page;
            u16 next_state;

            next_state = self->spell.phase;
            init_page = primary_actor_record;
            self->counter = 0;
            next_state++;
            self->spell.phase = next_state;
            ((PlayerRecord *)init_page)->trail_sprite_source = 0;
            func_800243C0(NODE_HEADER(self->spell.caster), self->spell.context);
        }
    case 1:
        {
            ActorRecord *player_state;
            ActorRecord *facing_player;

            if ((*self->spell.context & 0x80) == 0) {
                break;
            }
            player_state = primary_actor_record;
            self->timer = 10;
            player_state->action_timer = 8;
            player_state->unk_A4.halves.high--;
            player_state->tail.player.attack_spell_id = self->spell.spell_id;
            facing_player = primary_actor_record;
            self->angle = facing_player->facing;
            self->spell.phase++;
            if (read_sound_mode_blocking_status(4) != 2) {
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                break;
            }
            play_sound_if_enabled(AUDIO_RESUME_CD);
            break;
        }

    case 2:
        timer = self->timer;
        timer--;
        self->timer = timer;
        if ((s32)((u32)timer << 16) > 0) {
            break;
        }

        player_2 = primary_actor_record;
        position->x.v = view_reference_entity.x.v;
        position->y.v = view_reference_entity.y.v;
        position->z.v = (s32)player_2->ground_height << 16;
        tile_map = &reference_tile_object;
        spawned_object = scan_actor_along_heading(player_2, tile_map->tile_x, tile_map->tile_y, player_2->facing, 8);
        self->object = spawned_object;
        if (spawned_object != 0) {
            target_pos = NODE_HEADER(spawned_object)->position;
        } else {
            u8 tile_x;
            u8 tile_y;

            target_pos = &fallback_pos;

            tile_x = tile_map->tile_x;
            target_pos->x.w.i = (tile_x << 6) + 0x20;
            tile_y = tile_map->tile_y;
            target_pos->y.w.i = (tile_y << 6) + 0x20;

            for (step_count = 0; step_count < 8; step_count++) {
                ActorRecord *step_player;

                step_player = primary_actor_record;
                tile_step = dir_step_x[(step_player->facing >> 9) & 7];
                target_pos->x.w.i += tile_step << 6;
                tile_step_2 = dir_step_y[(step_player->facing >> 9) & 7];
                target_pos->y.w.i += tile_step_2 << 6;
                target_pos->z.w.i = step_player->ground_height;
                target_pos->z.w.i = get_surface_height_at_record(target_pos);
                if (target_pos->z.w.i >= 0x201) {
                    ActorRecord *player;
                    player = primary_actor_record;
                    target_pos->z.w.i = player->ground_height;
                }

                if ((check_left_tile_and_center_height((u16)target_pos->x.w.i, (u16)target_pos->y.w.i,
                                    target_pos->z.w.i) << 16) != 0) {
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

        create_interpolated_line_effect(self, position, target_pos);
        wait_frames = 0x10;
        self->timer = wait_frames;
        self->spell.phase = self->spell.phase + 1;
        break;

    case 3:
        timer = self->timer;
        timer--;
        self->timer = timer;
        if ((s32)((u32)timer << 16) > 0) {
            break;
        }
        next_state_2 = 0x18;

        self->timer = next_state_2;
        next_state_2 = self->spell.phase;
        child_object = self->object;
        next_state_2++;
        self->spell.phase = next_state_2;
        if (child_object != 0) {
            func_80025508(self, NODE_HEADER(child_object)->position);
        }
        break;

    case 4:
        tinted_object = self->object;

        if (tinted_object != 0) {
            ActorRecord *reloaded_object;
            s16 tint_timer;

            tinted_object->flags1C |= 0x10000000;
            tint_timer = self->timer;
            reloaded_object = self->object;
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

        if ((reference_tile_object.flags & 0x8000) == 0) {
            timer = self->timer;
            timer--;
            self->timer = timer;
            if ((s32)((u32)timer << 16) >= 0) {
                break;
            }
        }

        if (self->object != 0) {
            u32 clear_tint_mask;
            u32 neutral_color;
            ActorRecord *reset_object;
            s32 effect_size = 10;
            s32 effect_scale;
            effect_scale = effect_size;
            apply_attack_power_and_element_effects(self->object, effect_size, self->spell.variant, effect_scale,
                          (s16)((self->angle << 9) + 0x800), self->spell.caster, 1);
            clear_tint_mask = 0xEFFFFFFF;
            neutral_color = 0x00808080;
            reset_object = self->object;
            tint_data = NODE_HEADER(reset_object)->sprite;

            reset_object->flags1C &= clear_tint_mask;
            tint_data->color.word = neutral_color;
        }
        if (self->line_activity != 0) {
            self->spell.phase++;
            break;
        }
        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(self)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;

    case 5:
        if (self->line_activity != 0) {
            break;
        }

        g_dungeon_status.active_actor = 0;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_HEADER(self)->flags |= 0x8000;
        object_flag_block.flags |= OBJECT_REMOVE_PENDING;
        return;
    }
    self->line_activity = 0;
}
