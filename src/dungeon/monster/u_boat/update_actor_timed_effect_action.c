#include "engine/graphics.h"
#include "engine/texture.h"
#include "dungeon/level/floor_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "m2c_compat.h"
#include "records/Rec_D_80082E80.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"



extern u8 clipped_sprite_renderer_address[];
#include "dungeon/monster/u_boat.h"

/* Update the actor action sequence, including its effect, animations, and position restoration. */
/* Starts U-Boat's terrain effect, runs its obstacle-following movement, restores its saved position, and
 * spends MP. */
void update_actor_timed_effect_action(ActorRecord *action, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 height_delta;
    s16 height;
    s16 view_dir;
    SpriteFrameState *effect_sprite;
    u16 timer;
    u16 finish_timer;
    u16 effect_timer;
    u16 start_timer;
    u16 windup_timer;
    u16 restore_timer;
    u16 saved_angle;
    u16 pause_timer;
    u8 phase;
    s32 restore_phase;
    s32 next_phase;
    ObjectNodeHeader *effect;
    UBoatAuraEffectBody *effect_state;
    ObjectPosition *effect_position;

    s32 global_flags;

    phase = action->action_phase;
    switch (phase) {
    case 0:
        if (sprite->flags & 0x8000) {
            {
                s32 finish_phase;
                pack_and_submit_cell_height_levels();
                finish_phase = 5;
                global_flags = dungeon_floor_flags;
                action->action_timer = finish_phase;
                dungeon_floor_flags = global_flags | FLOOR_MAP_VIEW_HOLD;
                action->action_phase = finish_phase;
            }
            sprite->flags = (u16) (sprite->flags | 0x6000);
            return;
        }
        position->velocity_z.v = 0;
        position->velocity_y.v = 0;
        position->velocity_x.v = 0;
        height_delta = sample_terrain_surface_height(((u16)position->x.w.i), ((u16)position->y.w.i), actor->ground_height
            - 0x20);
        height = actor->ground_height;
        height_delta -= height;
        if (action->height_offset.parts.high >= height_delta) {
            action->height_offset.parts.high = height_delta;
        } else {
            action->height_offset.parts.high = action->height_offset.parts.high + 0xC;
            if (height_delta < action->height_offset.parts.high) {
                action->height_offset.parts.high = height_delta;
            }
        }
        if (action->height_offset.parts.high == 0) {
            sprite->frameTable = uboat_aura_start_frames;
            select_sprite_entry(sprite, uboat_aura_start_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
            play_sound_if_enabled(0x800);
            action->action_timer = 2U;
            action->action_phase = (u8) (action->action_phase + 1);
            sprite->depth_bias = 6;
            action->unk_A4.halves.high = actor->facing;
        }
        effect_timer = action->action_timer + 1;
        action->action_timer = effect_timer;
        if ((s16) effect_timer != 1) {
            return;
        }
        effect = allocate_list_node(0x12, &NODE_HEADER(action)->next);
        if (effect == NULL) {
            return;
        }
        action->unk_AC.address = effect;
        effect->update_callback = u_boat_timed_effect_update_address;
        register_node(effect, clipped_sprite_renderer_address);
        effect_state = NODE_BODY(effect);
        effect_state->duration = 5;
        effect_state->owner = action;
        effect_state->source = position;
        effect_sprite = effect->sprite;
        effect_sprite->tpage_abr = 0x40;
        effect_sprite->flags = (u16) (effect_sprite->flags | 0xC);
        effect_position = effect->position;
        effect_position->x.w.i = (u16) ((u16)position->x.w.i);
        effect_position->y.w.i = (u16) ((u16)position->y.w.i);
        effect_position->z.w.i = actor->ground_height;
        effect_sprite = effect->sprite;
        effect_sprite->scale_y = 0xA00;
        effect_sprite->scale_x = 0xA00;
        effect_sprite->color.c.b = 0;
        effect_sprite->color.c.g = 0;
        effect_sprite->color.c.r = 0;
        effect_sprite->source = uboat_aura_sprite_data;
        return;
    case 1:
        start_timer = action->action_timer - 1;
        action->action_timer = start_timer;
        if ((start_timer << 0x10) > 0) {
            if (!(sprite->flags & 0xE000)) {
                return;
            }
        }
        sprite->frameTable = uboat_aura_later_frames;
        select_sprite_entry(sprite, uboat_aura_later_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
        action->action_timer = 3U;
        action->action_phase = (u8) (action->action_phase + 1);
        action->unk_B4.halves.high = position->x.w.i;
        /* BYTES: this action handler saves the position y halfword in its +0xB8 action scratch (sh/lhu) over the two bytes ActorRecord declares there (kewne uses them as two bytes) */
        *(u16 *)&action->unk_B8 = (u16) ((u16)position->y.w.i);
        /* BYTES: this action handler keeps its +0xBA action scratch as one halfword (sh/lhu) over the two bytes ActorRecord declares there */
        *(u16 *)&action->unk_BA = actor->ground_height;
        return;
    case 2:
        windup_timer = action->action_timer - 1;
        action->action_timer = windup_timer;
        if ((windup_timer << 0x10) > 0) {
            return;
        }
        next_phase = action->action_phase;
        action->action_timer = 0x1EU;
        action->unk_A8 = 0;
        action->unk_B0.parts.step = 0U;
        action->unk_B0.parts.substep = 0;
        action->unk_B4.parts.mode = 0;
        action->unk_B0.parts.phase = 0;
        next_phase += 1;
        action->action_phase = next_phase;
        return;
    case 3:
        update_actor_movement_history(action, position, sprite, actor);
        return;
    case 4:
        restore_phase = action->unk_B0.parts.step;
        switch (restore_phase) {
        case 0:
            restore_timer = action->action_timer + 1;
            action->action_timer = restore_timer;
            if ((s16) restore_timer == 1) {
                position->x.w.i = action->unk_B4.halves.high;
                /* BYTES: this action handler saves the position y halfword in its +0xB8 action scratch (sh/lhu) over the two bytes ActorRecord declares there (kewne uses them as two bytes) */
                position->y.w.i = *(u16 *)&action->unk_B8;
                /* BYTES: this action handler keeps its +0xBA action scratch as one halfword (sh/lhu) over the two bytes ActorRecord declares there */
                actor->ground_height = *(u16 *)&action->unk_BA;
                saved_angle = action->unk_A4.halves.high;
                actor->facing = saved_angle;
                view_dir = ((s32) (g_game_work.view.camera_rotation.parts.viewAngle + (s16) saved_angle + 0x100) >> 9) & 7;
                {
                    u8 *facing_frames = sprite->frameTable;
                    select_indirect_table_entry(sprite, facing_frames[view_dir], sprite->frame_index);
                }
                action->sprite_direction = view_dir;
            }
            if (action->action_timer < 0x10) {
                return;
            }
            action->action_timer = 0U;
            action->unk_B0.parts.step = (u8) (action->unk_B0.parts.step + 1);
            sprite->flags = (u16) (sprite->flags & 0x9F7F);
            return;
        case 1:
            pause_timer = action->action_timer;
            action->action_timer = pause_timer + 1;
            if ((s16) pause_timer < 4) {
                return;
            }
            action->action_timer = 0U;
            action->unk_B0.parts.step = (u8) (action->unk_B0.parts.step + 1);
            sprite->frameTable = u_boat_aura_frames;
            select_sprite_entry(sprite, u_boat_aura_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
            sprite->flags = (u16) (sprite->flags & 0x9F7F);
            play_sound_if_enabled(0x801);
            return;
        case 2:
            if (!(sprite->flags & 0xE000)) {
                return;
            }
            position->velocity_z.v = 0;
            position->velocity_y.v = 0;
            position->velocity_x.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            actor->flags1C = (actor->flags1C | 0x40000);
            action->action_state_flags = (u16) (action->action_state_flags | 8);
            if (sprite->frameTable == uboat_default_frames) {
                return;
            }
            sprite->frameTable = uboat_default_frames;
            select_sprite_entry(sprite, uboat_default_frames[((s32) (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + 0x100) >> 9) & 7], 0);
            action->action_timer = 5U;
            action->action_phase = (u8) (action->action_phase + 1);
            if (action->unk_B0.parts.state != 0) {
                return;
            }
            create_owner_linked_directional_object(action, position, sprite);
            return;
        }
        return;
    case 5:
        finish_timer = action->action_timer;
        action->action_timer = finish_timer - 1;
        if ((finish_timer << 0x10) > 0) {
            return;
        }
        sprite->depth_bias = 0;
        spend_actor_mp(actor, 0x1000);
        action->unk_8C.handler = update_actor_turn_and_action;
        g_dungeon_status.active_actor = 0;
        actor->action_flags = (u16) (actor->action_flags & ACTOR_ACTION_CLEAR_PENDING_MASK);
        return;
    }
}
