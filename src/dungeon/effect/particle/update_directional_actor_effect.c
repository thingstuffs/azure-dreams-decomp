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
#include "dungeon/actor/ability_eligibility.h"
#include "dungeon/effect/motion/target.h"
#include "shared/actor_property_flags.h"
#include "dungeon/level/terrain_surface_height_api.h"
#include "shared/spell_ids.h"


/* SpellEffectHeader.phase of the paralysis spell that flies ahead of the caster. */
enum AimedParalysisPhase {
    AIMED_PARALYSIS_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead */
    AIMED_PARALYSIS_FLY = 1, /* fly to the target tile, then wait for frame 7 */
    AIMED_PARALYSIS_ARRIVE = 2, /* eight ticks at the target tile, near the end create the particle; without a target go to WAIT_PARTS */
    AIMED_PARALYSIS_BEGIN_HIT = 240, /* start the hit; also when the projectile and the target are off screen */
    AIMED_PARALYSIS_HIT = 241, /* change the size of the target for ten ticks, try to paralyse it when six are left */
    AIMED_PARALYSIS_WAIT_PARTS = 255, /* wait until no part was updated */
    AIMED_PARALYSIS_FINISH = 256, /* wait ten ticks, then remove the effect */
};

/* Moves a particle effect to a directional target, animates its impact, and attempts the target status
   effect. */
