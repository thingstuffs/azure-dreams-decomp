#include "engine/scene.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "shared/sprite_frame_state.h"
#include "shared/audio_commands.h"
#include "shared/object_node.h"
#include "shared/entity.h"
#include "dungeon/effect/spell_effect.h"
#include "shared/entity_height_offsets.h"
#include "common.h"
#include "shared/slus_callbacks.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "m2c_compat.h"
#include "shared/dungeon_moving_views.h"
#include "shared/object_links.h"
#include "dungeon/effect/motion.h"
#include "sdk/libc.h"
#include "sdk/libgpu.h"
#include "dungeon/system.h"

#include "dungeon/effect/particle/particle_update_flag.h"


#include "dungeon/effect/particle.h"
#include "dungeon/effect/screen.h"
#include "dungeon/actor.h"
#include "dungeon/effect/sprite.h"
#include "dungeon/effect/sprite_callbacks_api.h"
#include "dungeon/actor/value_adjustment.h"
#include "engine/node/registration.h"
#include "shared/actor_property_flags.h"
#include "shared/direction.h"
#include "shared/monster_ids.h"

/* spell.phase of the spell with the mirrored sprites. */
enum MirroredSpellPhase {
    MIRRORED_SPELL_BEGIN = 0,
    MIRRORED_SPELL_AT_CASTER = 1, /* stay at the caster until it lets the spell go, then aim */
    /* Fly to the target and hold it unless it is a wall or rock monster. Without a target, finish at a floor gap or
     * when flight time runs out. */
    MIRRORED_SPELL_FLY = 2,
    MIRRORED_SPELL_CAPTURE = 3, /* draw the target into two images, create the sprites after four ticks */
    MIRRORED_SPELL_TURN = 4, /* turn at the target for 100 ticks */
    MIRRORED_SPELL_ADJUST = 5, /* wait for the end of the fade, then try to halve the target's attack */
    MIRRORED_SPELL_RELEASE = 6, /* after 31 ticks let the target move again */
    MIRRORED_SPELL_FINISH = 8, /* wait until no part was updated, then remove */
};

static __inline__ void turn_ladown_sprite(SpriteFrameState *sprite) {
    sprite->angle_z += 0x190;
    if (sprite->angle_z > ANGLE_FULL_TURN) {
        sprite->angle_z -= ANGLE_FULL_TURN;
    }
}

#define PLACE_LADOWN_CHILD(child, dest, caster, target_pos) { \
    (child)->bob_phase = BOB_NEXT_UP; \
    (child)->unk_0C = 0; \
    (target_pos) = NODE_HEADER((caster)->creature.target)->position; \
    (dest)->x.v = (target_pos)->x.v; \
    (dest)->y.v = (target_pos)->y.v; \
    (dest)->z.v = (target_pos)->z.v; \
}

static __inline__ s32 ladown_brightness(ParticleCleanupWork *effect)
{
    s32 elapsed_tick = effect->initial_ticks - effect->flight_ticks + 1;

    return elapsed_tick * elapsed_tick * 0x6C / effect->ticks_squared + 0x14;
}

/* Run LaDown's mirrored flight and target capture. After the fade, try to halve the target's attack, then release
 * it and wait for the effects to finish. */
