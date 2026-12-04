#include "engine/node/allocation.h"
#include "shared/actor_status_ids.h"
#include "engine/node/registration.h"
#include "dungeon/actor/motion.h"
#include "shared/actor_status_flags.h"
#include "dungeon/actor/status.h"
#include "dungeon/level.h"

struct ObjectNodeHeader;
#include "common.h"
#include "shared/sprite_frame_state.h"
#include "shared/dir_step.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "dungeon/actor/effect.h"
#include "dungeon/player/object.h"

extern s32 salam_tile_actor_frames[];

extern u8 actor_motion_resume_address;

typedef struct {
    s32 f0;
    s32 f4;
    s16 f8;
    s8 fA;
} D80089430_t;
extern D80089430_t salam_actor_name;
/* Eleven copied bytes; the source and destination are word aligned. */
typedef struct { u8 bytes[11]; } ResultCopy __attribute__((aligned(4)));


#include "dungeon/item/find_active_rect_containing_point_api.h"
extern void select_record_entry_and_value(void *a0, s32 a1, s32 a2);

/* Creates an entity at the given tile and height and initializes its sprite state. */
void *create_player_tile_actor_at_coordinates(u16 tile_x, u16 tile_z, u16 height) {
    u8 saved_tile_x = tile_x;
    u8 saved_tile_z = tile_z;
    ObjectNodeHeader *entity;
    ActorRecord *state;
    SpriteFrameState *sprite;
    GameWork *camera;
    /* BYTES: Reusing one pointer local for entity->position and state preserves allocation. */
    void *state_tail;
    s32 direction_entry;
    D80089430_t *result_base;
    ObjectNodeHeader *result_word4;
    s32 tint;
    register s32 tint_arg;

    state = 0;
    entity = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (entity != 0) {
        state = NODE_BODY(entity);
        entity->update_callback = update_actor_facing_and_lifecycle;
        state->species = 0x2f;
        state_tail = entity->position;
        {
            ObjectPosition *pos = state_tail;
            pos->z.w.i = height;
            sprite = entity->sprite;
            sprite->tile_x = saved_tile_x;
            sprite->tile_y = saved_tile_z;
            sprite->room_index = find_active_rect_containing_point(sprite->tile_x, sprite->tile_y);
            set_record_integer_tile_center(pos, sprite->tile_x, sprite->tile_y);
            state->ground_height =
                sample_terrain_surface_height((u16)pos->x.w.i, (u16)pos->y.w.i, (u16)pos->z.w.i - 0x20);
        }
        sprite->scale_y = 0x1000;
        sprite->scale_x = 0x1000;
        sprite->color.word = 0x2c808080;
        state->unk_A4.address = salam_tile_actor_frames;
        sprite->frameTable = salam_tile_actor_frames;
        camera = &g_game_work;
        direction_entry = ((camera->view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 7) & 0x1C;
        direction_entry += (s32)state->unk_A4.address;
        select_record_entry_and_value(sprite, *(s32 *)direction_entry, 0);
        insert_node_before_primary_actor(entity);
        *(ResultCopy *)((u8 *)entity + 0x54) = *(ResultCopy *)&salam_actor_name;
        state->flags1C |= ACTOR_REFRESH_GROUND;
        state->movement_queue_state = 0;
        state_tail = state;
        {
            if (dir_sprite_flag[((camera->view.camera_rotation.parts.viewAngle + state->facing + 0x100) >> 9) & 7] != 0) {
                sprite->flags |= 1;
            } else {
                sprite->flags &= 0xFFFE;
            }
        }
        tint = 0x404040;
        result_word4 = entity;
        tint_arg = 0;
        {
            ActorRecord *tail = state_tail;
            tail->action_id = 0xFF;
            tail->route_room = -1;
            tail->unk_8C.address = &actor_motion_resume_address;
            tail->unk_B4.halves.high.s = 0x10;
            state->flags1C |= 0x40000;
            tail->height_offset.parts.high = -0x20;
            tail->unk_AC.value = tint;
        }
        create_source_linked_fading_effect(result_word4, tint_arg);
        register_node(entity, project_sprite_chain);
        set_or_clear_actor_status_slot(state, STATUS_NO_TILE_OCCUPANCY, 0);
    }
    return state;
}
