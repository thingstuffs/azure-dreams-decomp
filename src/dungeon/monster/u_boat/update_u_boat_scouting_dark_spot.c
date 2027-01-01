#include "common.h"
#include "shared/object_flags.h"
#include "dungeon/monster/u_boat.h"
#include "shared/object_node.h"
#include "shared/direction.h"

/* Rotate the spot at U-Boat's position. On a normal finish, fade it out at the end of the route, then fade it in
 * and out at the return point. An offscreen stop skips the departure fade. */
void update_u_boat_scouting_dark_spot(UBoatDarkSpotBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    ActorRecord *owner_data;
    ObjectPosition *source_position;
    s16 depth_bias;
    u16 angle;
    u16 next_phase;
    u16 reset_ticks;
    u16 ticks_6;
    s16 duration_5;
    s32 intensity;
    u16 ticks_5;
    s16 duration_4;
    s32 intensity_4;
    u16 ticks_4;
    s16 duration_3;
    s32 intensity_3;
    u16 ticks_3;
    s16 duration_2;
    s32 intensity_2;
    s16 ticks_2;

    owner_data = effect->owner;
    source_position = effect->owner_position;
    depth_bias = NODE_HEADER(owner_data)->sprite->depth_bias;

    angle = sprite->angle_z + 400;
    sprite->angle_z = angle;
    sprite->depth_bias = depth_bias;
    if (angle > ANGLE_FULL_TURN) {
        sprite->angle_z = angle - ANGLE_FULL_TURN;
    }

    switch (effect->phase) {

    case U_BOAT_SCOUT_SPOT_APPEAR:
        ticks_6 = effect->ticks;
        duration_5 = effect->duration;

        ticks_6++;
        intensity = ((ticks_6 << 16) >> 9) / duration_5;
        effect->ticks = ticks_6;
        sprite->color.c.r = intensity;
        sprite->color.c.g = intensity;
        sprite->color.c.b = intensity;
        if (effect->ticks < 5) {
            break;
        }
        effect->phase++;
        break;

    case U_BOAT_SCOUT_SPOT_STAY:
        if (owner_data->action_phase >= U_BOAT_SCOUTING_RETURN) {
            effect->ticks = 0;
            effect->duration = 20;
            effect->phase++;
        }
        if (owner_data->tail.scratch.u_boat.phase != U_BOAT_WALL_FINISH) {
            break;
        }
        if (owner_data->tail.scratch.u_boat.step != U_BOAT_FINISH_HIDE) {
            break;
        }
        effect->phase = U_BOAT_SCOUT_SPOT_LEAVE;
        effect->duration = 20;
        effect->ticks = 20;
        break;

    case U_BOAT_SCOUT_SPOT_RETURN:
        ticks_5 = effect->ticks;
        duration_4 = effect->duration;

        ticks_5++;
        intensity_4 = ((ticks_5 << 16) >> 9) / duration_4;
        effect->ticks = ticks_5;
        sprite->color.c.r = intensity_4;
        sprite->color.c.g = intensity_4;
        sprite->color.c.b = intensity_4;
        if (effect->ticks < effect->duration) {
            break;
        }
        next_phase = effect->phase;
        reset_ticks = 20;
        effect->duration = reset_ticks;
        effect->ticks = reset_ticks;
        next_phase++;
        effect->phase = next_phase;
        break;

    case U_BOAT_SCOUT_SPOT_FADE:
        ticks_4 = effect->ticks;
        duration_3 = effect->duration;

        ticks_4--;
        intensity_3 = ((ticks_4 << 16) >> 9) / duration_3;
        effect->ticks = ticks_4;
        sprite->color.c.r = intensity_3;
        sprite->color.c.g = intensity_3;
        sprite->color.c.b = intensity_3;
        if (effect->ticks > 0) {
            break;
        }
        NODE_MARK_REMOVE(effect);
        break;

    case U_BOAT_SCOUT_SPOT_LEAVE:
        ticks_3 = effect->ticks;
        duration_2 = effect->duration;

        ticks_3--;
        intensity_2 = ((ticks_3 << 16) >> 9) / duration_2;
        effect->ticks = ticks_3;
        sprite->color.c.r = intensity_2;
        sprite->color.c.g = intensity_2;
        sprite->color.c.b = intensity_2;
        if (effect->ticks > 0) {
            break;
        }
        reset_ticks = 20;

        effect->ticks = reset_ticks;
        effect->phase++;
        break;

    case U_BOAT_SCOUT_SPOT_WAIT:
        ticks_2 = effect->ticks--;
        if (ticks_2 > 0) {
            break;
        }
        effect->phase = U_BOAT_SCOUT_SPOT_RETURN;
        effect->ticks = 0;
        effect->duration = 20;

    /* fallthrough */
    default:
        break;
    }
    position->x.v = source_position->x.v;
    position->y.v = source_position->y.v;
    position->z.v = source_position->z.v;
}
