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

#include "dungeon/player/actor_sprite_sources.h"

/* Follow the source, then brighten and move to the target over ten frames. */
void follow_source_then_seek_target(FollowSeekSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    SVECTOR delta;
    SpriteFrameState *source;
    ObjectPosition *source_pos;
    ObjectPosition *target_pos;
    ActorRecord *player;
    ObjectNodeHeader *node;
    s32 z_offset;
    u16 source_z;
    u8 brightness;

    switch (effect->phase) {
    case 0:
        node = NODE_HEADER(effect);
        register_node(node, project_sprite_chain);
        effect->phase++;
        /* Fall through to follow the source on the initialization frame. */

    case 1:
        source = effect->source_node->sprite;
        if ((source->flags & SPRITE_OFFSCREEN) ||
            get_sprite_attachment_offset(source->source, source, &delta, 0)) {
            source_pos = effect->source_node->position;
            position->x.w.i = source_pos->x.w.i;
            position->y.w.i = source_pos->y.w.i;
            source_z = source_pos->z.w.i;
            position->z.w.i = source_z;

            if (!(source->flags & SPRITE_OFFSCREEN)) {
                position->x.w.i += delta.vx;
                position->y.w.i += delta.vy;
                position->z.w.i += delta.vz;
            } else {
                position->z.w.i = source_z - 32;
            }
        }

        if (*effect->spell_context & ACTION_SPELL_RELEASED) {
            effect->frames_left = 10;
            effect->phase++;
        }
        break;

    case 2:
        brightness = sprite->color.c.b + 8;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;

        target_pos = effect->target_node->position;
        position->velocity_x.v = target_pos->x.v;
        position->velocity_y.v = target_pos->y.v;

        player = primary_actor_record;
        position->velocity_z.v =
            (player->creature.ground_height - 0x50) << 16;

        if (get_sprite_attachment_offset(
                actor_direction_sprites[VIEW_DIRECTION(player->creature.facing)],
                &reference_tile_object,
                &delta,
                0) != NULL) {
            position->velocity_x.v += delta.vx << 16;
            position->velocity_y.v += delta.vy << 16;
            position->velocity_z.v += delta.vz << 16;
        }

        position->x.v +=
            (position->velocity_x.v - position->x.v) /
            effect->frames_left;

        position->y.v +=
            (position->velocity_y.v - position->y.v) /
            effect->frames_left;

        z_offset = rsin(effect->frames_left * 0xAA) << 7;
        position->z.v +=
            (position->velocity_z.v - position->z.v) /
            effect->frames_left - z_offset;

        effect->frames_left--;
        if (effect->frames_left <= 0) {
            position->x.v = position->velocity_x.v;
            position->y.v = position->velocity_y.v;
            position->z.v = position->velocity_z.v;
            NODE_MARK_REMOVE(effect);
            return;
        }

        break;
    default:
        break;
    }
    effect->updates++;
    sprite->angle_z += 0x300;
}
