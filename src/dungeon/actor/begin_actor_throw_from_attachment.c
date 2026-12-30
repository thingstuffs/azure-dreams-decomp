#include "dungeon/actor/attachment_frames.h"
#include "engine/texture/sprite_part_list.h"
#include "common.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/entity.h"
#include "dungeon/player/object.h"
#include "engine/scene.h"
#include "dungeon/actor.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/state_ids.h"
#include "dungeon/level/movement_limits.h"
#include "shared/direction.h"

/* Initialize movement from the source object, set vertical speed, and advance the tile. */
void begin_actor_throw_from_attachment(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                       ActorRecord *actor) {
    SVECTOR height_adjustment;
    SpriteFrameState *source_object;
    ActorRecord *thrower;
    SpriteBundle **resource;
    DropFrameSelection *selection;
    AnimationFrameEntry *resource_entry;
    u32 direction;
    s16 travel_steps;
    s32 target_height;
    s16 travel_duration;
    u16 initial_direction;

    body->action_id = ACTOR_STATE_THROWN;
    body->action_phase = 0;
    body->action_callback.handler = NULL;
    initial_direction = actor->creature.target->creature.facing;
    actor->creature.state_flags &= ~ACTOR_LIFTED;
    actor->creature.movement_facing = initial_direction;
    body->action_timer = 2;

    thrower = actor->creature.target;
    source_object = NODE_HEADER(thrower)->sprite;
    resource = source_object->animation_resource;
    selection = source_object->frameTable;
    resource_entry = (*resource)->parts.list.groups[selection->group_index].entries;
    if (get_sprite_attachment_offset(resource_entry->source.commands, source_object, &height_adjustment, 0) == NULL) {
        height_adjustment.vz = -96;
    }

    thrower = actor->creature.target;
    position->z.w.i = NODE_HEADER(thrower)->position->z.w.i + height_adjustment.vz;
    sprite->tile_x = source_object->tile_x;
    sprite->tile_y = source_object->tile_y;
    set_record_integer_tile_center(position, sprite->tile_x, sprite->tile_y);

    travel_steps = actor->creature.action_param;
    if (travel_steps != 0) {
        direction = FACING_DIRECTION(actor->creature.movement_facing);
        target_height = sample_terrain_surface_height(
            tile_center(sprite->tile_x + dir_step_x[direction] * travel_steps),
            tile_center(sprite->tile_y + dir_step_y[direction] * travel_steps), position->z.w.i);
        travel_duration = actor->creature.action_param + 2;
        actor->creature.action_param = travel_duration;
        if (target_height < TERRAIN_NO_FLOOR) {
            position->velocity_z.v = -((position->z.w.i - target_height) << 15) / travel_duration;
        } else {
            position->velocity_z.v =
                -((position->z.w.i - actor->creature.target->creature.ground_height) << 15) / travel_duration;
        }
        actor->creature.action_param -= 2;
    }

    sprite->tile_x += dir_step_x[FACING_DIRECTION(actor->creature.movement_facing)];
    sprite->tile_y += dir_step_y[FACING_DIRECTION(actor->creature.movement_facing)];
}
