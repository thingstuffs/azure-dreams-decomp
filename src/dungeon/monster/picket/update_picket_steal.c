#include "shared/actor_status_flags.h"
#include "shared/dungeon_floor.h"
#include "dungeon/level/tile_flags.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "dungeon/monster/picket.h"
#include "shared/sprite_frame_state.h"
#include "shared/tile_object.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/actor/status.h"
#include "dungeon/player/object.h"
#include "dungeon/spell/casting_and_effect_loading.h"
#include "engine/graphics.h"
#include "dungeon/system.h"
#include "dungeon/actor/state.h"
#include "dungeon/data.h"
#include "dungeon/monster/picket_movement_data.h"

#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
#include "shared/actor_action_flags.h"
#include "dungeon/actor.h"
#include "dungeon/level/tile.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/level/room_count_data.h"

#define PICKET_STEAL_DEPART_GROUP 0x37
enum PicketAppearStep {
    PICKET_APPEAR_FIRST_STEP = 0, /* Start the full reappearance after choosing a destination */
    PICKET_APPEAR_SOUND_STEP = 4, /* Play the teleport sound at the midpoint of the stretch */
    PICKET_APPEAR_LAST_STEP = 7, /* Skip to the last scale entry for a Picket on the player side */
    PICKET_APPEAR_STEP_COUNT = 8, /* Finish once all reappearance scales have been shown */
};

/* ActorRecord.action_phase of the theft. */
enum PicketStealPhase {
    PICKET_STEAL_BEGIN = 0, /* leave the tile */
    /* Dash forward for three updates and reverse on the fourth. Off screen, reverse immediately. */
    PICKET_STEAL_DASH = 1,
    PICKET_STEAL_BACK_OFF = 2, /* step back until the end of the frames; one on the player's side stays on its tile */
    PICKET_STEAL_TURN = 3, /* turn to facing ANGLE_QUARTER_TURN; off screen skip the turn */
    PICKET_STEAL_CHOOSE_TILE = 4, /* look for a new tile */
    PICKET_STEAL_APPEAR = 5, /* grow back to size there over eight ticks (at once off screen or on the player's
                              * side), then spend MP, give control back */
};

/* Animates Picket's dash and retreat, selects a new valid tile when allowed, then restores sprite scale
 * and spends MP. */
