#include "dungeon/monster/beldo_large.h"
#include "dungeon/monster/beldo_large_data.h"
#include "shared/runtime_dispatch.h"
#include "shared/sprite_frame_state.h"

#include "common.h"
#include "shared/dir_step.h"
#include "shared/entity_objects.h"
#include "shared/record_ptrs.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "dungeon/player/item.h"
#include "sdk/libgte.h"
#include "dungeon/system.h"
#include "dungeon/level.h"
#include "engine/texture.h"
#include "dungeon/data.h"
#include "dungeon/effect/particle.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite/beldo_pulse_data.h"
#include "engine/sprite/set_sprite_group_frame.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "slus.h"
#include "dungeon/level/generation_cell.h"

/* Script actions in ActorRecord.action_id. The scene can also select or advance an action. */
enum KewneSceneAction {
    KEWNE_INITIAL_WAIT = 0,
    KEWNE_FIRST_APPROACH = 1,
    KEWNE_PAUSE = 2,
    KEWNE_TURN_AND_TURN_BACK = 3,
    KEWNE_SECOND_APPROACH = 4,
    KEWNE_HOVER_BEFORE_SLIDE = 5,

    KEWNE_START_SLIDE = 6,
    KEWNE_SLIDE_AND_HIDE = 7,
    KEWNE_PULSE_AHEAD_OF_BELDO = 9,
    KEWNE_REAPPEAR_WITH_SWORD = 10,
    KEWNE_MOVE_BACKWARD = 11,
    KEWNE_HOVER_BEFORE_TURN = 12,
    KEWNE_TURN_AND_SET_DEFENSE = 13,
    KEWNE_HOVER_WITH_SWORD = 14,

    KEWNE_START_SWORD_DELIVERY = 15,
    KEWNE_CARRY_SWORD_TO_PLAYER = 16,
    KEWNE_CLIMB_AND_TURN = 17,
    KEWNE_HOVER_AFTER_CLIMB = 18,

    KEWNE_OPEN_CENTER = 19,
    KEWNE_FLY_TO_BELDO = 20,
    KEWNE_HOLD_FIRST_FRAME = 21,
    KEWNE_BOUNCE_AND_TURN = 22,
    KEWNE_TURN_FOR_LAUNCH = 24,
    KEWNE_LONG_FLIGHT = 25,

    KEWNE_START_HOP = 30,
    KEWNE_HOP = 31,
    KEWNE_TURN_SIDE_TO_SIDE = 32,
    KEWNE_RISE = 33,
    KEWNE_SPIRAL = 34,
    KEWNE_HOVER_OVER_PLAYER = 35,

    KEWNE_WAIT_FOR_EGG_REMOVAL = 40,
    KEWNE_TOWN_DELAY = 41,
    KEWNE_REQUEST_TOWN = 42,

    KEWNE_HOVER_UNTIL_EGG_GONE = 45,
    KEWNE_HOVER_DURING_TOWN_DELAY = 46,
    KEWNE_REQUEST_TOWN_AFTER_HOVER = 47,
    KEWNE_AFTER_TOWN_REQUEST = 48,
};

enum {
    KEWNE_BOB_OFFSET = -24,
    KEWNE_CLIMB_SOUND = 0x81A,
    KEWNE_REAPPEAR_DISTANCE = 40,
    KEWNE_DELIVERY_TICKS = 30,
    KEWNE_FLIGHT_TO_BELDO_TICKS = 20,
    KEWNE_TOWN_DELAY_TICKS = 60,
    KEWNE_BOUNCE_START = 10,
    KEWNE_BOUNCE_SAMPLES = 8,
    KEWNE_SPIRAL_TICKS = 88,
    KEWNE_SPIRAL_DECAY_TICKS = 97
};

static __inline__ void next_kewne_action(ActorRecord *actor) {
    actor->action_timer = 0;
    actor->action_id++;
}

