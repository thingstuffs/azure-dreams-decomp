#include "dungeon/level/floor_flags.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_floor.h"
#include "dungeon/effect/screen.h"
#include "dungeon/level.h"
#include "dungeon/effect/shade.h"
#include "dungeon/monster/u_boat.h"
#include "dungeon/system.h"
#include "dungeon/data.h"
#include "shared/direction.h"

enum {
    U_BOAT_FOLLOW_PROBE = 0,
    U_BOAT_FOLLOW_TURN_AWAY = 1,
    U_BOAT_FOLLOW_ADVANCE = 2,
    U_BOAT_FOLLOW_TURN_INTO_OPENING = 3
};
enum { U_BOAT_HISTORY_COUNT = 6 };

static __inline__ void reveal_u_boat_map(ActorRecord *body, SpriteFrameState *sprite, ActorRecord *actor)
{
    actor->creature.facing &= ~(ANGLE_QUARTER_TURN - 1);
    body->action_phase++;
    sprite->flags |= SPRITE_HIDDEN;
    body->height_offset.parts.high = 0;
    body->tail.scratch.u_boat.step = 0;
    body->action_timer = 0;
    body->action_work.parts.high = 0;
    pack_and_submit_cell_height_levels();
    dungeon_floor_flags |= FLOOR_MAP_VIEW_HOLD;
    play_sound_if_enabled(0x80F);
}

static __inline__ void advance_u_boat_facing(ActorRecord *actor)
{
    actor->creature.facing += ANGLE_STEP;
    if (actor->creature.facing >= ANGLE_FULL_TURN) {
        actor->creature.facing = 0;
    }
}

/* Moves the scouting U-Boat to a wall and then along the walls. The trip ends when a position repeats, after 300
 * ticks or off screen; then the floor map is shown, as use_item_to_reveal_floor_map does. */
