/* A lone actor can hop or fly near its starting X. The event sends two sprites toward decreasing X. */
#include "engine/graphics/sprite_animation.h"
#include "town/map/paired_actor_motion_g00645.h"
#include "shared/object_flags.h"
#include "town/map.h"

#include "shared/entity.h"
#include "town/map.h"
#include "town/scene/object.h"
#include "engine/script.h"
#include "shared/object_node.h"/* Updates randomized movement, animation, and landing states for a town actor. */
#include "town/person/position.h"
#include "town/scene/list_setup.h"

enum {
    TORI_ROLL_STAND = 0,
    TORI_ROLL_HOP = 1,
    TORI_ROLL_TAKE_OFF = 2,
    TORI_ROLL_UNREACHABLE_PAUSE = 4
};

/* TownObjectRecord.phase of the bird that update_randomized_actor_movement runs. */
enum ToriPhase {
    TORI_CHOOSE = 0, /* look for the ground and choose what to do next */
    TORI_STAND = 0x10, /* play the standing animation two or three times */
    TORI_HOP = 0x20, /* two or three hops to one side */
    TORI_TAKE_OFF = 0x30,
    TORI_CLIMB = 0x31,
    TORI_CLIMB_SLOWLY = 0x32, /* climb with half the sideways speed, then turn round */
    TORI_DESCEND = 0x33, /* eight ticks, to 16 units above the ground */
    TORI_LAND = 0x34,
    TORI_PAUSE = 0x40, /* never entered, see the choice */
    TORI_REMOVE = 0xFF, /* nothing sets it */
};

/* TownObjectRecord.tail.bird.sound_played tracks the current bird interaction. */
#define TORI_SOUND_PLAYED 1 /* Play the bird sound once and rearm it when the interaction ends */