static __inline__ void unblock_center_row(MapGrid *map, DungeonGenerationCell *cells, s32 row) {
    cells[(row << map->shiftX) + 31].flags &= ~TILE_BLOCKED;
    cells[(row << map->shiftX) + 32].flags &= ~TILE_BLOCKED;
    cells[(row << map->shiftX) + 33].flags &= ~TILE_BLOCKED;
}

/* At the end this clears the X velocity, not the Y velocity that moved the actor. */
static __inline__ void approach_along_y(ActorRecord *actor, ObjectPosition *motion, s32 ticks) {
    motion->y.v += motion->velocity_y.v;
    if (++actor->action_timer >= ticks) {
        next_kewne_action(actor);
        motion->velocity_x.v = 0;
    }
}

static __inline__ void pause_on_first_frame(SpriteFrameState *sprite) {
    if (sprite->frame_index == 0) {
        sprite->flags |= SPRITE_ANIM_PAUSED;
    }
}

static __inline__ void reset_kewne_hover(ActorRecord *actor) {
    actor->height_offset.parts.high = KEWNE_BOB_OFFSET;
    actor->action_count = 0;
    actor->action_work.height = 0;
}

static __inline__ void resume_slow_bob(SpriteFrameState *sprite, ActorRecord *kewne) {
    sprite->frameTable = beldo_slow_bob_direction_frames;
    sprite->flags &= ~SPRITE_ANIM_PAUSED;
    select_sprite_entry(sprite, beldo_slow_bob_direction_frames[VIEW_DIRECTION(kewne->creature.facing)], 0);
}

static __inline__ void move_kewne_xy(ObjectPosition *motion) {
    motion->x.v += motion->velocity_x.v;
    motion->y.v += motion->velocity_y.v;
}

static __inline__ s16 fly_one_tick(ActorRecord *actor, ObjectPosition *motion) {
    move_kewne_xy(motion);
    motion->z.v += motion->velocity_z.v;
    return ++actor->action_timer;
}

/* Count a pending action only when the egg check releases this wait. */
static __inline__ void advance_if_no_hikewne_egg(ActorRecord *actor) {
    if (ground_lacks_hikewne_egg() != 0) {
        next_kewne_action(actor);
        g_dungeon_status.activity_counts.parts.pending_action_count++;
    }
}

static __inline__ void tick_town_delay(ActorRecord *actor) {
    if (++actor->action_timer >= KEWNE_TOWN_DELAY_TICKS) {
        next_kewne_action(actor);
    }
}

static __inline__ void hover_over_player(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    face_scripted_kewne_and_snap_to_player(actor, position, sprite);
    update_phase_driven_motion_offset(actor, position, sprite);
}

static __inline__ void snapshot_party_and_request_town(ActorRecord *actor) {
    snapshot_inventory_and_familiars(dungeon_player_actor);
    snapshot_inventory_familiar_records();
    runtime_dispatch_state.entry_flags = TOWN_ENTRY_FROM_DUNGEON;
    request_scene_state_with_parameters(SCENE_TOWN_ENTRY, 0, 0, 0, TOWN_ENTRY_FROM_DUNGEON);
    actor->action_id++;
}

static __inline__ void turn_kewne_forward(ActorRecord *kewne) {
    kewne->creature.facing += ANGLE_STEP;
    if (kewne->creature.facing >= ANGLE_FULL_TURN) {
        kewne->creature.facing -= ANGLE_FULL_TURN;
    }
}

/* Counts the tick. Two steps forward, a pause, then the same two steps back.
 * The facing may pass a full turn in between. */
static __inline__ void turn_and_turn_back(ActorRecord *actor, ActorRecord *kewne) {
    actor->action_timer++;
    if (actor->action_timer == 3) {
        kewne->creature.facing += ANGLE_STEP;
    }
    if (actor->action_timer == 4) {
        kewne->creature.facing += ANGLE_STEP;
    }
    if (actor->action_timer == 18) {
        kewne->creature.facing -= ANGLE_STEP;
    }
    if (actor->action_timer == 20) {
        kewne->creature.facing -= ANGLE_STEP;
    }
}

