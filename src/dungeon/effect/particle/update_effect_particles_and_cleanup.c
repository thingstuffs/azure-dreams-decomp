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
    MIRRORED_SPELL_FLY = 2, /* fly to the target and hold it; at a wall or without a target go to the end */
    MIRRORED_SPELL_CAPTURE = 3, /* draw the target into two images, create the sprites after four ticks */
    MIRRORED_SPELL_TURN = 4, /* turn at the target for 100 ticks */
    MIRRORED_SPELL_ADJUST = 5, /* wait for the end of the fade, then change a value of the target */
    MIRRORED_SPELL_RELEASE = 6, /* after 31 ticks let the target move again */
    MIRRORED_SPELL_FINISH = 8, /* wait until no part was updated, then remove */
};

/* Updates an effect's movement, particles, target effects, and cleanup state. */
void update_ladown_spell(ParticleCleanupWork *effect, ObjectPosition *motion, SpriteFrameState *sprite) {
    SpritePartTexture *source_part;
    s32 part_tpage;
    SVECTOR offset;
    ActorRecord *parent = effect->spell.caster;
    RECT texture_rect = tiled_fade_sprite_clip_rect;
    SignedPair16 center;
    SignedPair16 direction_steps[8] = {
        { 32, 0 }, { 32, 32 }, { 0, 32 }, { -32, 32 }, { -32, 0 }, { -32, -32 }, { 0, -32 }, { 32, -32 }
    };
    s32 state;
    ActorRecord *follow_target;
    s32 red_tick;
    s32 green_tick;
    s32 blue_tick;
    s32 launch_particle;
    s32 impact_particle;
    s32 tile_distance;
    u16 impact_angle;
    s16 cleanup_tick;
    u16 flight_angle;
    u16 hit_angle;
    s16 hit_tick;
    u16 old_hit_angle;
    u16 old_impact_angle;
    u16 old_cleanup_tick;
    u16 parent_height;
    u16 old_flight_angle;
    s8 flight_ticks;
    s32 origin_tile;
    SpriteFrameState *origin;
    SpriteFrameState *parent_sprite;
    ObjectPosition *target_pos_or_step;
    ObjectNodeHeader *parent_object;
    SpriteFrameState *first_sprite;
    SpriteFrameState *second_sprite;
    ParticleCleanupEffectBody *child_effect;
    ObjectPosition *parent_position;
    ObjectNodeHeader *third_object;
    ObjectNodeHeader *fourth_object;
    ObjectNodeHeader *first_object;
    ObjectNodeHeader *second_object;
    SpriteFrameState *target_hit_flags;
    ObjectPosition *first_position;
    ObjectPosition *second_position;
    ObjectPosition *third_position;
    ObjectPosition *fourth_position;
    ActorRecord *flight_target;
    ActorRecord *impact_target;

    state = effect->spell.phase;
    parent_object = NODE_HEADER(parent);
    parent_position = parent_object->position;
    switch (state) {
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
            target_pos_or_step = NODE_HEADER(flight_target)->position;
            effect->target_height = (target_pos_or_step->z.w.i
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
        for (launch_particle = 0; launch_particle < 4; launch_particle++) {
            spawn_jittered_child_effect(NODE_HEADER(effect), effect->direction, 0x2020E0, (rand() & 0xFF) | 0x80,
                0, 0, 0);
        }
        old_flight_angle = sprite->angle_z;
        flight_angle = old_flight_angle + 0x190;
        sprite->angle_z = flight_angle;
        if (flight_angle > ANGLE_FULL_TURN) {
            sprite->angle_z = old_flight_angle + 0x190 - ANGLE_FULL_TURN;
        }
        red_tick = (effect->initial_ticks - effect->flight_ticks) + 1;
        sprite->color.c.r =
            (((red_tick * red_tick * 0x6C) / effect->ticks_squared) + 0x14);
        green_tick = (effect->initial_ticks - effect->flight_ticks) + 1;
        sprite->color.c.g =
            (((green_tick * green_tick * 0x6C) / effect->ticks_squared) + 0x14);
        blue_tick = (effect->initial_ticks - effect->flight_ticks) + 1;
        sprite->color.c.b =
            (((blue_tick * blue_tick * 0x6C) / effect->ticks_squared) + 0x14);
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
                target_hit_flags = NODE_HEADER(impact_target)->sprite;
                if (impact_target->creature.species < MONSTER_WALL_OF_FIRE || impact_target->creature.species > MONSTER_ROCK) {
                    target_hit_flags->flags |= SPRITE_ANIM_PAUSED;
                    parent->creature.target->creature.property_flags |= ACTOR_MOTION_HELD;
                }
                target_pos_or_step = NODE_HEADER(parent->creature.target)->position;
                motion->x.w.i = target_pos_or_step->x.w.i;
                motion->y.w.i = target_pos_or_step->y.w.i;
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
        SignedPair16 *rect_end;
        s32 rect_right;
        s32 rect_height;
        s32 rect_left;
        old_hit_angle = sprite->angle_z;
        hit_angle = old_hit_angle + 0x190;
        sprite->angle_z = hit_angle;
        if (hit_angle > ANGLE_FULL_TURN) {
            sprite->angle_z = old_hit_angle + 0x190 - ANGLE_FULL_TURN;
        }
        create_owner_linked_mirrored_sprite(&effect->spell, motion, sprite);
        hit_tick = ++effect->timer;
        if (hit_tick == 1) {
            rect_start = &texture_rect;
            rect_end = &center;
            rect_left = 0x340;
            texture_rect.x = rect_left;
            texture_rect.y = 0x154;
            texture_rect.w = 0x60;
            rect_height = 0x54;
            rect_right = 0x370;
            texture_rect.h = rect_height;
            center.x = rect_right;
            center.y = 0x19A;
            draw_transformed_sprite_with_clip_rect(parent->creature.target, rect_start, rect_end, 1, hit_tick);
            texture_rect.x = rect_left;
            texture_rect.y = 0x1A8;
            rect_width = 0x60;
            texture_rect.w = rect_width;
            texture_rect.h = rect_height;
            center.x = rect_right;
            center.y = 0x1EF;
            draw_transformed_sprite_with_clip_rect(parent->creature.target, rect_start, rect_end, 1, hit_tick);
        }
        if (effect->timer != 4) {
            return;
        }
        first_object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(first_object);
        if (first_object != NULL) {
            child_effect->timer = 0x78;
            first_object->update_callback = expire_effect_at_unit_scale;
            register_node(first_object, project_sprite_chain);
            first_sprite = first_object->sprite;
            first_sprite->depth_bias = 0;
            first_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            first_sprite->tpage_abr = BLEND_SUBTRACT;
            state = first_sprite->flags | SPRITE_HIDDEN;
            first_sprite->flags = state;
            first_position = first_object->position;
            child_effect->bob_phase = 0;
            child_effect->unk_0C = 0;
            target_pos_or_step = NODE_HEADER(parent->creature.target)->position;
            first_position->x.v = target_pos_or_step->x.v;
            first_position->y.v = target_pos_or_step->y.v;
            first_position->z.v = target_pos_or_step->z.v;
            first_sprite = first_object->sprite;
            first_sprite->scale_y = first_sprite->scale_x = 0x1004;
            first_sprite->offset_y = ((0
                - entity_height_offsets[parent->creature.target->creature.species]) / 2);
            first_sprite->color.c.r = first_sprite->color.c.g = first_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_still_child_command;
            first_sprite->source = &child_effect->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_SUBTRACT, 0x340, 0x154);
            source_part = first_sprite->source;
            source_part->tpage = part_tpage;
        }
        second_object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(second_object);
        if (second_object != NULL) {
            child_effect->timer = 0x78;
            second_object->update_callback = &bob_substitute_sprite_over_target;
            register_node(second_object, project_sprite_chain);
            second_sprite = second_object->sprite;
            second_sprite->flags &= (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            second_sprite->tpage_abr = BLEND_ADD;
            second_sprite->flags |= SPRITE_HIDDEN;
            child_effect->owner = parent;
            follow_target = parent->creature.target;
            child_effect->spawner = effect;
            child_effect->target = follow_target;
            second_sprite->depth_bias = 0;
            second_position = second_object->position;
            child_effect->bob_phase = 0;
            child_effect->unk_0C = 0;
            target_pos_or_step = NODE_HEADER(parent->creature.target)->position;
            second_position->x.v = target_pos_or_step->x.v;
            second_position->y.v = target_pos_or_step->y.v;
            second_position->z.v = target_pos_or_step->z.v;
            second_sprite = second_object->sprite;
            second_sprite->scale_x = second_sprite->scale_y = ONE;
            second_sprite->color.c.r = second_sprite->color.c.g = second_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_bobbing_child_command;
            second_sprite->source = &child_effect->part;
            part_tpage = GetTPage(TEXTURE_16BIT, BLEND_RATE_ADD, 0x340, 0x1A8);
            source_part = second_sprite->source;
            source_part->tpage = part_tpage;
        }
        third_object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(third_object);
        if (third_object != NULL) {
            child_effect->timer = 0x78;
            third_object->update_callback = update_eight_frame_animation_effect;
            register_node(third_object, project_sprite_chain);
            second_sprite = third_object->sprite;
            second_sprite->depth_bias = 0;
            second_sprite->flags = second_sprite->flags & (~(SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS));
            second_sprite->tpage_abr = BLEND_ADD;
            state = second_sprite->flags | SPRITE_HIDDEN;
            second_sprite->flags = state;
            third_position = third_object->position;
            child_effect->bob_phase = 0;
            child_effect->unk_0C = 0;
            target_pos_or_step = NODE_HEADER(parent->creature.target)->position;
            third_position->x.v = target_pos_or_step->x.v;
            third_position->y.v = target_pos_or_step->y.v;
            third_position->z.v = target_pos_or_step->z.v;
            second_sprite = third_object->sprite;
            second_sprite->color.c.r = second_sprite->color.c.g = second_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            second_sprite->scale_x = second_sprite->scale_y = 0;
            child_effect->part = particle_cleanup_animated_child_command;
            second_sprite->source = &child_effect->part;
        }
        fourth_object = allocate_flagged_object_node(NODE_WITH_SPRITE | NODE_EVICTABLE);
        child_effect = NODE_BODY(fourth_object);
        if (fourth_object != NULL) {
            child_effect->owner = parent;
            child_effect->target = parent->creature.target;
            child_effect->spawner = effect;
            child_effect->still_child = NODE_BODY(first_object);
            child_effect->animated_child = NODE_BODY(third_object);
            child_effect->bobbing_child = NODE_BODY(second_object);
            fourth_object->update_callback = &update_tiled_fade_effect;
            register_node(fourth_object, project_sprite_chain);
            second_sprite = fourth_object->sprite;
            second_sprite->depth_bias = 0;
            second_sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
            second_sprite->tpage_abr = BLEND_ADD;
            state = second_sprite->flags | SPRITE_HIDDEN;
            second_sprite->flags = state;
            fourth_position = fourth_object->position;
            child_effect->bob_phase = 0;
            child_effect->unk_0C = 0;
            target_pos_or_step = NODE_HEADER(parent->creature.target)->position;
            fourth_position->x.v = target_pos_or_step->x.v;
            fourth_position->y.v = target_pos_or_step->y.v;
            fourth_position->z.v = target_pos_or_step->z.v;
            second_sprite = fourth_object->sprite;
            second_sprite->scale_x = second_sprite->scale_y = ONE;
            second_sprite->color.c.r = second_sprite->color.c.g = second_sprite->color.c.b = COLOR_NEUTRAL_LEVEL;
            child_effect->part = particle_cleanup_tiled_fade_command;
            second_sprite->source = &child_effect->part;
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
        old_impact_angle = sprite->angle_z;
        impact_angle = old_impact_angle + 0x190;
        sprite->angle_z = impact_angle;
        if (impact_angle > ANGLE_FULL_TURN) {
            sprite->angle_z = old_impact_angle + 0x190 - ANGLE_FULL_TURN;
        }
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
            current_spell_effect_variant != 0xFF ? effect->spell.variant : 0xFF, parent);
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
