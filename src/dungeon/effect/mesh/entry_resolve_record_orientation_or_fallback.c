#include "common.h"
#include "dungeon/effect/mesh.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/object_flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "engine/node.h"
#include "sdk/libgte.h"




   /* coords in func_81976850 */


typedef struct S_81976850_7 {
    void * unk_00;
} S_81976850_7;   /* (void *)index in func_81976850 */




#include "dungeon/player/actor_sprite_sources.h"

/* Follow the source, then brighten and move to the target over ten frames. */
void follow_source_then_seek_target(FollowSeekSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *visual)
{
    SVECTOR delta;
    SpriteFrameState *source;
    ObjectPosition *source_pos;
    ObjectPosition *target_pos;
    ActorRecord *scene;
    void *object;
    s32 z_offset;
    s32 table_entry;
    s16 state;
    s16 frames_left;
    u16 source_z;
    u8 brightness;

    state = effect->phase;
    switch (state) {
    case 0:
        object = NODE_HEADER(effect);
        register_node(object, project_sprite_chain);
        effect->phase++;
        /* Fall through to follow the source on the initialization frame. */

    case 1:
        source = effect->source_node->sprite;
        if ((source->flags & 0x8000) ||
            resolve_record_orientation_or_fallback(source->source, source, &delta, 0)) {
            source_pos = effect->source_node->position;
            motion->x.w.i = source_pos->x.w.i;
            motion->y.w.i = source_pos->y.w.i;
            source_z = source_pos->z.w.i;
            motion->z.w.i = source_z;

            if (!(source->flags & 0x8000)) {
                motion->x.w.i = (u16)((u16)(motion->x.w.i) + (delta.vx));
                motion->y.w.i = (u16)((u16)(motion->y.w.i) + (delta.vy));
                motion->z.w.i = (u16)((u16)(motion->z.w.i) + (delta.vz));
            } else {
                motion->z.w.i = source_z - 0x20;
            }
        }

        if (*effect->spell_context & 0x80) {
            effect->frames_left = 10;
            effect->phase++;
        }
        break;

    case 2:
        brightness = visual->color.c.b + 8;
        visual->color.c.b = brightness;
        visual->color.c.g = brightness;
        visual->color.c.r = brightness;

        target_pos = effect->target_node->position;
        motion->velocity_x.v = target_pos->x.v;
        (motion->velocity_y.v) = target_pos->y.v;

        scene = primary_actor_record;
        motion->velocity_z.v =
            (scene->ground_height - 0x50) << 16;

        table_entry = ((g_game_work.view.camera_rotation.parts.viewAngle + scene->facing + 0x100) >> 7) & 0x1C;
        table_entry += (s32)actor_direction_sprites;
        if (resolve_record_orientation_or_fallback(
                ((S_81976850_7 *)((void *)table_entry))->unk_00,
                &reference_tile_object,
                &delta,
                0) != 0) {
            motion->velocity_x.v += delta.vx << 16;
            motion->velocity_y.v += delta.vy << 16;
            motion->velocity_z.v += delta.vz << 16;
        }

        motion->x.v +=
            (motion->velocity_x.v - motion->x.v) /
            effect->frames_left;

        motion->y.v +=
            (motion->velocity_y.v - motion->y.v) /
            effect->frames_left;

        z_offset = rsin(effect->frames_left * 0xAA) << 7;
        motion->z.v +=
            (motion->velocity_z.v - motion->z.v) /
            effect->frames_left - z_offset;

        frames_left = effect->frames_left - 1;
        effect->frames_left = frames_left;
        if (frames_left <= 0) {
            motion->x.v = motion->velocity_x.v;
            motion->y.v = motion->velocity_y.v;
            motion->z.v = motion->velocity_z.v;
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            object_flag_block.flags |= OBJECT_REMOVE_PENDING;
            return;
        }

        break;
    default:
        break;
    }
    effect->updates++;
    visual->angle_z += 0x300;
}