void update_randomized_actor_movement(TownObjectRecord *actor, ObjectPosition *motion, SpriteFrameState *sprite,
                                      s32 unused_fourth) {
    s32 *sequence;
    s32 home_dx_or_ground_height;

    sequence = NULL;
    if ((is_runtime_script_or_map_change_pending() != 0) && (check_town_target_and_callback(actor) != 0)) {
        if (!(actor->tail.bird.sound_played & TORI_SOUND_PLAYED)) {
            SD_Call(AUDIO_TOWN_BIRD_INTERACTION);
            actor->tail.bird.sound_played |= TORI_SOUND_PLAYED;
        }
    } else {
        actor->tail.bird.sound_played &= ~TORI_SOUND_PLAYED;
    }

    switch (actor->phase) {
    case TORI_CHOOSE:
        motion->z.w.i = query_ground_height(motion);
        if (!(sprite->flags & SPRITE_ANIM_DONE)) {
            break;
        }
        switch (rand() % 4) {
        case TORI_ROLL_STAND:
            sequence = tori_standing_sprite_entries;
            actor->phase = TORI_STAND;
            actor->timer = (rand() % 2) + 2;
            break;

        case TORI_ROLL_HOP:
            actor->phase = TORI_HOP;
            sprite->flags |= SPRITE_ANIM_PAUSED;
            actor->timer = (rand() & 1) + 2;
            motion->velocity_z.v = WORLD_UNITS(-3);
            home_dx_or_ground_height = motion->x.v - actor->tail.bird.home_x;
            if (__builtin_abs(home_dx_or_ground_height) < WORLD_UNITS(32)) {
                motion->velocity_x.v = WORLD_UNITS(1);
                if (rand() & 1) {
                    motion->velocity_x.v = -motion->velocity_x.v;
                }
            } else {
                motion->velocity_x.v = home_dx_or_ground_height < 0 ? WORLD_UNITS(1) : WORLD_UNITS(-1);
            }
            if (motion->velocity_x.v > 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            break;

        case TORI_ROLL_TAKE_OFF:
            sequence = tori_takeoff_sprite_entries;
            actor->phase = TORI_TAKE_OFF;
            motion->velocity_x.v = (rand() & 0x1FF) << 8;
            home_dx_or_ground_height = motion->x.v - actor->tail.bird.home_x;
            if (__builtin_abs(home_dx_or_ground_height) < WORLD_UNITS(16)) {
                motion->velocity_x.v = (rand() & 1) ? motion->velocity_x.v : -motion->velocity_x.v;
            } else if (home_dx_or_ground_height > 0) {
                motion->velocity_x.v = -motion->velocity_x.v;
            }
            if (motion->velocity_x.v > 0) {
                sprite->flags |= SPRITE_FLIP_X;
            } else {
                sprite->flags &= ~SPRITE_FLIP_X;
            }
            motion->velocity_z.v = WORLD_UNITS(-2);
            break;

        /* BUG: the choice is a remainder of 4, so it is never 4: this arm and TORI_PAUSE are never used, and a
         * choice of 3 does nothing. */
        case TORI_ROLL_UNREACHABLE_PAUSE:
            actor->phase = TORI_PAUSE;
            actor->timer = 20;
            sprite->flags |= SPRITE_ANIM_PAUSED;
        }
        break;

    case TORI_STAND:
        if (sprite->flags & SPRITE_ANIM_DONE) {
            actor->timer--;
            if (actor->timer <= 0) {
                actor->phase = TORI_CHOOSE;
            }
            sequence = tori_standing_sprite_entries;
        }
        break;

    case TORI_HOP:
        motion->x.v += motion->velocity_x.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v += WORLD_UNITS(1);
        home_dx_or_ground_height = query_ground_height(motion);
        if (home_dx_or_ground_height < motion->z.w.i) {
            motion->z.w.i = home_dx_or_ground_height;
            actor->timer--;
            if (actor->timer <= 0) {
                motion->velocity_x.v = motion->velocity_z.v = 0;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                actor->phase = TORI_CHOOSE;
            } else {
                motion->velocity_z.v = WORLD_UNITS(-3);
            }
        }
        break;

    case TORI_TAKE_OFF:
        motion->x.v += motion->velocity_x.v;
        motion->z.v += motion->velocity_z.v;
        motion->velocity_z.v -= WORLD_UNITS(1) / 4;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sequence = tori_climb_sprite_entries;
            actor->phase = TORI_CLIMB;
            actor->timer = 3;
        }
        break;

    case TORI_CLIMB:
        motion->x.v += motion->velocity_x.v;
        motion->z.v += motion->velocity_z.v;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            actor->timer--;
            if (actor->timer <= 0) {
                sequence = tori_climb_sprite_entries;
                motion->velocity_z.v = WORLD_UNITS(-1);
                motion->velocity_x.v >>= 1;
                actor->phase = TORI_CLIMB_SLOWLY;
                actor->timer = (rand() & 3) + 3;
            }
        }
        break;

    case TORI_CLIMB_SLOWLY: {
        s32 descent_reference_z;
        s32 floor_fixed;
        s16 floor;

        motion->x.v += motion->velocity_x.v;
        motion->z.v += motion->velocity_z.v;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            actor->timer--;
            if (actor->timer <= 0) {
                actor->timer = 8;
                motion->velocity_x.v = -motion->velocity_x.v;
                if (motion->velocity_x.v > 0) {
                    sprite->flags |= SPRITE_FLIP_X;
                } else {
                    sprite->flags &= ~SPRITE_FLIP_X;
                }
                floor = query_ground_height(motion);
                floor_fixed = floor << 16;
                descent_reference_z = motion->z.v + WORLD_UNITS(16);
                motion->velocity_z.v =
                    (floor_fixed - descent_reference_z) /
                    actor->timer;
                sequence = tori_downward_sprite_entries;
                actor->phase = TORI_DESCEND;
            }
        }
        break;
    }

    case TORI_DESCEND:
        motion->x.v += motion->velocity_x.v;
        motion->z.v += motion->velocity_z.v;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sequence = tori_downward_sprite_entries;
        }
        actor->timer--;
        if (actor->timer <= 0) {
            sequence = tori_land_sprite_entries;
            motion->velocity_x.v = motion->velocity_z.v = 0;
            actor->phase = TORI_LAND;
        }
        break;

    case TORI_LAND:
        motion->x.v += motion->velocity_x.v;
        motion->z.w.i += (query_ground_height(motion) - motion->z.w.i) >> 1;
        if (sprite->flags & SPRITE_ANIM_DONE) {
            sequence = tori_standing_sprite_entries;
            actor->phase = TORI_CHOOSE;
        }
        break;

    case TORI_PAUSE:
        actor->timer--;
        if (actor->timer <= 0) {
            actor->phase = TORI_CHOOSE;
            sprite->flags &= ~SPRITE_ANIM_PAUSED;
        }
        break;

    case TORI_REMOVE:
        unlink_scene_list_node(&actor->collider.head);
        unlink_node_if_registered(actor);
        NODE_MARK_REMOVE(actor);
    }

    advance_sprite_animation_and_textures(sprite);
    if (sequence != NULL) {
        select_record_entry_and_value((sprite), (sequence), 0);
    }
}

