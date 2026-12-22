#include "common.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/vector.h"
#include "shared/audio_commands.h"
#include "shared/object_links.h"
#include "shared/sprite_source.h"
#include "shared/object_node.h"
#include "dungeon/effect/motion/target_easing_body.h"
#include "dungeon/effect/particle.h"

/* Directional particle travel, target impact geometry, and timed status effects. */
#include "shared/entity.h"
#include "modules/dungeon_ovl_190681c.h"
#include "shared/object_flags.h"
#include "shared/sprite_frame_state.h"
#include "dungeon/actor/effect.h"
#include "dungeon/effect/motion.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item.h"
#include "dungeon/system.h"
#include "slus.h"

/* Body of the moving trail child: its callback's target/velocity record, whose first word is the parent
 * effect, and the phase after it (the impact child keeps its phase at the same offset). */
typedef struct DirectionalTrailBody {
    TargetEasingEffectBody motion;
    s16 state;
} DirectionalTrailBody;

/* Moves a particle effect to a directional target, animates its impact, and attempts the target status
   effect. */
void update_directional_actor_effect(DirectionalEffectWork *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 mode;
    ActorRecord *actor;
    SpriteFrameState *actor_data;
    ObjectNodeHeader *actor_header;
    ObjectNodeHeader *particle;
    SpriteFrameState *render_data;
    DirectionalTrailBody *particle_data;
    s32 count;
    s32 state;
    s32 tile_x;
    s32 tile_y;
    s32 distance;
    SVECTOR offset;
    s32 original_count;
    s32 delta_y;
    s32 frames;
    s32 velocity_y;
    void (*spawn_callback)() = D_800249DC;
    SpriteSourceEntry *template_data = fading_sprite_entries;

    actor = effect->spell.caster;
    original_count = (u16)effect->ticks_left;
    state = effect->spell.phase;
    count = original_count - 1;
    actor_data = NODE_HEADER(actor)->sprite;
    actor_header = NODE_HEADER(actor);

    effect->ticks_left = count;
    if (state > 0) {
        actor = effect->spell.caster;
        switch (state) {
        case 1:
            original_count = (s16)count;
            state = 20;
            count = state - original_count;
            break;
        case 2:
            count = 8;
            break;
        case 240:
        case 241:
            count = 8;
            break;
        default:
            count = -1;
            break;
        }
        distance = count;
        while (distance >= 0) {
            particle = allocate_list_node(786, &scene_object_list_anchor.next);
            if (particle != 0) {
                s16 flags;
                SpriteSourceEntry *tpl;

                register_node(particle, project_sprite_chain);
                render_data = particle->sprite;
                particle->update_callback = spawn_callback;
                particle->position->x.w.i = (u16)((u16)motion->x.w.i +
                                                 (rand() & 0x1ff) - 256);
                particle->position->y.w.i = (u16)((u16)motion->y.w.i +
                                                 (rand() & 0x1ff) - 256);
                particle_data = NODE_BODY(particle);
                particle->position->z.w.i = (u16)((u16)motion->z.w.i +
                                                  (rand() & 0xf) - 8);
                particle_data->motion.target_x = motion->x.v;
                particle_data->motion.target_y = motion->y.v;
                particle_data->motion.target_z = motion->z.v;
                particle_data->motion.vel_x = motion->velocity_x.v;
                particle_data->motion.vel_y = motion->velocity_y.v;
                particle_data->motion.vel_z = motion->velocity_z.v;
                particle_data->motion.ticks_left = effect->ticks_left;

                render_data->scale_y = 4096;
                render_data->scale_x = 4096;
                render_data->tpage_abr = 32;
                flags = render_data->flags;
                render_data->color.word = 0x101010;
                render_data->frame_entry = template_data;
                render_data->flags = flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                tpl = render_data->frame_entry;
                render_data->source = tpl->source;
                render_data->frame_index = 0;
                render_data->frame_ticks = 0;
                particle_data->motion.owner = effect;
                particle_data->state = 0;
            }
            distance--;
        }
    }

    mode = effect->spell.phase;
    switch (mode) {
    case 0:
    {
        void *target;
        s32 delta_x;
        s32 abs_y;
        if ((*effect->spell.context & 0x80) != 0) {
            s32 velocity_z;
            s32 travel_frames;

            if (resolve_record_orientation_or_fallback(actor_header->sprite->source, actor_header->sprite, &offset, 0) == 0) {
                offset.vy = 0;
                offset.vx = 0;
                offset.vz = (actor_data->flags & SPRITE_OFFSCREEN) ? -48 : 0;
            }
            target = scan_actor_along_heading(actor, actor_data->tile_x, actor_data->tile_y, actor->facing,
                                   (s16)get_spell_range(36));
            actor->target = target;
            if (target == 0) {
                actor->target_tile_x = actor_data->tile_x;
                actor->target_tile_y = actor_data->tile_y;
            } else {
                render_data = NODE_HEADER(target)->sprite;
                if ((render_data->flags & SPRITE_OFFSCREEN) != 0) {
                    if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
                        effect->spell.phase = 240;
                        return;
                    }
                }
                actor->target_tile_x = render_data->tile_x;
                actor->target_tile_y = render_data->tile_y;
            }
            motion->x.v = actor_header->position->x.v + ((s32)offset.vx << 16);
            motion->y.v = actor_header->position->y.v + ((s32)offset.vy << 16);
            motion->z.v = actor_header->position->z.v + ((s32)offset.vz << 16);
            register_node(NODE_HEADER(effect), project_linked_vertical_point_quads);
            delta_x = actor->target_tile_x;
            delta_y = actor_data->tile_x;
            abs_y = actor_data->tile_y;
            delta_x -= delta_y;
            delta_y = actor->target_tile_y;
            distance = abs(delta_x);
            delta_y -= abs_y;
            abs_y = abs(delta_y);
            if (distance < abs_y)
                distance = abs_y;
            if (distance < 4)
                distance = 4;
            frames = distance << 2;
            effect->ticks_left = frames;
            abs_y = actor->target_tile_x;
            delta_x = motion->x.w.i;
            abs_y <<= 6;
            distance = abs_y + 32;
            frames = (s16)frames;
            delta_x = distance - delta_x;
            delta_x /= frames;
            velocity_y = actor->target_tile_y;
            velocity_y <<= 6;
            abs_y = velocity_y + 32;
            velocity_y = motion->y.w.i;
            state = delta_x << 16;
            motion->velocity_x.v = state;
            delta_x = effect->ticks_left;
            velocity_y = abs_y - velocity_y;
            velocity_y /= delta_x;
            motion->velocity_y.v = velocity_y << 16;
            tile_x = (actor->target_tile_x << 6) & 0xffc0;
            tile_y = (actor->target_tile_y << 6) & 0xffc0;
            distance = (s16)sample_terrain_surface_height(tile_x, tile_y, actor_header->position->z.w.i - 48) - 192;
            velocity_z = motion->z.w.i;
            travel_frames = effect->ticks_left;
            velocity_z = (distance - velocity_z) / travel_frames;
            motion->velocity_z.v = velocity_z << 16;
            effect->frame = 0;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase++;
            return;
        }
        break;
    }

    case 1:
    {
        s16 frame_counter;
        if (effect->ticks_left >= 0) {
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
        }
        frame_counter = effect->frame + 1;
        effect->frame = (u16)frame_counter;
        if (frame_counter >= 8) {
            effect->frame = 4;
        }
        if (effect->ticks_left <= 0 && (s16)effect->frame == 7) {
            effect->ticks_left = 8;
            effect->spell.phase++;
            return;
        }
        break;
    }

    case 2:
    {
        u16 frame_counter = effect->frame + 1;
        effect->frame = frame_counter;
        if (effect->ticks_left == mode) {
            if (actor->target != 0) {
                particle = allocate_list_node(770, &scene_object_list_anchor.next);
                if (particle != 0) {
                    s32 coordinate;

                    register_node(particle, directional_particle_node_callback);
                    particle->update_callback = directional_particle_callback;
                    coordinate = actor->target_tile_x;
                    particle_data = NODE_BODY(particle);
                    ((DirectionalActorEffectBody *)particle_data)->x = coordinate << 6;
                    coordinate = actor->target_tile_y;
                    ((DirectionalActorEffectBody *)particle_data)->y = coordinate << 6;
                    ((DirectionalActorEffectBody *)particle_data)->z = motion->z.w.i;
                    ((DirectionalActorEffectBody *)particle_data)->owner = effect;
                    ((DirectionalActorEffectBody *)particle_data)->state = 0;
                }
            }
        }
        if (effect->ticks_left <= 0) {
            if (actor->target != 0) {
                effect->spell.phase = 240;
                return;
            }
            unlink_node(NODE_HEADER(effect));
            effect->spell.phase = 255;
            return;
        }
        break;
    }

    case 240:
        unlink_node(NODE_HEADER(effect));
        effect->ticks_left = 10;
        initialize_timed_motion_step(8, 16);
        effect->spell.phase++;
        return;

    case 241:
        select_target_sprite_scale(actor->target, effect->ticks_left);
        if (effect->ticks_left == 6 && try_trigger_target_record_effect(actor->target, 4, actor) == 0 &&
            actor->target != 0) {
            try_apply_paralysis_effect(actor->target, current_spell_effect_variant == 255 ? 255 : 16, 4);
        }
        if (effect->ticks_left > 0)
            break;
        unlink_node(NODE_HEADER(effect));
        effect->spell.phase = 255;
        return;

    case 255:
    {
        s32 effect_flags;
        effect_flags = effect->child_flags;
        if ((effect_flags & 0x8000) != 0) {
            effect->child_flags = effect_flags & ~0x8000;
            return;
        } else {
            effect->ticks_left = 10;
            effect->spell.phase++;
            return;
        }
    }

    case 256:
        if (effect->ticks_left < 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        return;
    }
}