/* Stops and hides Kewne, and parks the actor at world position 1, 1. */
static __inline__ void stop_and_hide_kewne(ObjectPosition *motion, SpriteFrameState *sprite) {
    motion->velocity_x.v = 0;
    sprite->flags |= SPRITE_HIDDEN;
    motion->x.w.i = motion->y.w.i = 1;
}

static __inline__ void start_slide_effects(ObjectPosition *beldo_pos) {
    create_rotating_clipped_sprite(beldo_pos, CLIPPED_SPRITE_INCREASE_ANGLE);
    create_rotating_clipped_sprite(beldo_pos, CLIPPED_SPRITE_DECREASE_ANGLE);
    create_color_cycling_pulse(beldo_pos);
    create_layered_sprite_pulse(beldo_pos);
}

static __inline__ void carry_sword_to_player(ActorRecord *actor, ObjectPosition *motion) {
    motion->velocity_x.v = (view_reference_entity.x.v - motion->x.v) / actor->action_timer;
    motion->velocity_y.v = (view_reference_entity.y.v - motion->y.v) / actor->action_timer;
    move_kewne_xy(motion);
}

static __inline__ void hand_sword_to_player(void) {
    ActionOffsetObjectBody *sword = NODE_BODY(encounter_offset_object);

    /* The sword callback equips the player and removes the effect. */
    sword->phase = SWORD_EQUIP_PLAYER;
}

static __inline__ void unblock_center(MapGrid *map, DungeonGenerationCell *cells) {
    unblock_center_row(map, cells, 31);
    unblock_center_row(map, cells, 32);
    unblock_center_row(map, cells, 33);
}

/* The velocity fields hold the destination for the entire flight. */
static __inline__ void set_flight_destination(ObjectPosition *motion, ObjectPosition *beldo_pos) {
    motion->velocity_x.v = beldo_pos->x.v;
    motion->velocity_y.v = beldo_pos->y.v;
    motion->velocity_z.v = beldo_pos->z.v;
}

/* The velocity fields hold the destination. Kewne arrives when the timer runs out. */
static __inline__ void fly_to_beldo(ActorRecord *actor, ObjectPosition *motion) {
    motion->x.v += (motion->velocity_x.v - motion->x.v) / actor->action_timer;
    motion->y.v += (motion->velocity_y.v - motion->y.v) / actor->action_timer;
    motion->z.v += (motion->velocity_z.v - motion->z.v) / actor->action_timer;
}

/* Counts the tick and follows a half sine wave upward from the ground. */
static __inline__ void advance_kewne_bounce(ActorRecord *actor, ObjectPosition *motion, ActorRecord *kewne) {
    u16 bounce_tick = actor->action_timer++;

    /* Test the old tick and sample the half sine wave with the new tick. */
    if (bounce_tick >= KEWNE_BOUNCE_START &&
        bounce_tick < KEWNE_BOUNCE_START + KEWNE_BOUNCE_SAMPLES) {
        actor->action_work.height =
            rsin((actor->action_timer - KEWNE_BOUNCE_START) * (ANGLE_HALF_TURN / KEWNE_BOUNCE_SAMPLES)) << 8;
        motion->z.w.i = kewne->creature.ground_height - actor->action_work.parts.high;
    }
}

/* Counts the tick. Turns one step at a time from side to side, five steps each way,
 * then takes up the slow bob again. */
