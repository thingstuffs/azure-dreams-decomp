#include "common.h"
#include "dungeon/actor.h"
#include "shared/dungeon_status.h"


typedef void (*DungeonCallback)(void *, void *, void *, void *);

extern DungeonCallback actor_gravity_callbacks[];

extern s16 sample_terrain_surface_height(u16, u16, s16);




/* Runs object callbacks, applies movement and gravity, and updates ground height. */
void update_actor_gravity(ActorRecord *object, ObjectPosition *motion, SpriteFrameState *entity) {
    SpriteFrameState *ent = entity;
    ActorRecord *update_obj = object;
    ActorActionHandler callback;
    s32 x;
    s32 y;
    s32 dx;
    s32 dy;
    s32 fall_offset;
    s32 fall_speed;
    u16 fall_flags;
    s16 ground_height;
    s16 base_height;
    s32 base_height_u;

    if (g_dungeon_status.flags & 0x2000) {
        update_obj->movement_queue_state &= 0x7F;
        return;
    }


    callback = update_obj->unk_8C.handler;
    if (callback != 0) {
        callback(update_obj, motion, ent, update_obj);
    }
    actor_gravity_callbacks[update_obj->action_id](update_obj, motion, ent, update_obj);

    x = motion->x.v;
    dx = motion->velocity_x.v;
    y = motion->y.v;
    dy = motion->velocity_y.v;
    motion->x.v = x + dx;
    motion->y.v = y + dy;

    if (update_obj->action_state_flags & 8) {
        update_obj->fall_ticks = 0;
    } else {
        motion->velocity_z.v += (update_obj->fall_ticks) * 0x14000;
        update_obj->fall_ticks++;
    }
    fall_offset = object->height_offset.value;
    fall_speed = motion->velocity_z.v;
    fall_flags = object->action_state_flags;
    object->height_offset.value = fall_offset + fall_speed;

    if (!(fall_flags & 4) && (ground_height = sample_terrain_surface_height(
            ((u16) motion->x.w.i),
            ((u16) motion->y.w.i),
            (s16)((update_obj->ground_height) - 0x20))) < 0x200) {
            base_height_u = ((u16)update_obj->ground_height);
            base_height = update_obj->ground_height;
            if (object->height_offset.parts.high + base_height < ground_height) {
                u16 object_flags = object->action_state_flags;
                object->action_state_flags = object_flags;
            } else {
                if (ground_height >= base_height) {
                    object->height_offset.value = 0;
                } else {
                    object->height_offset.parts.high = ground_height - base_height_u;
                }
                motion->velocity_z.v = 0;
                update_obj->flags1C |= 0x08000000;
                object->fall_ticks = 0;
            }

            if ((update_obj->flags1C) & 0x40000000) {
                s32 tile_x;
                s32 tile_y;
                update_obj->flags1C &= ~0x40000000;
                tile_x = (ent->tile_x << 6) | 0x20;
                tile_y = (ent->tile_y << 6) | 0x20;
                ground_height = sample_terrain_surface_height(
                    tile_x, tile_y, (s16)((update_obj->ground_height) - 0x20));
                object->height_offset.parts.high += (update_obj->ground_height) - ground_height;
                update_obj->ground_height = ground_height;
            }
    } else {
        update_obj->flags1C &= ~0x08000000;
    }


    motion->z.w.i = (update_obj->ground_height) + object->height_offset.parts.high;
    ent->flags |= 0x40;
    update_obj->flags1C |= 0x200;
}