void update_u_boat_wall_following(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor)
{
    UBoatDarkSpotBody *spot;
    s32 direction = FACING_DIRECTION(actor->creature.facing);
    u16 saved_facing;
    s16 history_x;
    ObjectNodeHeader *spot_node;
    s32 i;

    if (body->tail.scratch.u_boat.phase == U_BOAT_WALL_SEARCH) {
        switch (body->tail.scratch.u_boat.step) {
        case 0:
            switch (body->tail.scratch.u_boat.substep) {
            case 0:
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    body->tail.scratch.u_boat.phase = U_BOAT_WALL_STOP;
                    break;
                }
                if (body->tail.scratch.u_boat.mode >= 7) {
                    if (!(actor->creature.facing & (ANGLE_QUARTER_TURN - 1))) {
                        body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_TURN_AWAY;
                        body->tail.scratch.u_boat.substep = 0;
                        body->action_timer = 0;
                        break;
                    }
                } else if (!(actor->creature.facing & (ANGLE_QUARTER_TURN - 1)) && check_forward_collision_and_height(position, actor) != 0) {
                    body->action_timer = 30;
                    body->tail.scratch.u_boat.step = body->tail.scratch.u_boat.substep = 0;
                    body->tail.scratch.u_boat.phase++;
                    if (body->tail.scratch.u_boat.effect != NULL) {
                        spot = NODE_BODY(body->tail.scratch.u_boat.effect);
                        spot->history[0].x = position->x.w.i;
                        spot->history[0].y = position->y.w.i;
                        spot->history[1].x = spot->history[1].y = 0;
                    }
                    break;
                }
                body->tail.scratch.u_boat.substep = 2;
                break;
            case 1:
                if (body->action_timer-- <= 0) {
                    body->tail.scratch.u_boat.substep = 0;
                }
                break;
            case 2:
                advance_u_boat_facing(actor);
                body->tail.scratch.u_boat.substep = 1;
                body->action_timer = 1;
                body->tail.scratch.u_boat.mode++;
                break;
            }
            break;
        case 1:
            switch (body->tail.scratch.u_boat.substep) {
            case 0:
                if (sprite->flags & SPRITE_OFFSCREEN) {
                    body->tail.scratch.u_boat.phase = U_BOAT_WALL_STOP;
                    break;
                }
                if (check_forward_collision_and_height(position, actor) != 0) {
                    body->action_timer = 30;
                    body->tail.scratch.u_boat.step = body->tail.scratch.u_boat.substep = 0;
                    body->tail.scratch.u_boat.phase++;
                    break;
                }
                body->action_timer = 3;
                body->tail.scratch.u_boat.substep++;
                /* fallthrough */
            case 1:
                if (body->action_timer-- <= 0) {
                    body->tail.scratch.u_boat.substep = 0;
                }
                position->x.w.i += actor_direction_step_pairs[direction].x * 16;
                position->y.w.i += actor_direction_step_pairs[direction].y * 16;
                break;
            }
            break;
        }
    }
    if (body->tail.scratch.u_boat.phase == U_BOAT_WALL_FOLLOW) {
        if (sprite->flags & SPRITE_OFFSCREEN) {
            body->tail.scratch.u_boat.phase = U_BOAT_WALL_STOP;
        } else {
            if (body->tail.scratch.u_boat.ticks++ >= 300) {
                body->tail.scratch.u_boat.phase = U_BOAT_WALL_FINISH;
                body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_PROBE;
                goto finish;
            }
            if (body->tail.scratch.u_boat.effect != NULL) {
                spot = NODE_BODY(body->tail.scratch.u_boat.effect);
                if ((spot->history[1].x != 0 || spot->history[1].y != 0) && spot->history[0].x == position->x.w.i &&
                    spot->history[0].y == position->y.w.i) {
                    body->tail.scratch.u_boat.phase = U_BOAT_WALL_FINISH;
                    body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_PROBE;
                    goto finish;
                }
                if (body->tail.scratch.u_boat.effect != NULL) {
                    spot_node = body->tail.scratch.u_boat.effect;
                    spot = NODE_BODY(spot_node);
                    history_x = spot->history[1].x;
                    if (history_x != 0 || spot->history[1].y != 0) {
                        for (i = 2; i < U_BOAT_HISTORY_COUNT; i++) {
                            if (history_x == spot->history[i].x && spot->history[1].y == spot->history[i].y) {
                                body->tail.scratch.u_boat.phase = U_BOAT_WALL_FINISH;
                                body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_PROBE;
                                goto finish;
                            }
                        }
                    }
                }
            }
            switch (body->tail.scratch.u_boat.step) {
            case U_BOAT_FOLLOW_PROBE:
state1_call:
                if (check_forward_collision_and_height(position, actor) == 0) {
                    body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_ADVANCE;
                    body->tail.scratch.u_boat.substep = 0;
                    goto state1_case2;
                }
                body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_TURN_AWAY;
                body->tail.scratch.u_boat.substep = 0;
                /* fallthrough */
            case U_BOAT_FOLLOW_TURN_AWAY:
                switch (body->tail.scratch.u_boat.substep) {
                case 0:
                    advance_u_boat_facing(actor);
                    body->action_timer = 0;
                    body->tail.scratch.u_boat.substep++;
                    break;
                case 1:
                    if (body->action_timer-- > 0) {
                        break;
                    }
                    if (actor->creature.facing & (ANGLE_QUARTER_TURN - 1)) {
                        body->tail.scratch.u_boat.substep = 0;
                        advance_u_boat_facing(actor);
                        body->action_timer = 0;
                        body->tail.scratch.u_boat.substep++;
                        break;
                    }
                    body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_PROBE;
                    body->tail.scratch.u_boat.substep = 0;
                    goto state1_call;
                }
                break;
            case U_BOAT_FOLLOW_ADVANCE:
state1_case2:
                switch (body->tail.scratch.u_boat.substep) {
                case 0:
                    body->tail.scratch.u_boat.substep++;
                    body->action_timer = 3;
                /* fallthrough */
                case 1:
                {
                    position->x.w.i += actor_direction_step_pairs[direction].x * 16;
                    position->y.w.i += actor_direction_step_pairs[direction].y * 16;
                    if (body->action_timer-- > 0) {
                        break;
                    }
                    if (body->tail.scratch.u_boat.effect != NULL) {
                        spot_node = body->tail.scratch.u_boat.effect;
                        spot = NODE_BODY(spot_node);
                        for (i = 5; i >= 2; i--) {
                            spot->history[i].x = spot->history[i - 1].x;
                            spot->history[i].y = spot->history[i - 1].y;
                        }
                        spot->history[1].x = position->x.w.i;
                        spot->history[1].y = position->y.w.i;
                    }
                    saved_facing = actor->creature.facing;
                    actor->creature.facing -= ANGLE_QUARTER_TURN;
                    if (actor->creature.facing < 0) {
                        actor->creature.facing = saved_facing + 3 * ANGLE_QUARTER_TURN;
                    }
                    if (check_forward_collision_and_height(position, actor) != 0) {
                        body->tail.scratch.u_boat.substep = 0;
                        body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_PROBE;
                        actor->creature.facing = saved_facing;
                        break;
                    }
                    body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_TURN_INTO_OPENING;
                    body->tail.scratch.u_boat.substep = 0;
                    actor->creature.facing = saved_facing;
                    break;
                }
                }
                break;
            case U_BOAT_FOLLOW_TURN_INTO_OPENING:
                switch (body->tail.scratch.u_boat.substep) {
                case 0:
state1_minus_angle:
                    actor->creature.facing -= ANGLE_STEP;
                    if (actor->creature.facing < 0) {
                        actor->creature.facing += ANGLE_FULL_TURN;
                    }
                    body->action_timer = 0;
                    body->tail.scratch.u_boat.substep++;
                    break;
                case 1:
                    if (body->action_timer-- > 0) {
                        break;
                    }
                    if (actor->creature.facing & (ANGLE_QUARTER_TURN - 1)) {
                        body->tail.scratch.u_boat.substep = 0;
                        goto state1_minus_angle;
                    }
                    body->tail.scratch.u_boat.step = U_BOAT_FOLLOW_ADVANCE;
                    body->tail.scratch.u_boat.substep = 0;
                    goto state1_case2;
                }
                break;
            }
        }
    }
    if (body->tail.scratch.u_boat.phase == U_BOAT_WALL_STOP) {
        reveal_u_boat_map(body, sprite, actor);
    }
finish:
    if (body->tail.scratch.u_boat.phase == U_BOAT_WALL_FINISH) {
        switch (body->tail.scratch.u_boat.step) {
        case 0:
            body->action_timer = 10;
            body->tail.scratch.u_boat.step++;
            /* fallthrough */
        case 1:
            if (body->action_timer-- > 0) {
                break;
            }
            body->tail.scratch.u_boat.step++;
            break;
        case 2:
            sprite->flags |= SPRITE_HIDDEN;
            body->action_timer = 20;
            body->tail.scratch.u_boat.step++;
            break;
        case 3:
            if (body->action_timer-- > 0) {
                break;
            }
            body->action_timer = 20;
            body->tail.scratch.u_boat.step++;
            break;
        case 4:
            if (body->action_timer-- > 0) {
                break;
            }
            reveal_u_boat_map(body, sprite, actor);
        }
    }
    actor->creature.ground_height = sample_terrain_surface_height(position->x.w.i, position->y.w.i,
                                                          position->z.w.i - HEIGHT_STEP);
}