void update_ladown_spell(ParticleCleanupWork *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    SpritePartTexture *source_part;
    s32 part_tpage;
    SVECTOR offset;
    ActorRecord *parent = effect->spell.caster;
    RECT texture_rect = tiled_fade_sprite_clip_rect;
    SignedPair16 draw_origin;
    SignedPair16 direction_steps[DIRECTION_COUNT] = {
        { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 }
    };
    s32 hidden_flags;
    ActorRecord *follow_target;
    s32 trail_index;
    s32 impact_particle;
    s32 tile_distance;
    s16 cleanup_tick;
    s16 hit_tick;
    u16 old_cleanup_tick;
    u16 parent_height;
    s8 flight_ticks;
    s32 origin_tile;
    SpriteFrameState *origin;
    SpriteFrameState *parent_sprite;
    ObjectPosition *target_position;
    ObjectNodeHeader *parent_object;
    SpriteFrameState *still_sprite;
    SpriteFrameState *child_sprite;
    ParticleCleanupEffectBody *child_effect;
    ObjectPosition *parent_position;
    ObjectNodeHeader *animated_node;
    ObjectNodeHeader *fade_node;
    ObjectNodeHeader *still_node;
    ObjectNodeHeader *bobbing_node;
    SpriteFrameState *target_sprite;
    ObjectPosition *still_pos;
    ObjectPosition *bobbing_pos;
    ObjectPosition *animated_pos;
    ObjectPosition *fade_pos;
    ActorRecord *flight_target;
    ActorRecord *impact_target;
    s16 phase = effect->spell.phase;

    parent_object = NODE_HEADER(parent);
    parent_position = parent_object->position;
    switch (phase) {
    case MIRRORED_SPELL_BEGIN:
        sprite->color.word = COLOR_NEUTRAL;
        effect->sprite_data = particle_cleanup_main_sprite_command;
        sprite->source = &effect->sprite_data;
        particle_update_flag = 1;
        effect->direction = FACING_DIRECTION(parent->creature.facing);
        effect->spell.phase++;
    /* fallthrough */
    case MIRRORED_SPELL_AT_CASTER:
        parent_sprite = parent_object->sprite;
        if (get_sprite_attachment_offset(parent_sprite->source, parent_sprite, &offset, 0) == 0
            && !(parent_object->sprite->flags & SPRITE_OFFSCREEN)) {
            return;
        }
        motion->x.w.i = parent_position->x.w.i;
        motion->y.w.i = parent_position->y.w.i;
        parent_height = parent_position->z.w.i;
        motion->z.w.i = parent_height;
        if (!(parent_object->sprite->flags & SPRITE_OFFSCREEN)) {
            motion->x.w.i += offset.vx;
            motion->y.w.i += offset.vy;
            motion->z.w.i += offset.vz;
        } else {
            motion->z.w.i = parent_height - 0x40;
        }
        if (!(effect->flags & 4)) {
            register_node(NODE_HEADER(effect), project_sprite_chain);
            sprite->tpage_abr = BLEND_ADD_QUARTER;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0x14;
            sprite->scale_x = sprite->scale_y = ONE;
            sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            effect->flags |= 4;
        }
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            return;
        }
        flight_target = parent->creature.target;
        if (flight_target != NULL) {
            target_position = NODE_HEADER(flight_target)->position;
            effect->target_height = (target_position->z.w.i
                - (entity_height_offsets[flight_target->creature.species] + 0x40));
            origin = NODE_HEADER(parent)->sprite;
            effect->next_tile_x = origin->tile_x + dir_step_x[effect->direction];
            effect->next_tile_y = origin->tile_y + dir_step_y[effect->direction];
            tile_distance = parent->creature.target_tile_x;
            origin_tile = origin->tile_x;
            if (tile_distance != origin_tile) {
                tile_distance -= origin_tile;
            } else {
                tile_distance = parent->creature.target_tile_y;
                origin_tile = origin->tile_y;
                tile_distance -= origin_tile;
            }
            tile_distance = abs(tile_distance);
            effect->flight_ticks = (tile_distance * 2) - 1;
        } else {
            effect->target_height = parent->creature.ground_height - 0x50;
            effect->flight_ticks = 0x20;
        }
        motion->velocity_x.v = (direction_steps[effect->direction].x << 0x10);
        motion->velocity_y.v = (direction_steps[effect->direction].y
            << 0x10);
        motion->velocity_z.v = (((effect->target_height << 0x10)
            - motion->z.v) / effect->flight_ticks);
        flight_ticks = effect->flight_ticks;
        effect->timer = 0;
        effect->spell.phase++;
        effect->initial_ticks = effect->flight_ticks;
        effect->ticks_squared = flight_ticks * flight_ticks;
        create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
        return;
    case MIRRORED_SPELL_FLY:
        for (trail_index = 0; trail_index < 4; trail_index++) {
            spawn_jittered_child_effect(NODE_HEADER(effect), effect->direction, 0x2020E0, (rand() & 0xFF) | 0x80,
                0, 0, 0);
        }
        turn_ladown_sprite(sprite);
        sprite->color.c.r = ladown_brightness(effect);
        sprite->color.c.g = ladown_brightness(effect);
        sprite->color.c.b = ladown_brightness(effect);
        if (is_over_floor_gap_without_target(motion->x.w.i, motion->y.w.i, motion->z.w.i, parent->creature.target) != 0) {
            effect->spell.phase = MIRRORED_SPELL_FINISH;
            effect->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            return;
        }
        effect->flight_ticks--;
        if (effect->flight_ticks <= 0) {
            if (parent->creature.target != NULL) {
                effect->spell.phase = MIRRORED_SPELL_CAPTURE;
                effect->timer = 0;
                play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
                impact_target = parent->creature.target;
                target_sprite = NODE_HEADER(impact_target)->sprite;
                if (impact_target->creature.species < MONSTER_WALL_OF_FIRE || impact_target->creature.species > MONSTER_ROCK) {
                    target_sprite->flags |= SPRITE_ANIM_PAUSED;
                    parent->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                }
                target_position = NODE_HEADER(parent->creature.target)->position;
                motion->x.w.i = target_position->x.w.i;
                motion->y.w.i = target_position->y.w.i;
                motion->z.w.i = effect->target_height;
                create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
                return;
            }
            effect->spell.phase = MIRRORED_SPELL_FINISH;
            effect->timer = 0;
            sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = 0;
            create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
            return;
        }
        motion->x.v += motion->velocity_x.v;
        motion->y.v += motion->velocity_y.v;
        motion->z.v += motion->velocity_z.v;
        create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
        return;
    case MIRRORED_SPELL_CAPTURE:
    {
        s32 rect_width;
        RECT *rect_start;
        SignedPair16 *capture_center;
        s32 center_x;
        s32 rect_height;
        s32 rect_left;
        turn_ladown_sprite(sprite);
        create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
        hit_tick = ++effect->timer;
        if (hit_tick == 1) {
            rect_start = &texture_rect;
            capture_center = &draw_origin;
            rect_left = 0x340;
            texture_rect.x = rect_left;
            texture_rect.y = 0x154;
            texture_rect.w = 0x60;
            rect_height = 0x54;
            center_x = 0x370;
            texture_rect.h = rect_height;
            draw_origin.x = center_x;
            draw_origin.y = 0x19A;
            draw_transformed_sprite_with_clip_rect(parent->creature.target, rect_start, capture_center,
                                                   CLIP_CLEAR_BACKGROUND, hit_tick);
            texture_rect.x = rect_left;
            texture_rect.y = 0x1A8;
            rect_width = 0x60;
            texture_rect.w = rect_width;
            texture_rect.h = rect_height;
            draw_origin.x = center_x;
            draw_origin.y = 0x1EF;
            draw_transformed_sprite_with_clip_rect(parent->creature.target, rect_start, capture_center,
                                                   CLIP_CLEAR_BACKGROUND, hit_tick);
        }
        if (effect->timer != 4) {
            return;
        }
        still_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(still_node);
        if (still_node != NULL) {
            child_effect->timer = 0x78;
            still_node->update_callback = expire_effect_at_unit_scale;
            register_node(still_node, project_sprite_chain);
            still_sprite = still_node->sprite;
            still_sprite->depth_bias = 0;
            still_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            still_sprite->tpage_abr = BLEND_SUBTRACT;
            hidden_flags = still_sprite->flags | SPRITE_HIDDEN;
            still_sprite->flags = hidden_flags;
            still_pos = still_node->position;
            PLACE_LADOWN_CHILD(child_effect, still_pos, parent, target_position);
            still_sprite = still_node->sprite;
            still_sprite->scale_y = still_sprite->scale_x = 0x1004;
            still_sprite->offset_y = ((0
                - entity_height_offsets[parent->creature.target->creature.species]) / 2);
            still_sprite->color.c.r = still_sprite->color.c.g = still_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_still_child_command;
            still_sprite->source = &child_effect->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_SUBTRACT, 0x340, 0x154);
            source_part = still_sprite->source;
            source_part->tpage = part_tpage;
        }
        bobbing_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(bobbing_node);
        if (bobbing_node != NULL) {
            child_effect->timer = 0x78;
            bobbing_node->update_callback = &bob_substitute_sprite_over_target;
            register_node(bobbing_node, project_sprite_chain);
            child_sprite = bobbing_node->sprite;
            child_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_sprite->tpage_abr = BLEND_ADD;
            child_sprite->flags |= SPRITE_HIDDEN;
            child_effect->owner = parent;
            follow_target = parent->creature.target;
            child_effect->spawner = effect;
            child_effect->target = follow_target;
            child_sprite->depth_bias = 0;
            bobbing_pos = bobbing_node->position;
            PLACE_LADOWN_CHILD(child_effect, bobbing_pos, parent, target_position);
            child_sprite = bobbing_node->sprite;
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_bobbing_child_command;
            child_sprite->source = &child_effect->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 0x340, 0x1A8);
            source_part = child_sprite->source;
            source_part->tpage = part_tpage;
        }
        animated_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(animated_node);
        if (animated_node != NULL) {
            child_effect->timer = 0x78;
            animated_node->update_callback = update_eight_frame_animation_effect;
            register_node(animated_node, project_sprite_chain);
            child_sprite = animated_node->sprite;
            child_sprite->depth_bias = 0;
            child_sprite->flags = child_sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            child_sprite->tpage_abr = BLEND_ADD;
            hidden_flags = child_sprite->flags | SPRITE_HIDDEN;
            child_sprite->flags = hidden_flags;
            animated_pos = animated_node->position;
            PLACE_LADOWN_CHILD(child_effect, animated_pos, parent, target_position);
            child_sprite = animated_node->sprite;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_sprite->scale_x = child_sprite->scale_y = 0;
            child_effect->part = particle_cleanup_animated_child_command;
            child_sprite->source = &child_effect->part;
        }
        fade_node = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(fade_node);
        if (fade_node != NULL) {
            child_effect->owner = parent;
            child_effect->target = parent->creature.target;
            child_effect->spawner = effect;
            child_effect->still_child = NODE_BODY(still_node);
            child_effect->animated_child = NODE_BODY(animated_node);
            child_effect->bobbing_child = NODE_BODY(bobbing_node);
            fade_node->update_callback = &update_tiled_fade_effect;
            register_node(fade_node, project_sprite_chain);
            child_sprite = fade_node->sprite;
            child_sprite->depth_bias = 0;
            child_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            child_sprite->tpage_abr = BLEND_ADD;
            hidden_flags = child_sprite->flags | SPRITE_HIDDEN;
            child_sprite->flags = hidden_flags;
            fade_pos = fade_node->position;
            PLACE_LADOWN_CHILD(child_effect, fade_pos, parent, target_position);
            child_sprite = fade_node->sprite;
            child_sprite->scale_x = child_sprite->scale_y = ONE;
            child_sprite->color.c.r = child_sprite->color.c.g = child_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_tiled_fade_command;
            child_sprite->source = &child_effect->part;
        }
        if (effect->timer != 4) {
            return;
        }
        effect->spell.phase = MIRRORED_SPELL_TURN;
        effect->timer = 0;
        effect->fade_done = 0;
        return;
    }
    case MIRRORED_SPELL_TURN:
        effect->timer++;
        for (impact_particle = 0; impact_particle < 3; impact_particle++) {
            spawn_jittered_child_effect(NODE_HEADER(effect), effect->direction, 0x2020E0, (rand() & 0xFF) | 0x80,
                0, 0, 0);
        }
        turn_ladown_sprite(sprite);
        if (effect->timer >= 0x51) {
            sprite->color.c.r = ((0x64 - effect->timer) << 7) / 20;
            sprite->color.c.g = ((0x64 - effect->timer) << 7) / 20;
            sprite->color.c.b = ((0x64 - effect->timer) << 7) / 20;
        }
        create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
        if (effect->timer < 0x64) {
            return;
        }
        effect->timer = 0;
        effect->spell.phase++;
        return;
    case MIRRORED_SPELL_ADJUST:
        if (effect->fade_done == 0) {
            return;
        }
        try_halve_actor_attack(parent->creature.target,
            current_spell_effect_variant != SPELL_VARIANT_MAGIC_BALL ? effect->spell.variant :
                SPELL_VARIANT_MAGIC_BALL, parent);
        effect->timer = 0;
        effect->spell.phase++;
        return;
    case MIRRORED_SPELL_RELEASE:
        effect->timer++;
        if (effect->timer < 0x1F) {
            return;
        }
        (NODE_HEADER(parent->creature.target)->sprite)->flags &= ~SPRITE_ANIM_PAUSED;
        parent->creature.target->creature.property_flags &= ~ACTOR_MOTION_HELD;
        effect->spell.phase = MIRRORED_SPELL_FINISH;
        effect->timer = 0x1E;
        return;
    case MIRRORED_SPELL_FINISH:
        old_cleanup_tick = effect->timer;
        cleanup_tick = old_cleanup_tick + 1;
        effect->timer = cleanup_tick;
        if (cleanup_tick < 0x1F) {
            return;
        }
        effect->timer = old_cleanup_tick;
        if (particle_update_flag == 0) {
            g_dungeon_status.active_actor = 0;
            NODE_MARK_REMOVE(effect);
            return;
        }
        particle_update_flag = 0;
        return;
    default:
        return;
    }
}
