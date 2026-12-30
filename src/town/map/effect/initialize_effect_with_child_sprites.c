#include "common.h"
#include "slus.h"
#include "engine/graphics.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "town/map/effect.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/state.h"
#include "town/map/state_callbacks_api.h"

/* Gives the effect a random angle and creates its parts: four meshes, five spinning sprites at a fixed height and a
 * base mesh. */
void init_effect_with_child_sprites(TownObjectRecord *parent, ObjectPosition *position,
                                    struct SpriteFrameState *unused_sprite) {
    s32 child_index;
    TownSpawnEntry *spawn_entry;
    s32 particle_y;
    s32 overlay_y;
    s32 center_y;
    u8 particle_blue;
    s8 active_child_index;
    ObjectNodeHeader *node;
    TownObjectRecord *child;
    ObjectNodeHeader **child_list;
    LitMeshSprite *mesh;
    SpriteFrameState *sprite;
    ObjectPosition *child_pos;

    NODE_HEADER(parent)->update_callback = spin_object_until_outside_bounds;
    parent->work_66 = rand() % ANGLE_FULL_TURN;
    parent->work_97 = rand() % 9 + 12;
    active_child_index = parent->work_66 / ANGLE_STEP % MAP_PARTICLE_PART_COUNT;

    for (child_index = 0; child_index < MAP_PARTICLE_PART_COUNT; child_index++) {
        node = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &NODE_HEADER(parent)->next);
        if (node != NULL) {
            node->update_callback = update_angle_driven_offset;
            register_node(node, draw_linked_lit_meshes);
            spawn_entry = parent->spawn_entry;
            child = NODE_BODY(node);
            child->parent = parent;
            child->work_66 = 0;
            child->work_97 = child_index;
            child->spawn_entry = spawn_entry;
            mesh = (LitMeshSprite *)node->sprite;
            mesh->scale[0] = ONE;
            mesh->scale[1] = ONE;
            mesh->scale[2] = 0xAAA;
            mesh->color.c.r = g_game_work.view.tint.parts.r;
            mesh->color.c.g = g_game_work.view.tint.parts.g;
            particle_blue = g_game_work.view.tint.parts.b;
            mesh->mesh_index = child_index + 0x1A;
            mesh->color.c.b = particle_blue;
            child_pos = node->position;
            child_pos->x.v = position->x.v;
            child_pos->y.v = position->y.v;
            if (child->work_97 == active_child_index) {
                child_pos->z.v = -((rsin((s16)(child->parent->work_66 % ANGLE_STEP) * 2) >> 4) * 0x1E00);
                child->work_66 = 0x1E;
            } else {
                child_pos->z.v = 0;
            }
            init_scene_node_mode_3(&child->collider.head, child_pos, map_particle_part_bounds[child_index]);
        }
    }

    for (child_index = 0; child_index < MAP_PARTICLE_PART_COUNT; child_index++) {
        node = alloc_list_node(NODE_WITH_SPRITE | NODE_TOWN_OBJECT, &NODE_HEADER(parent)->next);
        if (node != NULL) {
            node->update_callback = spin_object_until_flag_clears;
            register_node(node, draw_linked_sprites_clipped);
            spawn_entry = parent->spawn_entry;
            child = NODE_BODY(node);
            child->parent = parent;
            child->work_97 = child_index;
            child->spawn_entry = spawn_entry;
            sprite = node->sprite;
            sprite->source = map_particle_first_sprite_entries;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            sprite->angle_x = 0x370;
            sprite->angle_y = 0;
            sprite->angle_z = parent->work_66 + (child_index << 10);
            sprite->scale_x = sprite->scale_y = ONE;
            child_pos = node->position;
            child_pos->x.v = position->x.v;
            particle_y = position->y.v;
            child_pos->z.v = WORLD_UNITS(-212);
            particle_y += 0x200000;
            child_pos->y.v = particle_y;
        }
    }

    child_list = &NODE_HEADER(parent)->next;
    node = alloc_list_node(NODE_WITH_SPRITE | NODE_TOWN_OBJECT, child_list);
    if (node != NULL) {
        node->update_callback = spin_object_until_flag_clears;
        register_node(node, draw_linked_sprites_clipped);
        spawn_entry = parent->spawn_entry;
        child = NODE_BODY(node);
        child->parent = parent;
        child->spawn_entry = spawn_entry;
        sprite = node->sprite;
        sprite->source = map_particle_second_sprite_entries;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
        sprite->angle_x = 0x370;
        sprite->angle_y = 0;
        sprite->angle_z = parent->work_66;
        sprite->scale_x = sprite->scale_y = ONE;
        child_pos = node->position;
        child_pos->x.v = position->x.v;
        overlay_y = position->y.v;
        child_pos->z.v = WORLD_UNITS(-212);
        overlay_y += 0x200000;
        child_pos->y.v = overlay_y;
    }

    node = alloc_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, child_list);
    if (node != NULL) {
        node->update_callback = map_particle_child_update_address;
        register_node(node, draw_linked_lit_meshes);
        spawn_entry = parent->spawn_entry;
        child = NODE_BODY(node);
        child->parent = parent;
        child->spawn_entry = spawn_entry;
        mesh = (LitMeshSprite *)node->sprite;
        mesh->scale[0] = ONE;
        mesh->scale[1] = ONE;
        mesh->scale[2] = ONE;
        mesh->rotation[2] = parent->work_66;
        mesh->color.c.r = g_game_work.view.tint.parts.r;
        mesh->color.c.g = g_game_work.view.tint.parts.g;
        mesh->color.c.b = g_game_work.view.tint.parts.b;
        child_pos = node->position;
        mesh->mesh_index = 0x19;
        child_pos->x.v = position->x.v;
        center_y = position->y.v;
        child_pos->z.v = 0;
        child_pos->y.v = center_y;
    }
}
