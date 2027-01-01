#include "common.h"
#include "town/scene/list_setup.h"
#include "slus.h"
#include "engine/graphics.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "shared/dungeon_effect_views.h"
#include "shared/vector.h"
#include "sdk/libc.h"
#include "town/map/effect.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/map/state.h"
#include "town/map/state_callbacks_api.h"
#include "town/menu/window.h"

/* Initialize a random effect angle and spawn its particle and textured children. */
void init_random_particle_effect(TownObjectRecord *parent_core, ObjectPosition *position,
                                 struct SpriteFrameState *unused_sprite) {
    s32 random_value;
    s32 angle;
    s32 child_index;
    TownSpawnEntry *spawn_entry;
    s32 particle_y;
    s32 sprite_y;
    s32 center_sprite_y;
    s32 center_particle_y;
    u8 particle_blue;
    ObjectNodeHeader *child_obj;
    TownObjectRecord *child_core;
    ObjectNodeHeader **child_list;
    LitMeshSprite *mesh;
    SpriteFrameState *child_sprite;
    ObjectPosition *child_pos;

    NODE_HEADER(parent_core)->update_callback = update_map_effect_angle_or_remove;
    angle = rand();
    random_value = angle;
    angle >>= 12;
    if (random_value < 0) {
        angle = (random_value + 0xFFF) >> 12;
    }

    angle <<= 12;
    angle = random_value - angle;
    /* BYTES: the loop that runs once keeps these statements in the original order; without it they change order. */
    do {
        parent_core->work_66 = angle;
    } while (0);
    parent_core->work_97 = 0;
    for (child_index = 0; child_index < MAP_PARTICLE_PART_COUNT; child_index++) {
        child_obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &NODE_HEADER(parent_core)->next);
        if (child_obj != NULL) {
            child_obj->update_callback = remove_mesh_when_spawn_inactive;
            register_node(child_obj, draw_linked_lit_meshes);
            spawn_entry = parent_core->spawn_entry;
            child_core = NODE_BODY(child_obj);
            child_core->parent = parent_core;
            child_core->work_66 = 0;
            child_core->work_97 = child_index;
            child_core->spawn_entry = spawn_entry;
            mesh = (LitMeshSprite *)child_obj->sprite;
            mesh->scale[0] = ONE;
            mesh->scale[1] = ONE;
            mesh->scale[2] = 0xAAA;
            mesh->color.c.r = g_game_work.view.tint.c.r;
            mesh->color.c.g = g_game_work.view.tint.c.g;
            particle_blue = g_game_work.view.tint.c.b;
            mesh->mesh_index = child_index + 0xA;
            mesh->color.c.b = particle_blue;
            child_pos = child_obj->position;
            child_pos->x.v = position->x.v;
            particle_y = position->y.v;
            child_pos->z.v = 0;
            child_pos->y.v = particle_y;
            init_scene_collider_face_no_carry(&child_core->collider.head, child_pos,
                                              map_particle_part_bounds[child_index]);
        }
    }

    for (child_index = 0; child_index < MAP_PARTICLE_PART_COUNT; child_index++) {
        child_obj = alloc_list_node(NODE_WITH_SPRITE | NODE_TOWN_OBJECT, &NODE_HEADER(parent_core)->next);
        if (child_obj != NULL) {
            child_obj->update_callback = spin_object_until_flag_clears;
            register_node(child_obj, draw_linked_sprites_clipped);
            spawn_entry = parent_core->spawn_entry;
            child_core = NODE_BODY(child_obj);
            child_core->parent = parent_core;
            child_core->work_97 = child_index;
            child_core->spawn_entry = spawn_entry;
            child_sprite = child_obj->sprite;
            child_sprite->source = map_particle_first_sprite_entries;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_sprite->angle_x = 0x370;
            child_sprite->angle_y = 0;
            child_sprite->angle_z = parent_core->work_66 + (child_index << 10);
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_pos = child_obj->position;
            child_pos->x.v = position->x.v;
            sprite_y = position->y.v;
            child_pos->z.v = WORLD_UNITS(-212);
            sprite_y += 0x200000;
            child_pos->y.v = sprite_y;
        }
    }

    child_list = &NODE_HEADER(parent_core)->next;
    child_obj = alloc_list_node(NODE_WITH_SPRITE | NODE_TOWN_OBJECT, child_list);
    if (child_obj != NULL) {
        child_obj->update_callback = spin_object_until_flag_clears;
        register_node(child_obj, draw_linked_sprites_clipped);
        spawn_entry = parent_core->spawn_entry;
        child_core = NODE_BODY(child_obj);
        child_core->parent = parent_core;
        child_core->spawn_entry = spawn_entry;
        child_sprite = child_obj->sprite;
        child_sprite->source = map_particle_second_sprite_entries;
        child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        child_sprite->angle_x = 0x370;
        child_sprite->angle_y = 0;
        child_sprite->angle_z = parent_core->work_66;
        child_sprite->scale_x = child_sprite->scale_y = ONE;
        child_pos = child_obj->position;
        child_pos->x.v = position->x.v;
        center_sprite_y = position->y.v;
        child_pos->z.v = WORLD_UNITS(-212);
        center_sprite_y += 0x200000;
        child_pos->y.v = center_sprite_y;
    }

    child_obj = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, child_list);
    if (child_obj != NULL) {
        child_obj->update_callback = map_particle_child_update_address;
        register_node(child_obj, draw_linked_lit_meshes);
        spawn_entry = parent_core->spawn_entry;
        child_core = NODE_BODY(child_obj);
        child_core->parent = parent_core;
        child_core->spawn_entry = spawn_entry;
        mesh = (LitMeshSprite *)child_obj->sprite;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->rotation[2] = parent_core->work_66;
        mesh->color.c.r = g_game_work.view.tint.c.r;
        mesh->color.c.g = g_game_work.view.tint.c.g;
        mesh->color.c.b = g_game_work.view.tint.c.b;
        child_pos = child_obj->position;
        mesh->mesh_index = 9;
        child_pos->x.v = position->x.v;
        center_particle_y = position->y.v;
        child_pos->z.v = 0;
        child_pos->y.v = center_particle_y;
    }
}
