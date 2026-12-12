#include "town/scene/effect.h"
#include "common.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/game_work.h"
#include "engine/node.h"
#include "sdk/libc.h"
#include "sdk/libgte.h"
#include "town/scene.h"
#include "town/data.h"
#include "town/map.h"
#include "town/map/effect.h"
#include "shared/object_node.h"
#include "town/map/state.h"
#include "town/map/state_callbacks_api.h"
#include "town/map/object/clear_object_link_and_mark_complete_g01169.h"

extern u8 clipped_sprite_renderer_address[];

void create_map_particle_effect(TownObjectRecord *parent, ObjectPosition *position, SpriteFrameState *unused_sprite)
{
    void *part_callback;
    GameWork *work;
    ObjectNodeHeader *node;
    ObjectPosition *motion;
    TownObjectRecord *child;
    void *sprite_callback;
    void *sprite_texture;
    s32 brightness;
    s32 initial_angle;
    s32 angle_sector;
    s32 sector_multiple;
    u8 *active_flag;
    s32 scale;
    s32 angle_offset;
    s32 depth;
    s32 palette_blue;
    s32 position_y;
    s32 sprite_angle;
    s32 offset_y;
    s32 palette_red;
    s32 palette_green;
    s32 angle_random;
    s32 variation_random;
    s32 angle;
    s32 blue;
    s32 quadrant;
    s32 part_index;
    void **part_params;
    SpriteFrameState *sprite;
    LitMeshSprite *mesh;
    ObjectNodeHeader **child_list;
    s8 angle_byte;

    NODE_HEADER(parent)->update_callback = spin_object_until_outside_bounds;
    angle_random = rand();
    parent->unk_66 = angle_random % 0x1000;
    variation_random = rand();
    initial_angle = parent->unk_66;
    parent->work_97 = (variation_random % 9) + 12;
    if (initial_angle < 0) {
        initial_angle += 511;
    }
    angle_sector = initial_angle >> 9;
    sector_multiple = angle_sector;
    sector_multiple /= 4;
    sector_multiple <<= 2;
    quadrant = angle_sector - sector_multiple;

    part_index = 0;
    part_callback = update_angle_driven_offset;
    work = &g_game_work;
    part_params = map_particle_part_parameters;
    do {
        node = allocate_list_node(0x136, &NODE_HEADER(parent)->next);
        if (node != 0) {
            node->update_callback = part_callback;
            register_node(node, lit_mesh_renderer_address);
            active_flag = parent->spawn_active;
            child = NODE_BODY(node);
            child->parent = parent;
            child->unk_66 = 0;
            child->work_97 = part_index;
            child->spawn_active = active_flag;
            sprite = node->sprite;
            sprite->scale_x = 0x1000;
            sprite->scale_y = 0x1000;
            sprite->offset_x = 0xAAA;
            sprite->color.c.r = work->view.tint.parts.tint_r;
            sprite->color.c.g = work->view.tint.parts.tint_g;
            blue = work->view.tint.parts.tint_b;
            ((LitMeshSprite *)sprite)->mesh_index = (part_index + 0xA);
            sprite->color.c.b = blue;
            motion = node->position;
            motion->x.v = position->x.v;
            motion->y.v = position->y.v;
            angle_byte = quadrant;
            angle = angle_byte;
            if (child->work_97 == angle) {
                angle = child->parent->unk_66;
                motion->z.v = -((rsin(((angle % 0x200) << 16) >> 15) >> 4) * 0x1E00);
                child->unk_66 = 0x1E;
            } else {
                motion->z.v = 0;
            }
            init_scene_node_mode_3(child, motion, *part_params);
        }
        part_index++;
        part_params++;
    } while (part_index < 4);

    part_index = 0;
    sprite_callback = spin_object_until_flag_clears;
    sprite_texture = map_particle_first_sprite_entries;
    brightness = 0x80;
    do {
        node = allocate_list_node(0x36, &NODE_HEADER(parent)->next);
        if (node != 0) {
            node->update_callback = sprite_callback;
            register_node(node, clipped_sprite_renderer_address);
            active_flag = parent->spawn_active;
            child = NODE_BODY(node);
            child->parent = parent;
            child->work_97 = part_index;
            child->spawn_active = active_flag;
            sprite = node->sprite;
            sprite->source = sprite_texture;
            sprite->color.c.b = brightness;
            sprite->color.c.g = brightness;
            sprite->color.c.r = brightness;
            sprite->angle_x = 0x370;
            sprite->angle_y = 0;
            sprite_angle = (u16)parent->unk_66;
            scale = 0x1000;
            sprite->scale_y = scale;
            sprite->scale_x = scale;
            angle_offset = part_index << 10;
            sprite_angle += angle_offset;
            sprite->angle_z = sprite_angle;
            motion = node->position;
            depth = position->x.v;
            motion->x.v = depth;
            offset_y = position->y.v;
            depth = 0xFF2C0000;
            motion->z.v = depth;
            depth = 0x200000;
            offset_y += depth;
            motion->y.v = offset_y;
        }
        part_index++;
    } while (part_index < 4);

    child_list = &NODE_HEADER(parent)->next;
    node = allocate_list_node(0x36, child_list);
    if (node != 0) {
        node->update_callback = spin_object_until_flag_clears;
        register_node(node, clipped_sprite_renderer_address);
        active_flag = parent->spawn_active;
        child = NODE_BODY(node);
        child->parent = parent;
        child->spawn_active = active_flag;
        sprite = node->sprite;
        sprite->source = map_particle_second_sprite_entries;
        sprite->color.c.b = 0x80;
        sprite->color.c.g = 0x80;
        sprite->color.c.r = 0x80;
        sprite->angle_x = 0x370;
        sprite->angle_y = 0;
        sprite_angle = (u16)parent->unk_66;
        scale = 0x1000;
        sprite->scale_y = scale;
        sprite->scale_x = scale;
        sprite->angle_z = sprite_angle;
        motion = node->position;
        depth = position->x.v;
        motion->x.v = depth;
        offset_y = position->y.v;
        depth = 0xFF2C0000;
        motion->z.v = depth;
        depth = 0x200000;
        offset_y += depth;
        motion->y.v = offset_y;
    }

    node = allocate_list_node(0x136, child_list);
    if (node != 0) {
        node->update_callback = map_particle_child_update_address;
        register_node(node, lit_mesh_renderer_address);
        active_flag = parent->spawn_active;
        child = NODE_BODY(node);
        child->parent = parent;
        child->spawn_active = active_flag;
        mesh = (LitMeshSprite *)node->sprite;
        mesh->scale[0] = 0x1000;
        mesh->scale[1] = 0x1000;
        mesh->scale[2] = 0x1000;
        mesh->rotation[2] = (u16)parent->unk_66;
        palette_red = g_game_work.view.tint.parts.tint_r;
        mesh->color.c.r = palette_red;
        palette_green = g_game_work.view.tint.parts.tint_g;
        mesh->color.c.g = palette_green;
        palette_blue = g_game_work.view.tint.parts.tint_b;
        mesh->color.c.b = palette_blue;
        motion = node->position;
        mesh->mesh_index = 9;
        motion->x.v = position->x.v;
        position_y = position->y.v;
        motion->z.v = 0;
        motion->y.v = position_y;
    }
}