/* Sets up a bird by its item slot: slots 0 and 1 start by choosing a move; only slot 0 gets a collider and an
 * interaction script. */
void init_wandering_tori(TownObjectRecord *object, ObjectPosition *position, SpriteFrameState *sprite) {
    NODE_HEADER(object)->update_callback = update_randomized_actor_movement;
    object->state_callback = NULL;
    register_node(NODE_HEADER(object), project_sprite_chain);

    object->tail.bird.home_x = position->x.v;
    object->tail.bird.home_y = position->y.v;

    switch (object->item_slot) {
    default:
        return;

    case 0:
        init_scene_node_mode_1(&object->collider.head, position, town_map_actor_bounds);
        select_record_entry_and_value((sprite), (tori_standing_sprite_entries), 0);
        object->phase = TORI_CHOOSE;
        object->creation_argument.script = paired_actor_interaction_script_pointer;
        return;

    case 1:
        select_record_entry_and_value((sprite), (tori_standing_sprite_entries), 0);
        object->phase = TORI_CHOOSE;
        break;
    }
}

/* EventToriInBody.state controls the two birds together. */
enum ToriPairState {
    TORI_PAIR_FLY = 0, /* Vary both velocities until both birds cross the stop line, then halt their X motion */
    TORI_PAIR_REMOVE = 1, /* Mark the pair controller for removal on the next update */
};

/* Changes the two birds' motion at random; once both are over 320 units below the pair's x, stops their x motion and
 * removes the pair node on the next update. */
void update_tori_pair_motion(EventToriInBody *pair) {
    s32 state;
    s32 x_gap_or_velocity_roll;
    s32 stop_x;
    s32 speed_limit;
    s32 speed_bias;
    s32 member_index;
    s32 x_gap;
    s32 x_speed;
    u16 tick;
    ObjectPosition *second_vertical_motion;
    ObjectPosition *second_motion;
    ObjectPosition *first_motion;
    ObjectPosition *x_motion;
    ObjectPosition *y_motion;
    ObjectPosition *member_motion;

    state = pair->state;
    tick = (pair->ticks + 1) & 7;
    pair->ticks = tick;
    switch (state) {
    case TORI_PAIR_FLY:
        if (tick == 0) {

            x_gap = pair->child_positions[0]->x.v;
            x_gap -= pair->child_positions[1]->x.v;
            x_gap = abs(x_gap);

            x_gap_or_velocity_roll = x_gap + (-0x200000);
            if (x_gap_or_velocity_roll > 0x200000U) {
                member_index = 1;
                speed_limit = 0x7FFFF;
                speed_bias = -0x80000;
                while (member_index >= 0) {
                    x_gap_or_velocity_roll = rand();
                    member_motion = pair->child_positions[member_index];
                    x_speed = (x_gap_or_velocity_roll & 0x1FF) << 8;
                    if (member_motion->velocity_x.v > speed_limit) {
                        x_speed = 0 - x_speed;
                    }
                    member_motion->velocity_x.v = x_speed;
                    x_motion = pair->child_positions[member_index];
                    member_index -= 1;
                    x_motion->velocity_x.v += speed_bias;
                }
            }
            member_index = 1;
            while (member_index >= 0) {
                x_gap_or_velocity_roll = rand();
                y_motion = pair->child_positions[member_index];
                member_index -= 1;
                y_motion->velocity_y.v = (((x_gap_or_velocity_roll & 0x1FF) - 0x100) << 9);
            }
            pair->child_positions[0]->velocity_z.v = (((rand() & 0x1FF) - 0x100) << 8);
            pair->child_positions[1]->velocity_z.v = ((rand() & 0x1FF) << 7);
            second_vertical_motion = pair->child_positions[1];
            if (pair->child_positions[0]->z.v < second_vertical_motion->z.v) {
                second_vertical_motion->velocity_z.v = (0 - second_vertical_motion->velocity_z.v);
            }
        }
        first_motion = pair->child_positions[0];
        stop_x = pair->position.x.v + 0xFEC00000;
        if (first_motion->x.v < stop_x) {
            second_motion = pair->child_positions[1];
            if (second_motion->x.v < stop_x) {
                second_motion->velocity_x.v = 0;
                first_motion->velocity_x.v = 0;
                pair->state += 1;
            }
        }
        break;
    case TORI_PAIR_REMOVE:
        NODE_MARK_REMOVE(pair);
        break;
    }
}

