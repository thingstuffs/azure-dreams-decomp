#include "engine/graphics/sprite_animation.h"
#include "common.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_sprite_data.h"
#include "shared/object_node.h"
#include "shared/slus_callbacks.h"
#include "shared/game_work.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/dungeon_moving_views.h"
#include "engine/scene.h"
#include "engine/node.h"
#include "engine/node/allocation.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_g01008.h"
#include "dungeon/system.h"
#include "sdk/libc.h"
#include "dungeon/actor/state.h"



#include "dungeon/monster/blume.h"
#include "shared/actor_action_flags.h"
#include "engine/graphics.h"

/* ActorRecord.action_phase of the brainwash attack. */
enum BlumeBrainwashPhase {
    BLUME_BRAINWASH_BEGIN = 0, /* stop and clear the count */
    BLUME_BRAINWASH_SPREAD = 1, /* throw particles at ticks 0 and 7; at the end of the frames try the status on the target */
    BLUME_BRAINWASH_WAIT_FRAMES = 2, /* wait for the end of the frames, then stand again */
    BLUME_BRAINWASH_FINISH = 3, /* wait 21 ticks or for the end of the frames, spend MP, give control back */
};

/* Spawns directional particles, advances the actor animation, and resets its state after a delay. */
/* Emits two directional particle bursts, toggles the target's paired status, and spends MP before
 * restoring movement. */