static __inline__ void turn_side_to_side(ActorRecord *actor, SpriteFrameState *sprite, ActorRecord *kewne) {
    s16 turn_tick;
    s16 heading;

    turn_tick = ++actor->action_timer;
    if (turn_tick == 2 || turn_tick == 8 || turn_tick == 10 || turn_tick == 16 || turn_tick == 18) {
        heading = kewne->creature.facing;
        heading += ANGLE_STEP;
        if (heading >= ANGLE_FULL_TURN) {
            heading -= ANGLE_FULL_TURN;
        }
        kewne->creature.facing = heading;
    }

    turn_tick = actor->action_timer; /* BYTES: Without the second read the code differs. */
    if (turn_tick == 4 || turn_tick == 6 || turn_tick == 12 || turn_tick == 14 || turn_tick == 20) {
        heading = kewne->creature.facing;
        heading -= ANGLE_STEP;
        if (heading < 0) {
            heading += ANGLE_FULL_TURN;
        }
        kewne->creature.facing = heading;
    }

    if (actor->action_timer == 26) {
        resume_slow_bob(sprite, kewne);
    }
}

/* Stops the rise, turns by a quarter and keeps the reached height as the offset from the ground. */
static __inline__ void end_rise_in_hover(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                         ActorRecord *actor) {
    u16 world_z;
    s16 ground_height;
    s16 facing_angle;
    u8 *frame_table;

    world_z = position->z.w.i;
    position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
    ground_height = actor->creature.ground_height;
    body->action_count = 0;
    body->action_work.height = 0;
    body->height_offset.parts.high = world_z - ground_height;

    facing_angle = actor->creature.facing;
    facing_angle += ANGLE_QUARTER_TURN;
    if (facing_angle >= ANGLE_FULL_TURN) {
        facing_angle -= ANGLE_FULL_TURN;
    }
    actor->creature.facing = facing_angle;

    frame_table = sprite->frameTable;
    select_sprite_entry(sprite, frame_table[VIEW_DIRECTION(facing_angle)], 0);
}

/* Keeps the frame index when the view changes. */
static __inline__ void update_kewne_view(ActorRecord *actor, SpriteFrameState *sprite, ActorRecord *kewne) {
    s16 view_direction = VIEW_DIRECTION(kewne->creature.facing);

    if (actor->sprite_direction != view_direction) {
        u8 *frame_table = sprite->frameTable;

        set_sprite_group_frame(sprite, frame_table[view_direction], sprite->frame_index);
        actor->sprite_direction = view_direction;
    }

    if (dir_sprite_flag[view_direction] != 0) {
        sprite->flags |= SPRITE_FLIP_X;
    } else {
        sprite->flags &= ~SPRITE_FLIP_X;
    }
}

/* Advance one tick of Kewne's scene with Beldo, from the approach and sword
 * delivery to the flights and the request to return to town. The scene script
 * can select another action even when this callback only updates the hover. */
