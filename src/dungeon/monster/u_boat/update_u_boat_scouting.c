#include "engine/graphics.h"
#include "engine/graphics/sprite_list.h"
#include "engine/texture.h"
#include "dungeon/level/floor_flags.h"
#include "shared/object_node.h"
#include "common.h"
#include "shared/actor_action_flags.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/player/object.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "dungeon/level.h"
#include "engine/node.h"
#include "dungeon/data.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "dungeon/item/full_recovery_circle.h"
#include "dungeon/monster/u_boat.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"

/* The first special command sends U-Boat along the walls to reveal the floor map. Off screen while
 * sinking, it shows the map and skips to the finish delay. Once diving, it still raises the periscope.
 * Going off screen while following a wall ends the search and sends it back to the dive point. */
void update_u_boat_scouting(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s16 height_delta;
    s16 view_dir;
    SpriteFrameState *effect_sprite;
    s16 finish_timer;
    s16 saved_angle;
    s16 pause_timer;
    s32 restore_phase;
    s32 next_phase;
    ObjectNodeHeader *effect;
    UBoatDarkSpotBody *effect_state;
    ObjectPosition *effect_position;

    s32 floor_flags;

    switch (body->action_phase) {
    case U_BOAT_SCOUTING_SINK:
        if (sprite->flags & SPRITE_OFFSCREEN) {
            pack_and_submit_cell_height_levels();
            floor_flags = dungeon_floor_flags;
            body->action_timer = U_BOAT_SCOUTING_FINISH_TICKS;
            dungeon_floor_flags = floor_flags | FLOOR_MAP_VIEW_HOLD;
            body->action_phase = U_BOAT_SCOUTING_FINISH;
            sprite->flags |= SPRITE_ANIM_DONE;
            return;
        }
        position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        height_delta = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                     actor->creature.ground_height - HEIGHT_STEP);
        height_delta -= actor->creature.ground_height;
        if (body->height_offset.w.i >= height_delta) {
            body->height_offset.w.i = height_delta;
        } else {
            body->height_offset.w.i += 12;
            if (height_delta < body->height_offset.w.i) {
                body->height_offset.w.i = height_delta;
            }
        }
        if (body->height_offset.w.i == 0) {
            SELECT_VIEW_FRAMES(sprite, uboat_dive_frames, actor->creature.facing);
            play_sound_if_enabled(AUDIO_DIVE);
            body->action_timer = 2;
            body->action_phase++;
            sprite->depth_bias = 6;
            body->action_data.halves.high = actor->creature.facing;
        }
        body->action_timer++;
        if (body->action_timer != 1) {
            return;
        }
        effect = alloc_list_node(NODE_WITH_SPRITE, &NODE_HEADER(body)->next);
        if (effect == NULL) {
            return;
        }
        body->tail.scratch.u_boat.effect = effect;
        effect->update_callback = update_u_boat_scouting_dark_spot;
        register_node(effect, draw_linked_sprites_clipped);
        effect_state = NODE_BODY(effect);
        effect_state->duration = 5;
        effect_state->owner = body;
        effect_state->owner_position = position;
        effect_sprite = effect->sprite;
        effect_sprite->tpage_abr = BLEND_SUBTRACT;
        effect_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
        effect_position = effect->position;
        effect_position->x.w.i = position->x.w.i;
        effect_position->y.w.i = position->y.w.i;
        effect_position->z.w.i = actor->creature.ground_height;
        effect_sprite = effect->sprite;
        effect_sprite->scale_x = effect_sprite->scale_y = ONE * 5 / 8;
        effect_sprite->color.c.r = effect_sprite->color.c.g = effect_sprite->color.c.b = 0;
        effect_sprite->source = uboat_dark_spot_sprite_source;
        return;
    case U_BOAT_SCOUTING_DIVE:
        body->action_timer--;
        if (body->action_timer > 0) {
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
        }
        SELECT_VIEW_FRAMES(sprite, uboat_periscope_frames, actor->creature.facing);
        body->action_timer = 3;
        body->action_phase++;
        body->tail.scratch.u_boat.saved_x = position->x.w.i;
        body->tail.scratch.u_boat.saved_y = position->y.w.i;
        body->tail.scratch.u_boat.saved_ground_height = actor->creature.ground_height;
        return;
    case U_BOAT_SCOUTING_RAISE_PERISCOPE:
        body->action_timer--;
        if (body->action_timer > 0) {
            return;
        }
        next_phase = body->action_phase;
        body->action_timer = 30;
        body->tail.scratch.u_boat.ticks = 0;
        body->tail.scratch.u_boat.step = U_BOAT_SEARCH_SCAN;
        body->tail.scratch.u_boat.substep = U_BOAT_SCAN_CHECK;
        body->tail.scratch.u_boat.mode = 0;
        body->tail.scratch.u_boat.phase = U_BOAT_WALL_SEARCH;
        next_phase += 1;
        body->action_phase = next_phase;
        return;
    case U_BOAT_SCOUTING_SCOUT:
        update_u_boat_wall_following(body, position, sprite, actor);
        return;
    case U_BOAT_SCOUTING_RETURN:
        restore_phase = body->tail.scratch.u_boat.step;
        switch (restore_phase) {
        case U_BOAT_RETURN_RESTORE:
            body->action_timer++;
            if (body->action_timer == 1) {
                u8 *facing_frames;

                position->x.w.i = body->tail.scratch.u_boat.saved_x;
                position->y.w.i = body->tail.scratch.u_boat.saved_y;
                actor->creature.ground_height = body->tail.scratch.u_boat.saved_ground_height;
                saved_angle = body->action_data.halves.high;
                actor->creature.facing = saved_angle;
                view_dir = VIEW_DIRECTION(saved_angle);
                facing_frames = sprite->frameTable;
                set_sprite_group_frame(sprite, facing_frames[view_dir], sprite->frame_index);
                body->sprite_direction = view_dir;
            }
            if (body->action_timer < 16) {
                return;
            }
            body->action_timer = 0;
            body->tail.scratch.u_boat.step++;
            sprite->flags &= ~(SPRITE_HIDDEN | SPRITE_ANIM_DONE);
            return;
        case U_BOAT_RETURN_PAUSE:
            pause_timer = body->action_timer++;
            if (pause_timer < 4) {
                return;
            }
            body->action_timer = 0;
            body->tail.scratch.u_boat.step++;
            SELECT_VIEW_FRAMES(sprite, uboat_surface_frames, actor->creature.facing);
            sprite->flags &= ~(SPRITE_HIDDEN | SPRITE_ANIM_DONE);
            play_sound_if_enabled(AUDIO_SURFACE);
            return;
        case U_BOAT_RETURN_SURFACE:
            if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
                return;
            }
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
            set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
            actor->creature.state_flags |= ACTOR_HOVERING;
            body->action_state_flags |= ACTION_NO_GRAVITY;
            if (sprite->frameTable == uboat_direction_frames) {
                return;
            }
            SELECT_VIEW_FRAMES(sprite, uboat_direction_frames, actor->creature.facing);
            body->action_timer = U_BOAT_SCOUTING_FINISH_TICKS;
            body->action_phase++;
            if (body->tail.scratch.u_boat.sprite_copy_count != 0) {
                return;
            }
            create_owner_linked_directional_object(body, position, sprite);
            return;
        }
        return;
    case U_BOAT_SCOUTING_FINISH:
        finish_timer = body->action_timer--;
        if (finish_timer > 0) {
            return;
        }
        sprite->depth_bias = 0;
        spend_actor_mp(actor, MP_POINTS(16));
        body->action_callback.handler = update_u_boat_turn;
        g_dungeon_status.active_actor = NULL;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
}
