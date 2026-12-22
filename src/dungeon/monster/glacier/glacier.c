#include "dungeon/actor/actor_page.h"
#include "shared/entity.h"
#include "dungeon/level.h"
#include "shared/dungeon_height_query.h"
#include "common.h"
#include "slus/imports.h"
#include "shared/sprite_frame_state.h"
#include "records/Rec_D_80082E80.h"
#include "dungeon/monster/glacier.h"
#include "shared/object_node.h"


   /* The terrain-colliding sprite reads and writes its node header flags. */



/* Updates effect motion and collision, grows its sprite, and flags expired effects. */
void grow_terrain_colliding_sprite(CollidingSpriteParticleBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 height;

    position->x.v += effect->velocity_x;
    effect->velocity_x += effect->acceleration_x;
    if (check_left_tile_and_center_height((u16)position->x.w.i, (u16)position->y.w.i,
                       position->z.w.i) != 0) {
        position->x.v -= effect->velocity_x;
        effect->velocity_x = 0;
        effect->acceleration_x = 0;
    }

    position->y.v += effect->velocity_y;
    effect->velocity_y += effect->acceleration_y;
    if (check_left_tile_and_center_height((u16)position->x.w.i, (u16)position->y.w.i,
                       position->z.w.i) != 0) {
        position->y.v -= effect->velocity_y;
        effect->velocity_y = 0;
        effect->acceleration_y = 0;
    }

    position->z.v += effect->velocity_z;
    effect->velocity_z += effect->acceleration_z;
    height = position->z.w.i;
    if (((s16)sample_terrain_surface_height((u16)position->x.w.i, (u16)position->y.w.i,
                       (u16)position->z.w.i - 4) - 0x10) < height) {
        effect->velocity_z = 0;
        position->z.w.i = (s16)sample_terrain_surface_height(
            (u16)position->x.w.i, (u16)position->y.w.i,
            (u16)position->z.w.i - 4) - 0x11;
        position->z.w.frac = 0;
        if (effect->contacted_ground == 0) {
            effect->contacted_ground = 1;
            effect->remaining = 0;
        }
    }

    effect->animation_tick++;
    if ((effect->animation_tick & 3) == 0) {
        advance_sprite_animation_and_textures(sprite);
    }

    sprite->scale_x += 100;
    if (sprite->scale_x > 0x1000) {
        sprite->scale_x = 0x1000;
    }

    sprite->scale_y += 100;
    if (sprite->scale_y > 0x1000) {
        sprite->scale_y = 0x1000;
    }

    effect->remaining = effect->remaining - 1;
    if (effect->remaining <= 0) {
        DungeonObjectFlagPage *status_page = (DungeonObjectFlagPage *)0x80080000;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        status_page->objects.flags |= OBJECT_REMOVE_PENDING;
    }

    if (sprite->flags & SPRITE_OFFSCREEN) {
        DungeonObjectFlagPage *status_page = (DungeonObjectFlagPage *)0x80080000;
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        status_page->objects.flags |= OBJECT_REMOVE_PENDING;
    }
}