void update_kewne_scene_and_town_return(ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    PackedDirectionOffsets beldo_steps = beldo_direction_steps;
    SignedPair16 steps[DIRECTION_COUNT] = {
        { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 }, { 0, -1 }, { 1, -1 }
    };
    MapGrid *map = &g_game_work.map;
    DungeonGenerationCell *cells = map->cells;
    s32 action;
    ActorRecord *beldo;
    ActorRecord *kewne = NODE_BODY(beldo_script_node); /* BYTES: The same body as actor, but actor compiles to other code. */
    ObjectPosition *beldo_pos;
    s32 angle;
    s16 turn_angle; /* BYTES: A local in each block, or a helper that turns the facing back, compiles to other code. */

    advance_sprite_animation_and_textures(sprite);
    action = actor->action_id;
    beldo_pos = beldo_actor_node->position;
    beldo = NODE_BODY(beldo_actor_node);

    switch (action) {
    /* Both pauses include tick zero. The two runs along negative Y last 56 and 16 ticks. */
    case KEWNE_INITIAL_WAIT:
        if (actor->action_timer++ >= 30) {
            next_kewne_action(actor);
            position->velocity_y.v = WORLD_UNITS(-8);
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_FIRST_APPROACH:
        approach_along_y(actor, position, 56);
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_PAUSE:
        if (actor->action_timer++ >= 30) {
            next_kewne_action(actor);
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_TURN_AND_TURN_BACK:
        turn_and_turn_back(actor, kewne);
        if (actor->action_timer == 30) {
            next_kewne_action(actor);
            position->velocity_x.v = 0;
            position->velocity_y.v = WORLD_UNITS(-8);
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_SECOND_APPROACH:
        approach_along_y(actor, position, 16);
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    /* Trigger the effects at Beldo on tick 3 of the slide and hide Kewne on tick 8. */
    case KEWNE_START_SLIDE:
        sprite->frameTable = beldo_script_slide_direction_frames;
        select_sprite_entry(sprite, beldo_script_slide_direction_frames[VIEW_DIRECTION(kewne->creature.facing)], 3);
        next_kewne_action(actor);
        position->velocity_x.v = WORLD_UNITS(2);
        break;

    case KEWNE_SLIDE_AND_HIDE:
        position->x.v += position->velocity_x.v;
        if (++actor->action_timer >= 8) {
            next_kewne_action(actor);
            stop_and_hide_kewne(position, sprite);
        }
        if (actor->action_timer == 3) {
            start_slide_effects(beldo_pos);
        }
        break;

    case KEWNE_PULSE_AHEAD_OF_BELDO:
        create_forward_layered_sprite_pulse(action, beldo);
        next_kewne_action(actor);
        break;

    /* Appear ahead of Beldo. Turn a quarter turn from his heading and move backward. */
    case KEWNE_REAPPEAR_WITH_SWORD:
        if (++actor->action_timer >= 2) {
            s32 facing;

            next_kewne_action(actor);
            sprite->flags &= ~SPRITE_HIDDEN;
            position->x.w.i = beldo_pos->x.w.i +
                              beldo_steps.pair[FACING_DIRECTION(beldo->creature.facing)].x * KEWNE_REAPPEAR_DISTANCE;
            position->y.w.i = beldo_pos->y.w.i +
                              beldo_steps.pair[FACING_DIRECTION(beldo->creature.facing)].y * KEWNE_REAPPEAR_DISTANCE;
            reset_kewne_hover(actor);

            facing = (u16)beldo->creature.facing;
            angle = facing - ANGLE_QUARTER_TURN;
            facing = (s16)angle < 0 ? angle + ANGLE_FULL_TURN : angle;
            kewne->creature.facing = facing;

            actor->sprite_direction = 1;
            SELECT_VIEW_FRAMES(sprite, beldo_fast_bob_direction_frames, kewne->creature.facing);
            position->velocity_x.v = -WORLD_UNITS(steps[FACING_DIRECTION(kewne->creature.facing)].x);
            position->velocity_y.v = -WORLD_UNITS(steps[FACING_DIRECTION(kewne->creature.facing)].y);
            create_scripted_sword_equip_sprite();
            update_phase_driven_motion_offset(actor, position, sprite);
        }
        break;

    case KEWNE_MOVE_BACKWARD:
        move_kewne_xy(position);
        if (++actor->action_timer >= 20) {
            next_kewne_action(actor);
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_TURN_AND_SET_DEFENSE:
        turn_kewne_forward(kewne);
        next_kewne_action(actor);
        beldo->creature.current_defense = 3;
        /* fallthrough */
    case KEWNE_HOVER_BEFORE_SLIDE:
    case KEWNE_HOVER_BEFORE_TURN:
    case KEWNE_HOVER_WITH_SWORD:
    case KEWNE_HOVER_AFTER_CLIMB:
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    /* Track the player throughout the delivery, even if the player moves. */
    case KEWNE_START_SWORD_DELIVERY:
        actor->action_timer = KEWNE_DELIVERY_TICKS;
        actor->action_id++;
        /* fallthrough */
    case KEWNE_CARRY_SWORD_TO_PLAYER:
        carry_sword_to_player(actor, position);
        if (--actor->action_timer <= 0) {
            s32 move_angle;
            u32 direction;

            next_kewne_action(actor);
            hand_sword_to_player();
            SELECT_VIEW_FRAMES(sprite, beldo_slow_bob_direction_frames, kewne->creature.facing);

            /* Offset the direction of travel by one step. Kewne keeps the same facing. */
            move_angle = (u16)kewne->creature.facing;
            angle = move_angle + ANGLE_STEP; /* BYTES: FACING_DIRECTION of the sum alone compiles to other code. */
            move_angle = angle;
            if ((s16)angle >= ANGLE_FULL_TURN) {
                move_angle = angle - ANGLE_FULL_TURN;
            }
            direction = FACING_DIRECTION((u16)move_angle);
            position->velocity_x.v = WORLD_UNITS(steps[direction].x);
            position->velocity_y.v = WORLD_UNITS(steps[direction].y);
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    case KEWNE_CLIMB_AND_TURN:
        move_kewne_xy(position);
        actor->height_offset.parts.high -= 2;
        if (++actor->action_timer >= 40) {
            next_kewne_action(actor);
            position->velocity_x.v = position->velocity_y.v = 0;
        }

        if (actor->action_timer == 10 || actor->action_timer == 20 || actor->action_timer == 30) {
            turn_angle = kewne->creature.facing;
            turn_angle -= ANGLE_STEP;
            if (turn_angle < 0) {
                turn_angle += ANGLE_FULL_TURN;
            }
            kewne->creature.facing = turn_angle;
            if (actor->action_timer == 30) {
                play_sound_if_enabled(KEWNE_CLIMB_SOUND);
            }
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;

    /* Unblock the central 3 by 3 square and fly to Beldo's position at takeoff. */
    case KEWNE_OPEN_CENTER:
        actor->action_timer = KEWNE_FLIGHT_TO_BELDO_TICKS;
        actor->action_id++;
        unblock_center(map, cells);
        set_flight_destination(position, beldo_pos);
        /* fallthrough */
    case KEWNE_FLY_TO_BELDO:
        fly_to_beldo(actor, position);
        if (--actor->action_timer <= 0) {
            next_kewne_action(actor);
        }
        break;

    case KEWNE_HOLD_FIRST_FRAME:
        pause_on_first_frame(sprite);
        break;

    case KEWNE_BOUNCE_AND_TURN:
        pause_on_first_frame(sprite);
        advance_kewne_bounce(actor, position, kewne);
        if (actor->action_timer == 25 || actor->action_timer == 30 ||
            actor->action_timer == 35 || actor->action_timer == 40) {
            turn_angle = kewne->creature.facing;
            turn_angle -= ANGLE_STEP;
            if (turn_angle < 0) {
                turn_angle += ANGLE_FULL_TURN;
            }
            kewne->creature.facing = turn_angle;
        }

        if (actor->action_timer >= 45) {
            actor->action_timer = 0;
            reset_kewne_hover(actor);
            actor->action_id++;
            position->z.w.i = kewne->creature.ground_height;
        }
        break;

    case KEWNE_TURN_FOR_LAUNCH: {
        s16 launch_tick = ++actor->action_timer;

        if (launch_tick == 5 || launch_tick == 10 || launch_tick == 15 || launch_tick == 20) {
            turn_angle = kewne->creature.facing;
            turn_angle -= ANGLE_STEP;
            if (turn_angle < 0) {
                turn_angle += ANGLE_FULL_TURN;
            }
            kewne->creature.facing = turn_angle;
        }

        if (actor->action_timer >= 24) {
            next_kewne_action(actor);
            resume_slow_bob(sprite, kewne);
            position->velocity_x.v = WORLD_UNITS(16) * steps[FACING_DIRECTION(kewne->creature.facing)].x;
            position->velocity_y.v = WORLD_UNITS(16) * steps[FACING_DIRECTION(kewne->creature.facing)].y;
            position->velocity_z.v = WORLD_UNITS(-16);
        }
        break;
    }

    case KEWNE_LONG_FLIGHT:
        if (fly_one_tick(actor, position) >= 40) {
            next_kewne_action(actor);
        }
        break;

    /* A short hop leads into alternating turns, a rise and a slowing spiral. */
    case KEWNE_START_HOP:
        position->velocity_x.v = WORLD_UNITS(8) * steps[FACING_DIRECTION(kewne->creature.facing)].x;
        position->velocity_y.v = WORLD_UNITS(8) * steps[FACING_DIRECTION(kewne->creature.facing)].y;
        position->velocity_z.v = WORLD_UNITS(-5);
        next_kewne_action(actor);
        break;

    case KEWNE_HOP:
        if (fly_one_tick(actor, position) >= 5) {
            next_kewne_action(actor);
            position->velocity_x.v = position->velocity_y.v = position->velocity_z.v = 0;
        }
        break;

    case KEWNE_TURN_SIDE_TO_SIDE:
        turn_side_to_side(actor, sprite, kewne);
        if (actor->action_timer >= 30) {
            next_kewne_action(actor);
            position->velocity_z.v = WORLD_UNITS(-8);
        }
        break;

    /* At the top, convert world Z to the ground-relative offset used for bobbing. */
    case KEWNE_RISE:
        position->z.v += position->velocity_z.v;
        if (++actor->action_timer >= 10) {
            next_kewne_action(actor);
            end_rise_in_hover(actor, position, sprite, kewne);
        }
        break;

    /* Turn every four ticks and slow down until the snap to the player. */
    case KEWNE_SPIRAL: {
        s32 speed;

        actor->action_timer++;
        if ((actor->action_timer & 3) == 3) {
            turn_angle = kewne->creature.facing;
            turn_angle -= ANGLE_STEP;
            if (turn_angle < 0) {
                turn_angle += ANGLE_FULL_TURN;
            }
            kewne->creature.facing = turn_angle;
        }

        speed = ((KEWNE_SPIRAL_DECAY_TICKS - actor->action_timer) * WORLD_UNITS(6)) /
                KEWNE_SPIRAL_DECAY_TICKS;
        position->velocity_x.v = speed * steps[FACING_DIRECTION(kewne->creature.facing)].x;
        angle = kewne->creature.facing; /* BYTES: The facing in place of angle compiles to other code. */
        position->velocity_y.v = speed * steps[FACING_DIRECTION(angle)].y;
        move_kewne_xy(position);
        if (actor->action_timer >= KEWNE_SPIRAL_TICKS) {
            next_kewne_action(actor);
            position->x.w.i = view_reference_entity.x.w.i;
            position->y.w.i = view_reference_entity.y.w.i;
        }
        update_phase_driven_motion_offset(actor, position, sprite);
        break;
    }

    case KEWNE_HOVER_OVER_PLAYER:
        hover_over_player(actor, position, sprite);
        break;

    /* Both routes wait for the floor to be clear of Hikewne eggs, then count 60 ticks. */
    case KEWNE_WAIT_FOR_EGG_REMOVAL:
        advance_if_no_hikewne_egg(actor);
        break;

    case KEWNE_TOWN_DELAY:
        tick_town_delay(actor);
        break;

    case KEWNE_REQUEST_TOWN:
        snapshot_party_and_request_town(actor);
        break;

    /* In this route Kewne also follows the player throughout both waits. */
    case KEWNE_HOVER_UNTIL_EGG_GONE:
        advance_if_no_hikewne_egg(actor);
        hover_over_player(actor, position, sprite);
        break;

    case KEWNE_HOVER_DURING_TOWN_DELAY:
        tick_town_delay(actor);
        hover_over_player(actor, position, sprite);
        break;

    case KEWNE_REQUEST_TOWN_AFTER_HOVER:
        snapshot_party_and_request_town(actor);
        break;

    case KEWNE_AFTER_TOWN_REQUEST:
    default:
        break;
    }

    /* Preserve the frame index across turns and choose mirroring for the new view. */
    if (beldo_script_node != NULL) {
        update_kewne_view(actor, sprite, kewne);
    }
}
