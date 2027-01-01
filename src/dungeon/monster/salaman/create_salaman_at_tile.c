#include "engine/node/allocation.h"
#include "sdk/memory.h"
#include "shared/actor_status_ids.h"
#include "engine/node/registration.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/object.h"

#include "shared/sprite_source.h"
#include "dungeon/actor/position.h"

#include "dungeon/actor.h"

#include "dungeon/item/find_active_rect_containing_point_api.h"
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon.h"

/* Create a hovering Salaman at the given tile and height with a sprite that follows its color and scale. Return the
 * actor or NULL. */
ActorRecord *spawn_salaman(u16 tile_x, u16 tile_y, s16 height) {
    ObjectNodeHeader *entity;
    ActorRecord *spawned_actor;
    SpriteFrameState *sprite;
    GameWork *camera;
    s32 direction;
    SpriteSourceEntry **frames;

    spawned_actor = NULL;
    entity = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (entity != NULL) {
        ObjectPosition *pos;
        ActorRecord *actor;

        spawned_actor = NODE_BODY(entity);
        entity->update_callback = update_salaman_motion_and_facing;
        spawned_actor->creature.species = MONSTER_SALAMAN;
        pos = entity->position;
        pos->z.w.i = height;
        actor = spawned_actor;
        sprite = entity->sprite;
        sprite->tile_x = tile_x;
        sprite->tile_y = tile_y;
        sprite->room_index = find_active_room_at_tile(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(pos, sprite->tile_x, sprite->tile_y);
        spawned_actor->creature.ground_height =
            sample_terrain_surface_height(pos->x.w.i, pos->y.w.i, pos->z.w.i - HEIGHT_STEP);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.word = COLOR_NEUTRAL_FT4;
        spawned_actor->action_data.frames = salam_tile_actor_frames;
        sprite->frameTable = salam_tile_actor_frames;
        camera = &g_game_work;
        direction = NEAREST_DIRECTION(camera->view.camera_rotation.parts.viewAngle + spawned_actor->creature.facing);
        frames = spawned_actor->action_data.frames;
        select_record_entry_and_value(sprite, frames[direction], 0);
        insert_node_before_primary_actor(entity);
        memcpy(spawned_actor->creature.name, salam_actor_name, sizeof(salam_actor_name));
        spawned_actor->creature.state_flags |= ACTOR_REFRESH_GROUND;
        spawned_actor->creature.movement_queue_state = 0;
        if (dir_sprite_flag[NEAREST_DIRECTION(camera->view.camera_rotation.parts.viewAngle +
                                              spawned_actor->creature.facing)] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_salaman_turn;
        actor->tail.scratch.salaman.cycles_left = 0x10;
        spawned_actor->creature.state_flags |= ACTOR_HOVERING;
        actor->height_offset.w.i = HOVER_HEIGHT;
        actor->tail.scratch.salaman.color.word = 0x404040;
        create_source_linked_fading_effect(entity, 0);
        register_node(entity, project_sprite_chain);
        set_or_clear_actor_status_slot(spawned_actor, STATUS_NO_TILE_OCCUPANCY, 0);
    }
    return spawned_actor;
}
