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

/* Creates an entity at the given tile and height and initializes its sprite state. */
void *create_player_tile_actor_at_coordinates(u16 tile_x, u16 tile_z, s16 height) {
    u8 saved_tile_x = tile_x;
    u8 saved_tile_z = tile_z;
    ObjectNodeHeader *entity;
    ActorRecord *state;
    SpriteFrameState *sprite;
    GameWork *camera;
    /* BYTES: Reusing one pointer local for entity->position and state preserves allocation. */
    void *state_tail;
    s32 direction;
    SpriteSourceEntry **frames;
    s32 tint;
    s32 tint_arg;

    state = 0;
    entity = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (entity != 0) {
        ObjectPosition *pos;
        ActorRecord *tail;

        state = NODE_BODY(entity);
        entity->update_callback = update_actor_facing_and_lifecycle;
        state->species = MONSTER_SALAMAN;
        state_tail = entity->position;
        pos = state_tail;
        pos->z.w.i = height;
        sprite = entity->sprite;
        sprite->tile_x = saved_tile_x;
        sprite->tile_y = saved_tile_z;
        sprite->room_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
        set_record_integer_tile_center(pos, sprite->tile_x, sprite->tile_y);
        state->ground_height =
            sample_terrain_surface_height(pos->x.w.i, pos->y.w.i, pos->z.w.i - 0x20);
        sprite->scale_x = sprite->scale_y = ONE;
        sprite->color.word = 0x2c808080;
        state->action_data.address = salam_tile_actor_frames;
        sprite->frameTable = salam_tile_actor_frames;
        camera = &g_game_work;
        direction = ((camera->view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9) & 7;
        frames = state->action_data.address;
        select_record_entry_and_value(sprite, frames[direction], 0);
        insert_node_before_primary_actor(entity);
        memcpy(state->name, salam_actor_name, sizeof(salam_actor_name));
        state->flags1C |= ACTOR_REFRESH_GROUND;
        state->movement_queue_state = 0;
        state_tail = state;
        if (dir_sprite_flag[((camera->view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9) & 7] != 0) {
            sprite->flags |= SPRITE_FLIP_X;
        } else {
            sprite->flags &= ~SPRITE_FLIP_X;
        }
        tint = 0x404040;
        tint_arg = 0;
        tail = state_tail;
        tail->action_id = ACTOR_STATE_NONE;
        tail->route_room = -1;
        tail->action_callback.handler = dispatch_actor_behavior_state;
        tail->tail.scratch.common.unk_B4.halves.high = 0x10;
        state->flags1C |= ACTOR_HOVERING;
        tail->height_offset.parts.high = HOVER_HEIGHT;
        tail->tail.scratch.common.unk_AC.value = tint;
        create_source_linked_fading_effect(entity, tint_arg);
        register_node(entity, project_sprite_chain);
        set_or_clear_actor_status_slot(state, STATUS_NO_TILE_OCCUPANCY, 0);
    }
    return state;
}
