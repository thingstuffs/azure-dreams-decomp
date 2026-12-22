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
#include "dungeon/item/begin_familiar_restoration_effects_g01015.h"
#include "dungeon/monster/u_boat.h"
#include "shared/actor_status_flags.h"

/* Update the actor action sequence, including its effect, animations, and position restoration. */
/* Starts U-Boat's terrain effect, runs its obstacle-following movement, restores its saved position, and
 * spends MP. */
void update_actor_timed_effect_action(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 height_delta;
    s16 view_dir;
    SpriteFrameState *effect_sprite;
    u16 finish_timer;
    u16 saved_angle;
    u16 pause_timer;
    s32 restore_phase;
    s32 next_phase;
    ObjectNodeHeader *effect;
    UBoatAuraEffectBody *effect_state;
    ObjectPosition *effect_position;

    s32 global_flags;

    switch (body->action_phase) {
    case 0:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            s32 finish_phase;
            pack_and_submit_cell_height_levels();
            finish_phase = 5;
            global_flags = dungeon_floor_flags;
            body->action_timer = finish_phase;
            dungeon_floor_flags = global_flags | FLOOR_MAP_VIEW_HOLD;
            body->action_phase = finish_phase;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        height_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i, actor->ground_height
            - 0x20);
        height_delta -= actor->ground_height;
        if (body->height_offset.parts.high >= height_delta) {
            body->height_offset.parts.high = height_delta;
        } else {
            body->height_offset.parts.high += 0xC;
            if (height_delta < body->height_offset.parts.high) {
                body->height_offset.parts.high = height_delta;
            }
        }
        if (body->height_offset.parts.high == 0) {
            sprite->frameTable = uboat_aura_start_frames;
            select_sprite_entry(sprite, uboat_aura_start_frames[VIEW_DIRECTION(actor->facing)], 0);
            play_sound_if_enabled(0x800);
            body->action_timer = 2;
            body->action_phase++;
            sprite->depth_bias = 6;
            body->action_data.halves.high = actor->facing;
        }
        body->action_timer++;
        if ((s16) body->action_timer != 1) {
            return;
        }
        effect = allocate_list_node(0x12, &NODE_HEADER(body)->next);
        if (effect == NULL) {
            return;
        }
        body->tail.scratch.u_boat.effect = effect;
        effect->update_callback = u_boat_timed_effect_update_address;
        register_node(effect, clipped_sprite_renderer_address);
        effect_state = NODE_BODY(effect);
        effect_state->duration = 5;
        effect_state->owner = body;
        effect_state->source = position;
        effect_sprite = effect->sprite;
        effect_sprite->tpage_abr = 0x40;
        effect_sprite->flags = effect_sprite->flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
        effect_position = effect->position;
        effect_position->x.w.i = position->x.w.i;
        effect_position->y.w.i = position->y.w.i;
        effect_position->z.w.i = actor->ground_height;
        effect_sprite = effect->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = 0xA00;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = 0;
        effect_sprite->source = uboat_aura_sprite_data;
        return;
    case 1:
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        sprite->frameTable = uboat_aura_later_frames;
        select_sprite_entry(sprite, uboat_aura_later_frames[VIEW_DIRECTION(actor->facing)], 0);
        body->action_timer = 3;
        body->action_phase++;
        body->tail.scratch.u_boat.saved_x = position->x.w.i;
        body->tail.scratch.u_boat.saved_y = position->y.w.i;
        body->tail.scratch.u_boat.saved_ground_height = actor->ground_height;
        return;
    case 2:
        body->action_timer--;
        if ((s16)body->action_timer > 0) {
            return;
        }
        next_phase = body->action_phase;
        body->action_timer = 0x1E;
        body->tail.scratch.u_boat.ticks = 0;
        body->tail.scratch.u_boat.step = 0;
        body->tail.scratch.u_boat.substep = 0;
        body->tail.scratch.u_boat.mode = 0;
        body->tail.scratch.u_boat.phase = 0;
        next_phase += 1;
        body->action_phase = next_phase;
        return;
    case 3:
        update_actor_movement_history(body, position, sprite, actor);
        return;
    case 4:
        restore_phase = body->tail.scratch.u_boat.step;
        switch (restore_phase) {
        case 0:
            body->action_timer++;
            if ((s16) body->action_timer == 1) {
                u8 *facing_frames;

                position->x.w.i = body->tail.scratch.u_boat.saved_x;
                position->y.w.i = body->tail.scratch.u_boat.saved_y;
                actor->ground_height = body->tail.scratch.u_boat.saved_ground_height;
                saved_angle = body->action_data.halves.high;
                actor->facing = saved_angle;
                view_dir = VIEW_DIRECTION((s16) saved_angle);
                facing_frames = sprite->frameTable;
                select_indirect_table_entry(sprite, facing_frames[view_dir], sprite->frame_index);
                body->sprite_direction = view_dir;
            }
            if (body->action_timer < 0x10) {
                return;
            }
            body->action_timer = 0;
            body->tail.scratch.u_boat.step++;
            sprite->flags &= ~(SPRITE_HIDDEN | SPRITE_ANIM_DONE);
            return;
        case 1:
            pause_timer = body->action_timer++;
            if ((s16) pause_timer < 4) {
                return;
            }
            body->action_timer = 0;
            body->tail.scratch.u_boat.step++;
            sprite->frameTable = u_boat_aura_frames;
            select_sprite_entry(sprite, u_boat_aura_frames[VIEW_DIRECTION(actor->facing)], 0);
            sprite->flags &= ~(SPRITE_HIDDEN | SPRITE_ANIM_DONE);
            play_sound_if_enabled(0x801);
            return;
        case 2:
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            actor->flags1C |= ACTOR_HOVERING;
            body->action_state_flags |= 8;
            if (sprite->frameTable == uboat_default_frames) {
                return;
            }
            sprite->frameTable = uboat_default_frames;
            select_sprite_entry(sprite, uboat_default_frames[VIEW_DIRECTION(actor->facing)], 0);
            body->action_timer = 5;
            body->action_phase++;
            if (body->tail.scratch.u_boat.state != 0) {
                return;
            }
            create_owner_linked_directional_object(body, position, sprite);
            return;
        }
        return;
    case 5:
        finish_timer = body->action_timer--;
        if ((s16)finish_timer > 0) {
            return;
        }
        sprite->depth_bias = 0;
        spend_actor_mp(actor, 0x1000);
        body->action_callback.handler = update_actor_turn_and_action;
        g_dungeon_status.active_actor = 0;
        actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
}