/* Animate and move the tori child sprite, pick its frames by vertical direction every eighth update, and mark it for
 * removal once its X velocity is zero. */
void update_tori_child_sprite(EventToriChildBody *actor, ObjectPosition *position, SpriteFrameState *sprite) {
    u16 tick;

    advance_sprite_animation_and_textures(sprite);
    position->x.v += position->velocity_x.v;
    position->y.v += position->velocity_y.v;
    position->z.v += position->velocity_z.v;

    tick = (actor->ticks + 1) & 7;
    actor->ticks = tick;
    if (tick == 0) {
        if (position->velocity_z.v < 0) {
            select_record_entry_and_value(sprite, (tori_climb_sprite_entries), 0);
        } else {
            select_record_entry_and_value(sprite, (tori_downward_sprite_entries), 0);
        }
    }
    if (position->velocity_x.v == 0) {
        NODE_MARK_REMOVE(actor);
    }
}

/* event_tori_in: Creates a parent object and two linked render objects offset from the supplied position. */
s32 event_tori_in(MotionSource *source) {
    MotionSource *source_data;
    s32 child_index;
    s32 x_step;
    SpriteFrameState *render_state;
    ObjectPosition *transform;
    ObjectNodeHeader *object;
    EventToriChildBody *child_body;
    EventToriInBody *pair_body;
    ObjectPosition **child_slot;
    void (*child_handler)(EventToriChildBody *, ObjectPosition *, SpriteFrameState *);

    source_data = source;
    child_slot = NULL;
    pair_body = NULL;
    object = alloc_list_node(NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
    if (object != NULL) {
        pair_body = NODE_BODY(object);
        child_slot = pair_body->child_positions;
        object->update_callback = update_tori_pair_motion;
        pair_body->position = source_data->position;
        pair_body->motion = source_data->motion;
    }
    child_index = 1;
    child_handler = update_tori_child_sprite;
    x_step = 0x300000;
    do {
        object = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
        if (object != NULL) {
            s32 motion_base = 0;
            s32 color;
            u16 source_x_hi;
            u16 source_y_hi;
            s32 x_offset;
            s32 y_offset;
            s32 z_offset;

            register_node(object, project_sprite_chain);
            motion_base = -0x78000;
            color = 0x800000;
            transform = object->position;
            color |= COLOR_NEUTRAL_RED_GREEN;
            object->update_callback = child_handler;
            /* BUG: Nothing asks here whether the pair above was allocated. If that failed and this child's allocation
             * succeeds, retail stores through the null pair pointer; the low 64 KB is mapped on the console, so the
             * store does not fault. */
            child_slot[child_index] = transform;
            render_state = object->sprite;
            source_x_hi = source_data->position.x.w.i;
            child_body = NODE_BODY(object);
            child_body->origin_x = source_x_hi;
            source_y_hi = source_data->position.y.w.i;
            child_body->origin_y = source_y_hi;
            child_body->origin_z = source_data->position.z.w.i;
            x_offset = x_step + 0x01400000;
            transform->x.v = source_data->position.x.v + x_offset;
            y_offset = child_index << 21;
            transform->y.v = source_data->position.y.v + y_offset;
            z_offset = (child_index << 19) + (-0x800000);
            transform->z.v = source_data->position.z.v + z_offset;
            transform->velocity_x.v = (motion_base - (child_index << 16));
            render_state->scale_x = render_state->scale_y = ONE;
            render_state->color.word = color;
            select_record_entry_and_value(render_state, tori_downward_sprite_entries, 0);
        }
        x_step += -0x300000;
        child_index -= 1;
    } while (child_index >= 0);
    return 0;
}