void update_lobind_spell(DirectionalEffectWork *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    s32 mode;
    ActorRecord *actor;
    SpriteFrameState *actor_data;
    ObjectNodeHeader *actor_header;
    ObjectNodeHeader *particle;
    SpriteFrameState *render_data;
    DirectionalTrailBody *particle_data;
    DirectionalActorEffectBody *spark;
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
    void (*spawn_callback)() = move_effect_toward_target;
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
        case AIMED_PARALYSIS_FLY:
            original_count = (s16)count;
            state = 20;
            count = state - original_count;
            break;
        case AIMED_PARALYSIS_ARRIVE:
            count = 8;
            break;
        case AIMED_PARALYSIS_BEGIN_HIT:
        case AIMED_PARALYSIS_HIT:
            count = 8;
            break;
        default:
            count = -1;
            break;
        }
        distance = count;
        while (distance >= 0) {
            particle = allocate_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != 0) {
                s16 flags;
                SpriteSourceEntry *tpl;

                register_node(particle, project_sprite_chain);
                render_data = particle->sprite;
                particle->update_callback = spawn_callback;
                particle->position->x.w.i = motion->x.w.i +
                                                 (rand() & 0x1ff) - 256;
                particle->position->y.w.i = motion->y.w.i +
                                                 (rand() & 0x1ff) - 256;
                particle_data = NODE_BODY(particle);
                particle->position->z.w.i = motion->z.w.i +
                                                  (rand() & 0xf) - 8;
                particle_data->motion.target_x = motion->x.v;
                particle_data->motion.target_y = motion->y.v;
                particle_data->motion.target_z = motion->z.v;
                particle_data->motion.vel_x = motion->velocity_x.v;
                particle_data->motion.vel_y = motion->velocity_y.v;
                particle_data->motion.vel_z = motion->velocity_z.v;
                particle_data->motion.ticks_left = effect->ticks_left;

                render_data->scale_x = render_data->scale_y = ONE;
                render_data->tpage_abr = BLEND_ADD;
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
    case AIMED_PARALYSIS_WAIT_RELEASE:
    {
        void *target;
        s32 delta_x;
        s32 abs_y;
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) != 0) {

            if (get_sprite_attachment_offset(actor_header->sprite->source, actor_header->sprite, &offset, 0) == 0) {
                offset.vx = offset.vy = 0;
                offset.vz = (actor_data->flags & SPRITE_OFFSCREEN) ? -48 : 0;
            }
            target = scan_actor_along_heading(actor, actor_data->tile_x, actor_data->tile_y, actor->creature.facing,
                                   get_spell_range(SPELL_LOBIND));
            actor->creature.target = target;
            if (target == 0) {
                actor->creature.target_tile_x = actor_data->tile_x;
                actor->creature.target_tile_y = actor_data->tile_y;
            } else {
                render_data = NODE_HEADER(target)->sprite;
                if ((render_data->flags & SPRITE_OFFSCREEN) != 0) {
                    if ((sprite->flags & SPRITE_OFFSCREEN) != 0) {
                        effect->spell.phase = AIMED_PARALYSIS_BEGIN_HIT;
                        return;
                    }
                }
                actor->creature.target_tile_x = render_data->tile_x;
                actor->creature.target_tile_y = render_data->tile_y;
            }
            motion->x.v = actor_header->position->x.v + (offset.vx << 16);
            motion->y.v = actor_header->position->y.v + (offset.vy << 16);
            motion->z.v = actor_header->position->z.v + (offset.vz << 16);
            register_node(NODE_HEADER(effect), project_linked_vertical_point_quads);
            delta_x = actor->creature.target_tile_x;
            delta_y = actor_data->tile_x;
            abs_y = actor_data->tile_y;
            delta_x -= delta_y;
            delta_y = actor->creature.target_tile_y;
            distance = abs(delta_x);
            delta_y -= abs_y;
            abs_y = abs(delta_y);
            if (distance < abs_y)
                distance = abs_y;
            if (distance < 4)
                distance = 4;
            frames = distance << 2;
            effect->ticks_left = frames;
            abs_y = actor->creature.target_tile_x;
            delta_x = motion->x.w.i;
            abs_y <<= TILE_SHIFT;
            distance = abs_y + TILE_SIZE / 2;
            frames = (s16)frames;
            delta_x = distance - delta_x;
            delta_x /= frames;
            velocity_y = actor->creature.target_tile_y;
            velocity_y <<= TILE_SHIFT;
            abs_y = velocity_y + TILE_SIZE / 2;
            velocity_y = motion->y.w.i;
            state = delta_x << 16;
            motion->velocity_x.v = state;
            delta_x = effect->ticks_left;
            velocity_y = abs_y - velocity_y;
            velocity_y /= delta_x;
            motion->velocity_y.v = velocity_y << 16;
            tile_x = tile_origin(actor->creature.target_tile_x) & 0xffc0;
            tile_y = tile_origin(actor->creature.target_tile_y) & 0xffc0;
            distance = sample_terrain_surface_height(tile_x, tile_y, actor_header->position->z.w.i - 48) - 192;
            motion->velocity_z.v = ((distance - motion->z.w.i) / effect->ticks_left) << 16;
            effect->frame = 0;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase++;
            return;
        }
        break;
    }

    case AIMED_PARALYSIS_FLY:
    {
        if (effect->ticks_left >= 0) {
            motion->x.v += motion->velocity_x.v;
            motion->y.v += motion->velocity_y.v;
            motion->z.v += motion->velocity_z.v;
        }
        effect->frame++;
        if (effect->frame >= 8) {
            effect->frame = 4;
        }
        if (effect->ticks_left <= 0 && effect->frame == 7) {
            effect->ticks_left = 8;
            effect->spell.phase++;
            return;
        }
        break;
    }

    case AIMED_PARALYSIS_ARRIVE:
    {
        u16 frame_counter = effect->frame + 1;
        effect->frame = frame_counter;
        if (effect->ticks_left == mode) {
            if (actor->creature.target != 0) {
                particle = allocate_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != 0) {
                    s32 coordinate;

                    register_node(particle, directional_particle_node_callback);
                    particle->update_callback = directional_particle_callback;
                    coordinate = actor->creature.target_tile_x;
                    particle_data = NODE_BODY(particle);
                    spark = NODE_BODY(particle);
                    spark->x = coordinate << TILE_SHIFT;
                    coordinate = actor->creature.target_tile_y;
                    spark->y = coordinate << TILE_SHIFT;
                    spark->z = motion->z.w.i;
                    spark->owner = effect;
                    spark->state = 0;
                }
            }
        }
        if (effect->ticks_left <= 0) {
            if (actor->creature.target != 0) {
                effect->spell.phase = AIMED_PARALYSIS_BEGIN_HIT;
                return;
            }
            unlink_node(NODE_HEADER(effect));
            effect->spell.phase = AIMED_PARALYSIS_WAIT_PARTS;
            return;
        }
        break;
    }

    case AIMED_PARALYSIS_BEGIN_HIT:
        unlink_node(NODE_HEADER(effect));
        effect->ticks_left = 10;
        start_camera_shake(8, 16);
        effect->spell.phase++;
        return;

    case AIMED_PARALYSIS_HIT:
        select_target_sprite_scale(actor->creature.target, effect->ticks_left);
        if (effect->ticks_left == 6 && try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_WIND, actor) == 0 &&
            actor->creature.target != 0) {
            try_apply_paralysis_effect(actor->creature.target, current_spell_effect_variant == 255 ? 255 : 16, 4);
        }
        if (effect->ticks_left > 0)
            break;
        unlink_node(NODE_HEADER(effect));
        effect->spell.phase = AIMED_PARALYSIS_WAIT_PARTS;
        return;

    case AIMED_PARALYSIS_WAIT_PARTS:
    {
        s32 effect_flags;
        effect_flags = effect->child_flags;
        if ((effect_flags & SPELL_PART_ALIVE) != 0) {
            effect->child_flags = effect_flags & ~SPELL_PART_ALIVE;
            return;
        } else {
            effect->ticks_left = 10;
            effect->spell.phase++;
            return;
        }
    }

    case AIMED_PARALYSIS_FINISH:
        if (effect->ticks_left < 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        return;
    }
}
