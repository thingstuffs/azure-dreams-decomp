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
#include "dungeon/spell/lobind.h"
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
    AIMED_PARALYSIS_WAIT_RELEASE = 0, /* wait until the caster lets the spell go, then aim at the first actor ahead,
                                       * or at the caster's own tile if there is none */
    AIMED_PARALYSIS_FLY = 1, /* fly to the target tile, then wait for frame 7 */
    AIMED_PARALYSIS_ARRIVE = 2, /* eight ticks at the target tile, near the end create the particle; without a target go to WAIT_PARTS */
    AIMED_PARALYSIS_BEGIN_HIT = 240, /* start the hit; also when the projectile and the target are off screen */
    AIMED_PARALYSIS_HIT = 241, /* ten ticks: try to paralyse the target when six are left, then squash and stretch it
                                * and set its size back */
    AIMED_PARALYSIS_WAIT_PARTS = 255, /* wait until no part was updated */
    AIMED_PARALYSIS_FINISH = 256, /* wait ten ticks, then remove the effect */
};

/* Moves a particle effect to a directional target, animates its impact, and attempts the target status
   effect. */
void update_lobind_spell(DirectionalEffectWork *effect, ObjectPosition *position, SpriteFrameState *sprite) {
    s32 mode;
    ActorRecord *actor;
    SpriteFrameState *caster_sprite;
    ObjectNodeHeader *actor_header;
    ObjectNodeHeader *particle;
    SpriteFrameState *render_data;
    DirectionalTrailBody *trail_body;
    DirectionalActorEffectBody *spark;
    s32 count;
    s32 phase_count_or_velocity_x;
    s32 sample_x;
    s32 sample_y;
    s32 index_tiles_or_target_coord;
    SVECTOR offset;
    s32 ticks_left;
    s32 delta_y;
    s32 frames;
    s32 velocity_y;
    void (*trail_update)() = move_effect_toward_target;
    SpriteSourceEntry *template_data = fading_sprite_entries;

    actor = effect->spell.caster;
    ticks_left = (u16)effect->ticks_left;
    phase_count_or_velocity_x = effect->spell.phase;
    count = ticks_left - 1;
    caster_sprite = NODE_HEADER(actor)->sprite;
    actor_header = NODE_HEADER(actor);

    effect->ticks_left = count;
    if (phase_count_or_velocity_x > 0) {
        actor = effect->spell.caster;
        switch (phase_count_or_velocity_x) {
        case AIMED_PARALYSIS_FLY:
            ticks_left = (s16)count;
            phase_count_or_velocity_x = 20;
            count = phase_count_or_velocity_x - ticks_left;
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
        index_tiles_or_target_coord = count;
        while (index_tiles_or_target_coord >= 0) {
            particle = alloc_list_node(NODE_WITH_ANIMATION | NODE_EVICTABLE, &scene_object_list_anchor.next);
            if (particle != NULL) {
                s16 sprite_flags;
                SpriteSourceEntry *tpl;

                register_node(particle, project_sprite_chain);
                render_data = particle->sprite;
                particle->update_callback = trail_update;
                particle->position->x.w.i = position->x.w.i +
                                            (rand() & 0x1ff) - 256;
                particle->position->y.w.i = position->y.w.i +
                                            (rand() & 0x1ff) - 256;
                trail_body = NODE_BODY(particle);
                particle->position->z.w.i = position->z.w.i +
                                            (rand() & 0xf) - 8;
                trail_body->motion.target_x = position->x.v;
                trail_body->motion.target_y = position->y.v;
                trail_body->motion.target_z = position->z.v;
                trail_body->motion.vel_x = position->velocity_x.v;
                trail_body->motion.vel_y = position->velocity_y.v;
                trail_body->motion.vel_z = position->velocity_z.v;
                trail_body->motion.ticks_left = effect->ticks_left;

                render_data->scale_x = render_data->scale_y = ONE;
                render_data->tpage_abr = BLEND_ADD;
                sprite_flags = render_data->flags;
                render_data->color.word = 0x101010;
                render_data->frame_entry = template_data;
                render_data->flags = sprite_flags | (SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS);
                tpl = render_data->frame_entry;
                render_data->source = tpl->source;
                render_data->frame_index = 0;
                render_data->frame_ticks = 0;
                trail_body->motion.owner = effect;
                trail_body->state = 0;
            }
            index_tiles_or_target_coord--;
        }
    }

    mode = effect->spell.phase;
    switch (mode) {
    case AIMED_PARALYSIS_WAIT_RELEASE: {
        void *target;
        s32 delta_x;
        s32 tile_y_gap_or_target_coord;
        if ((*effect->spell.context & ACTION_SPELL_RELEASED) != 0) {

            if (get_sprite_attachment_offset(actor_header->sprite->source, actor_header->sprite, &offset, 0) == NULL) {
                offset.vx = offset.vy = 0;
                offset.vz = (caster_sprite->flags & SPRITE_OFFSCREEN) ? -48 : 0;
            }
            target = scan_actor_along_heading(actor, caster_sprite->tile_x, caster_sprite->tile_y,
                                              actor->creature.facing, get_spell_range(SPELL_LOBIND));
            actor->creature.target = target;
            if (target == NULL) {
                actor->creature.target_tile_x = caster_sprite->tile_x;
                actor->creature.target_tile_y = caster_sprite->tile_y;
            } else {
                render_data = NODE_HEADER(target)->sprite;
                if ((render_data->flags & SPRITE_OFFSCREEN) && (sprite->flags & SPRITE_OFFSCREEN)) {
                    effect->spell.phase = AIMED_PARALYSIS_BEGIN_HIT;
                    return;
                }
                actor->creature.target_tile_x = render_data->tile_x;
                actor->creature.target_tile_y = render_data->tile_y;
            }
            position->x.v = actor_header->position->x.v + (offset.vx << 16);
            position->y.v = actor_header->position->y.v + (offset.vy << 16);
            position->z.v = actor_header->position->z.v + (offset.vz << 16);
            register_node(NODE_HEADER(effect), project_linked_vertical_point_quads);
            delta_x = actor->creature.target_tile_x;
            delta_y = caster_sprite->tile_x;
            tile_y_gap_or_target_coord = caster_sprite->tile_y;
            delta_x -= delta_y;
            delta_y = actor->creature.target_tile_y;
            index_tiles_or_target_coord = abs(delta_x);
            delta_y -= tile_y_gap_or_target_coord;
            tile_y_gap_or_target_coord = abs(delta_y);
            if (index_tiles_or_target_coord < tile_y_gap_or_target_coord)
                index_tiles_or_target_coord = tile_y_gap_or_target_coord;
            if (index_tiles_or_target_coord < 4)
                index_tiles_or_target_coord = 4;
            frames = index_tiles_or_target_coord << 2;
            effect->ticks_left = frames;
            tile_y_gap_or_target_coord = actor->creature.target_tile_x;
            delta_x = position->x.w.i; /* the place now, then the distance, then the step of one tick */
            tile_y_gap_or_target_coord <<= TILE_SHIFT;
            index_tiles_or_target_coord = tile_y_gap_or_target_coord + TILE_SIZE / 2;
            frames = (s16)frames;
            delta_x = index_tiles_or_target_coord - delta_x;
            delta_x /= frames;
            velocity_y = actor->creature.target_tile_y;
            velocity_y <<= TILE_SHIFT;
            tile_y_gap_or_target_coord = velocity_y + TILE_SIZE / 2;
            velocity_y = position->y.w.i;
            phase_count_or_velocity_x = delta_x << 16;
            position->velocity_x.v = phase_count_or_velocity_x;
            delta_x = effect->ticks_left;
            velocity_y = tile_y_gap_or_target_coord - velocity_y;
            velocity_y /= delta_x;
            position->velocity_y.v = velocity_y << 16;
            sample_x = tile_origin(actor->creature.target_tile_x);
            sample_y = tile_origin(actor->creature.target_tile_y);
            index_tiles_or_target_coord =
                sample_terrain_surface_height(sample_x, sample_y, actor_header->position->z.w.i - 48) - 192;
            position->velocity_z.v = ((index_tiles_or_target_coord - position->z.w.i) / effect->ticks_left) << 16;
            effect->frame = 0;
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
            effect->spell.phase++;
            return;
        }
        break;
    }

    case AIMED_PARALYSIS_FLY:
        if (effect->ticks_left >= 0) {
            position->x.v += position->velocity_x.v;
            position->y.v += position->velocity_y.v;
            position->z.v += position->velocity_z.v;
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

    case AIMED_PARALYSIS_ARRIVE: {
        u16 frame_counter = effect->frame + 1;
        effect->frame = frame_counter;
        if (effect->ticks_left == mode) {
            if (actor->creature.target != NULL) {
                particle =
                    alloc_list_node(NODE_ANIMATION | NODE_SPRITE | NODE_EVICTABLE, &scene_object_list_anchor.next);
                if (particle != NULL) {
                    s32 coordinate;

                    register_node(particle, directional_particle_node_callback);
                    particle->update_callback = directional_particle_callback;
                    coordinate = actor->creature.target_tile_x;
                    trail_body = NODE_BODY(particle);
                    spark = NODE_BODY(particle);
                    spark->x = coordinate << TILE_SHIFT;
                    coordinate = actor->creature.target_tile_y;
                    spark->y = coordinate << TILE_SHIFT;
                    spark->z = position->z.w.i;
                    spark->owner = effect;
                    spark->state = LOBIND_IMPACT_INIT;
                }
            }
        }
        if (effect->ticks_left <= 0) {
            if (actor->creature.target != NULL) {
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
        if (effect->ticks_left == 6 &&
            try_reflect_spell_with_mirror(actor->creature.target, ACTOR_ELEMENT_WIND, actor) == 0 &&
            actor->creature.target != NULL) {
            try_apply_paralysis_effect(actor->creature.target,
                                       current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL ? 255 : 16, 4);
        }
        if (effect->ticks_left > 0)
            break;
        unlink_node(NODE_HEADER(effect));
        effect->spell.phase = AIMED_PARALYSIS_WAIT_PARTS;
        return;

    case AIMED_PARALYSIS_WAIT_PARTS: {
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
            g_dungeon_status.active_actor = NULL;
            NODE_MARK_REMOVE(effect);
        }
        break;
    default:
        return;
    }
}