void update_picket_steal(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor) {
    s32 start_x;
    s32 start_y;
    s32 y_step;
    s32 x_step;
    void **frame_slot;
    s32 value;
    u32 has_floor;
    s16 height;
    s32 attempts_left;
    SpriteFrameState *reference_tile;
    DungeonFloorGenerationState *level;
    value = FACING_DIRECTION(actor->creature.facing);
    x_step = dir_step_x[value];
    y_step = dir_step_y[value];
    switch (body->action_phase) {
    case PICKET_STEAL_BEGIN:
        update_map_cell_flags_with_item_limit(sprite->tile_x, sprite->tile_y,
                                              (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                                  ? TILE_PLAYER_SIDE_COUNT_MASK
                                                  : TILE_OTHER_SIDE_COUNT_MASK);
        SELECT_VIEW_FRAMES(sprite, picket_dash_direction_frames, actor->creature.facing);
        position->velocity_x.v = (x_step << 19) + (x_step << 18);
        position->velocity_y.v = (y_step << 19) + (y_step << 18);
        body->action_timer = 4;
        play_sound_if_enabled(AUDIO_MONSTER_LUNGE);
        body->action_phase++;
    /* fallthrough */
    case PICKET_STEAL_DASH:
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer--;
            if (body->action_timer > 0) {
                return;
            }
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        frame_slot = &sprite->frameTable;
        *frame_slot = picket_steal_direction_frames;
        select_sprite_entry(sprite,
                            picket_steal_direction_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        body->action_timer = 0;
        position->velocity_x.v = (-x_step) << 18;
        position->velocity_y.v = (-y_step) << 18;
        body->action_phase++;
        return;

    case PICKET_STEAL_BACK_OFF:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        position->velocity_x.v = position->velocity_y.v = 0;
        SELECT_VIEW_FRAMES(sprite, picket_direction_frames, actor->creature.facing);
        if (actor->creature.state_flags & ACTOR_PLAYER_SIDE) {
            body->action_timer = PICKET_APPEAR_LAST_STEP;
            body->action_phase = PICKET_STEAL_APPEAR;
            return;
        }
        actor->creature.facing &= ANGLE_MASK;
        body->action_phase++;
        return;

    case PICKET_STEAL_TURN: {
        u16 angle = actor->creature.facing;
        if ((actor->creature.facing == ANGLE_QUARTER_TURN) ||
            (sprite->flags & SPRITE_OFFSCREEN)) {
            select_sprite_entry(sprite, PICKET_STEAL_DEPART_GROUP, 0);
            body->action_phase++;
            return;
        }
        if (angle > ANGLE_QUARTER_TURN && angle <= 3 * ANGLE_QUARTER_TURN) {
            actor->creature.facing = angle - 0x80;
            return;
        }
        actor->creature.facing = (angle + 0x80) & ANGLE_MASK;
        return;
    }

    case PICKET_STEAL_CHOOSE_TILE:
        if (!(sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            return;
        }
        select_sprite_entry(sprite, 0x38, 0);
        attempts_left = 0x40;
        reference_tile = &reference_tile_object;
        level = &floor_generation_state;
        body->action_timer = PICKET_APPEAR_FIRST_STEP;
        start_x = sprite->tile_x;
        start_y = sprite->tile_y;

        for (;;) {
            if (--attempts_left <= 0) {
                sprite->tile_x = start_x;
                sprite->tile_y = start_y;
                body->action_phase++;
                return;
            }
            value = select_dungeon_spawn_tile(&sprite->tile_x, &sprite->tile_y);
            if (value < 0) {
                continue;
            }
            if (value == reference_tile->room_index &&
                level->room_count >= RELOCATION_MIN_ROOMS_TO_AVOID) {
                continue;
            }
            value = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                                  position->z.w.i - 128);
            has_floor = value <= TERRAIN_NO_FLOOR;
            if (has_floor) {
                body->action_phase++;
                return;
            }
        }

    case PICKET_STEAL_APPEAR: {
        u8 *facing_frames;

        sprite->scale_x = picket_dash_scale_x_steps[body->action_timer];
        sprite->scale_y = picket_dash_scale_y_steps[body->action_timer];
        if (body->action_timer == PICKET_APPEAR_SOUND_STEP) {
            play_sound_if_enabled(AUDIO_TELEPORT);
        }
        if (!(sprite->flags & SPRITE_OFFSCREEN)) {
            body->action_timer++;
            if (body->action_timer < PICKET_APPEAR_STEP_COUNT) {
                return;
            }
        }
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        refresh_actor_proximity_state(actor);
        height = sample_terrain_surface_height(tile_center(sprite->tile_x), tile_center(sprite->tile_y),
                                               position->z.w.i - 128);
        actor->creature.ground_height = height;
        sprite->frameTable = picket_direction_frames;
        spend_actor_mp(actor, MP_POINTS(2));
        facing_frames = sprite->frameTable;
        select_sprite_entry(sprite,
                            facing_frames[VIEW_DIRECTION(actor->creature.facing)], 0);
        set_tile_flags_or_count_occupant(sprite->tile_x, sprite->tile_y,
                                         (actor->creature.state_flags & ACTOR_PLAYER_SIDE)
                                             ? TILE_PLAYER_SIDE_COUNT_MASK
                                             : TILE_OTHER_SIDE_COUNT_MASK);
        set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);
        sprite->scale_x = sprite->scale_y = ONE;
        body->action_callback.handler = update_picket_turn;
        advance_status_timers(actor);
        actor->creature.pending_turn_updates = 0;
        actor->creature.action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        return;
    }
    }
}