void spawn_directional_particles_and_reset_actor(ActorRecord *body, ObjectPosition *source_pos, SpriteFrameState *sprite, ActorRecord *actor)
{
    SVECTOR map_offset;
    SignedPair16 velocity_table[8] = {
        { 1, 0 }, { 2, 2 }, { 0, 1 }, { -2, 2 }, { -1, 0 }, { -2, -2 }, { 0, -1 }, { 2, -2 }
    };
    s16 frame;
    s16 timer;

    switch (body->action_phase) {
    case BLUME_BRAINWASH_BEGIN:
        source_pos->velocity_z.v = 0;
        source_pos->velocity_y.v = 0;
        source_pos->velocity_x.v = 0;
        body->action_timer = 0;
        body->action_phase++;
        sprite->flags &= ~SPRITE_ANIM_DONE;

    /* fallthrough */
    case BLUME_BRAINWASH_SPREAD:
        frame = body->action_timer;
        if (frame == 0 || frame == 7) {
            s16 particle_index;

            if (!(sprite->flags & SPRITE_OFFSCREEN)) {
                play_sound_if_enabled(0x80D);
            }

            particle_index = 0;

            for (; particle_index < 5; particle_index++) {
                s16 offset_x;
                s16 offset_y;
                ObjectPosition *position;
                SpriteFrameState *render;
                DirectionalParticlesAndResetActorBody *motion;
                u8 animation;
                SpriteFrameState *map;
                ObjectNodeHeader *particle;

                particle = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
                if (particle == 0)
                    continue;

                motion = NODE_BODY(particle);
                motion->lifetime = 0x28 - body->action_timer;
                motion->spawn_state = 0;
                render = particle->sprite;
                particle->update_callback = update_damped_height_effect;

                *render = *sprite;

                render->flags &= (~(SPRITE_FLIP_X | SPRITE_FLIP_Y));
                register_node(particle, project_sprite_chain);
                animation = blume_particle_frames[0];
                render->frameTable = blume_particle_frames;
                select_sprite_entry(render, animation, 0);

                position = particle->position;
                position->x.w.i = source_pos->x.w.i;
                position->y.w.i = source_pos->y.w.i;
                position->z.w.i = source_pos->z.w.i;

                map = NODE_HEADER(body)->sprite;
                if (get_sprite_attachment_vector(map->source, map, &map_offset, 1)) {
                    position->x.w.i += map_offset.vx;
                    position->y.w.i += map_offset.vy;
                    position->z.w.i += map_offset.vz;
                }

                offset_x = (rand() & 0x1F) - 0x10;
                offset_y = (rand() & 0x1F) - 0x10;
                position->x.w.i += offset_x;
                position->y.w.i += offset_y;
                position->z.w.i += (rand() & 0x1F) - 0x14;
                motion->velocity_x = offset_x * 0x1000;
                motion->velocity_y = offset_y * 0x1000;

                motion->velocity_x += velocity_table[FACING_DIRECTION(actor->facing)].x << 19;
                motion->velocity_y += velocity_table[FACING_DIRECTION(actor->facing)].y << 19;
                motion->velocity_z = -((rand() & 0x7FFF) * 2);
                motion->acceleration_z = 0x1000;
                render->scale_y = ONE;
                render->scale_x = ONE;
                render->color.c.r = render->color.c.g = render->color.c.b = COLOR_NEUTRAL_LEVEL;
            }

            particle_index = 0;
            {
                for (; particle_index < 4; particle_index++) {
                    s16 offset_x;
                    s16 offset_y;
                    ObjectPosition *position;
                    GrowingCollidingEffectBody *motion;
                    SpriteFrameState *render;
                    SpriteFrameState *map;
                    ObjectNodeHeader *particle;

                    particle = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
                    if (particle == 0)
                        continue;

                    motion = NODE_BODY(particle);
                    motion->ticks_left = 0x19 - body->action_timer;
                    motion->phase = 0;
                    particle->update_callback = update_growing_colliding_effect;
                    register_node(particle, project_sprite_chain);

                    render = particle->sprite;
                    render->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
                    render->tpage_abr = BLEND_ADD_QUARTER;
                    render->flags |= SPRITE_FLIP_Y;

                    position = particle->position;
                    position->x.w.i = source_pos->x.w.i;
                    position->y.w.i = source_pos->y.w.i;
                    position->z.w.i = source_pos->z.w.i;

                    map = NODE_HEADER(body)->sprite;
                    if (resolve_record_orientation_or_fallback(map->source, map, &map_offset, 1)) {
                        position->x.w.i += map_offset.vx;
                        position->y.w.i += map_offset.vy;
                        position->z.w.i += map_offset.vz;
                    }

                    offset_x = (rand() & 0x1F) - 0x10;
                    offset_y = (rand() & 0x1F) - 0x10;
                    position->x.w.i += offset_x;
                    position->y.w.i += offset_y;
                    position->z.w.i += (rand() & 0x1F) - 0x14;
                    motion->velocity_x = offset_x * 0x1000;
                    motion->velocity_y = offset_y * 0x1000;

                    motion->velocity_x += velocity_table[FACING_DIRECTION(actor->facing)].x << 19;
                    motion->velocity_y += velocity_table[FACING_DIRECTION(actor->facing)].y << 19;
                    motion->velocity_z = -((rand() & 0x7FFF) * 2);
                    motion->acceleration_z = 0x400;
                    render->scale_x = ONE / 2;
                    render->scale_y = ONE / 2;
                    render->color.c.r = render->color.c.g = COLOR_NEUTRAL_LEVEL;
                    render->color.c.b = 0;
                    render->clut = CLUT_ID(240, 503);
                    render->flags |= SPRITE_OWN_CLUT;
                    select_record_entry_and_value(render, effect_sprite_sources, 0);
                }
            }
        }

        body->action_timer++;
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            void *active_object;

            body->action_phase++;
            active_object = actor->target;
            if (active_object != 0) {
                try_toggle_brainwash_status(actor, active_object);
            }
        }
        return;

    case BLUME_BRAINWASH_WAIT_FRAMES:
        if (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN)) {
            s32 direction_index;

            source_pos->velocity_x.v = source_pos->velocity_y.v = source_pos->velocity_z.v = 0;
            set_record_integer_tile_center(source_pos, sprite->tile_x, sprite->tile_y);
            if (sprite->frameTable != blume_direction_frames) {
                u8 *facing_frames;

                sprite->frameTable = blume_direction_frames;
                sprite->flags &= ~SPRITE_ANIM_PAUSED;
                direction_index = (g_game_work.view.camera_rotation.parts.viewAngle + actor->facing + ANGLE_STEP / 2) >> DIRECTION_SHIFT;
                facing_frames = sprite->frameTable;
                select_sprite_entry(sprite, facing_frames[direction_index & DIRECTION_MASK], 0);
                body->action_timer = 0x14;
                body->action_phase++;
            }
        }
        return;

    case BLUME_BRAINWASH_FINISH:
        timer = body->action_timer--;
        if (timer <= 0 || (sprite->flags & (SPRITE_ANIM_DONE | SPRITE_OFFSCREEN))) {
            spend_actor_mp(actor, MP_POINTS(16));
            body->action_callback.handler = dispatch_monster_actions_with_special;
            g_dungeon_status.active_actor = 0;
            actor->action_flags &= ACTOR_ACTION_CLEAR_PENDING_MASK;
        }

        return;
    default:
        return;
    }
}
