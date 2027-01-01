#include "shared/audio_commands.h"
#include "dungeon/effect.h"
/* Draws two ellipses for Burning Blade, tints the target and sends sprites spiraling out. Waits for the parts to
 * finish fading. */
#include "dungeon/spell/burning_blade.h"
#include "dungeon/effect/screen/menu.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/tile_object.h"
#include "shared/record_ptrs.h"
#include "shared/object_flags.h"
#include "shared/dungeon_status.h"
#include "shared/dir_step.h"
#include "dungeon/effect/motion.h"
#include "shared/actor_status_flags.h"
#include "dungeon/level/movement_limits.h"
#include "dungeon/system.h"
#include "dungeon/level/terrain_surface_height_api.h"

/* The module's entry pointer, the first word of its read-only data. The switch table of the switch below
 * follows it, and then the code. */

void (*const burning_blade_entry)(TargetTintWork *, ObjectPosition *) = update_burning_blade_spell;

/* spell.phase of the spell. */
enum SpiralDarkeningPhase {
    SPIRAL_DARKENING_BEGIN = 0, /* draw the images and create the effect at the caster */
    SPIRAL_DARKENING_WAIT_RELEASE = 1, /* wait until the caster lets the spell go */
    SPIRAL_DARKENING_DELAY = 2, /* wait 18 ticks, then create the spirals */
    SPIRAL_DARKENING_DARKEN_TARGET = 3, /* darken the target for 33 ticks; with the player off screen go on at once */
    SPIRAL_DARKENING_WAIT_PARTS = 4, /* wait until no spiral is left, then remove */
};

/* Draws two ellipses and starts Burning Blade's arc and spirals. Darkens the player's target, restores its neutral
 * tint and waits for the parts to finish. */
void update_burning_blade_spell(TargetTintWork *effect, ObjectPosition *unused_position) {
    GpuRectBuffer upload_rect;
    s32 stage;
    ActorRecord *target;
    SpriteFrameState *target_sprite;
    ActorRecord *actor_state;
    u16 facing;
    ActorRecord *primary_actor;
    ActorRecord *player;
    ActorRecord **actor_slot;

    stage = effect->spell.phase;
    effect->elapsed++;
    switch (stage) {
    case SPIRAL_DARKENING_BEGIN:
        upload_rect.words[0] = RECT_WORD(832, 256);
        upload_rect.words[1] = RECT_WORD(32, 32);
        draw_textured_ellipse(&shared_effect_ellipse_parameters, &upload_rect, ELLIPSE_CLEAR_RECT, ELLIPSE_OPAQUE);
        upload_rect.words[0] = RECT_WORD(864, 256);
        draw_textured_ellipse(&directional_actor_effect_ellipse_parameters, &upload_rect, ELLIPSE_CLEAR_RECT,
                              ELLIPSE_OPAQUE);
        ((PlayerRecord *)primary_actor_record)->trail_sprite_source = directional_effect_sprite_data;
        create_arcing_sprite_with_trail(NODE_HEADER(effect->spell.caster), effect->spell.context, NULL, NULL);
        effect->spell.phase++;
    /* fallthrough */
    case SPIRAL_DARKENING_WAIT_RELEASE:
        actor_slot = &primary_actor_record;
        if (!(*effect->spell.context & ACTION_SPELL_RELEASED)) {
            break;
        }
        player = *actor_slot;
        effect->timer = 18;
        player->action_data.halves.high--;
        player->tail.player.attack_spell_id = effect->spell.spell_id;
        actor_state = *actor_slot;
        actor_state->tail.player.attack_spell_variant = effect->spell.variant;
        actor_state = *actor_slot;
        spiral_effect_stop_flag = 0;
        facing = actor_state->creature.facing;
        effect->spell.phase++;
        effect->facing = facing;
        break;
    case SPIRAL_DARKENING_DELAY:
        if (effect->timer == 8) {
            play_sound_if_enabled(AUDIO_PLAY_CD_CUE);
        }
        effect->timer--;
        if (effect->timer > 0) {
            break;
        }
        primary_actor = primary_actor_record;
        effect->timer = 32;
        create_spiral_spawner(NODE_HEADER(effect), effect->facing, effect->spell.variant,
                              primary_actor->creature.target);
        effect->spell.phase++;
        break;
    case SPIRAL_DARKENING_DARKEN_TARGET:
        target = primary_actor_record->creature.target;
        if (target != NULL) {
            target_sprite = NODE_HEADER(target)->sprite;
            target->creature.state_flags |= ACTOR_NO_STATUS_TINT;
            target_sprite->color.c.r -= 4;
            target_sprite->color.c.g -= 4;
            target_sprite->color.c.b -= 4;
            if (target_sprite->color.c.r < 0x20) {
                target_sprite->color.c.r = 0x20;
            }
            if (target_sprite->color.c.g < 0x20) {
                target_sprite->color.c.g = 0x20;
            }
            if (target_sprite->color.c.b < 0x20) {
                target_sprite->color.c.b = 0x20;
            }
        }
        if (!(reference_tile_object.flags & SPRITE_OFFSCREEN)) {
            effect->timer--;
            if (effect->timer >= 0) {
                break;
            }
        }
        target = dungeon_player_actor->actor.creature.target;
        if (target != NULL) {
            target_sprite = NODE_HEADER(target)->sprite;
            target_sprite->color.word = COLOR_NEUTRAL;
        }
        spiral_effect_stop_flag = 1;
        effect->spell.phase++;
        break;
    case SPIRAL_DARKENING_WAIT_PARTS:
        if ((s16)spiral_part_updates[0] != 0) {
            break;
        }
        g_dungeon_status.active_actor = NULL;
        g_dungeon_status.activity_counts.parts.pending_action_count--;
        NODE_MARK_REMOVE(effect);
    }
    spiral_part_updates[0] = 0;
}

/* Values of SpiralingBody.state. */
enum SpiralPartState {
    SPIRAL_PART_GROW = 0, /* The sprite rises in a widening spiral, growing and brightening as it goes */
    /* If the orbit timer expires first, coast at the last velocity until the stop signal arrives */
    SPIRAL_PART_COAST = 1,
    SPIRAL_PART_SCATTER_FADE = 2, /* Accelerate outward under gravity and dim by four per tick until removal */
    SPIRAL_PART_DONE = 3, /* The sprite finishes fading and awaits removal */
};

/* Circles a rising, growing sprite around its center; on the stop signal it flies outward, falls and fades out. */
void update_spiraling_effect_growth_and_fade(SpiralingBody *effect, ObjectPosition *position,
                                             SpriteFrameState *sprite) {
    s32 velocity_x;
    s32 velocity_y;
    s32 global_flags;
    u16 scale;
    u8 brightness;

    spiral_part_updates[0]++;

    if (spiral_effect_stop_flag != 0 && effect->state < SPIRAL_PART_SCATTER_FADE) {
        effect->velocity_x =
            rcos(effect->orbit_angle) *
            effect->radius * 8;
        effect->velocity_y =
            rsin(effect->orbit_angle) *
            effect->radius * 8;
        effect->state = SPIRAL_PART_SCATTER_FADE;
    }

    position->velocity_x.w.i = position->x.w.i;
    position->velocity_y.w.i = position->y.w.i;
    position->velocity_z.w.i = position->z.w.i;

    switch (effect->state) {
    case SPIRAL_PART_GROW:
        scale = sprite->scale_y;
        scale += (ONE - scale) / effect->frames_left;
        sprite->scale_x = sprite->scale_y = scale;
        if (scale >= 0x801) {
            sprite->scale_x = sprite->scale_y = ONE / 2;
        }

        brightness = sprite->color.c.b + 2;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        if (brightness >= 0x81) {
            sprite->color.word = COLOR_NEUTRAL;
        }

        position->x.v =
            (effect->center_x << 16) +
            rcos(effect->orbit_angle) *
                effect->radius * 8;
        position->y.v =
            (effect->center_y << 16) +
            rsin(effect->orbit_angle) *
                effect->radius * 8;

        effect->velocity_z -= 0x5000;
        effect->radius += 4;
        if (effect->radius >= 65) {
            effect->radius = 64;
        }

        effect->orbit_angle += 0x180;
        effect->frames_left--;
        if (effect->frames_left <= 0) {
            effect->state++;
        }

        break;
    case SPIRAL_PART_COAST:
        break;
    case SPIRAL_PART_SCATTER_FADE:
        velocity_x = effect->velocity_x;
        velocity_y = effect->velocity_y;
        effect->velocity_x = velocity_x + (velocity_x >> 1);
        effect->velocity_y = velocity_y + (velocity_y >> 1);
        effect->velocity_z += 0x10000;

        brightness = sprite->color.c.b - 4;
        sprite->color.c.r = sprite->color.c.g = sprite->color.c.b = brightness;
        if ((s8)brightness <= 0) {
            NODE_HEADER(effect)->flags |= NODE_REMOVE;
            global_flags = object_flag_block.flags | OBJECT_REMOVE_PENDING;
            effect->state++;
            object_flag_block.flags = global_flags;
            return;
        }

        break;
    }

    effect->frame_count++;
    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;
}

/* Spawn the spiraling effect unless the shared bank stop flag is set. The third argument is unused. The final
 * argument mirrors the direction and is kept in the spawned state. */
void spawn_spiral_effect(ObjectNodeHeader *anchor, s16 angle, s16 unused, ActorRecord *target, s32 mirrored) {
    ObjectNodeHeader *node;
    SpiralingBody *body;
    ObjectPosition *position;
    ObjectPosition *target_position;
    SpriteFrameState *sprite;
    s16 height;
    s32 coordinate;
    s32 coordinate_y;
    SpriteFrameState *origin;
    s32 direction;

    if (spiral_effect_stop_flag != 0) return;
    node = alloc_list_node(NODE_WITH_SPRITE | NODE_EVICTABLE, &anchor->next);
    if (node == NULL) return;
    node->update_callback = update_spiraling_effect_growth_and_fade;
    register_node(node, draw_linked_segment_aligned_quads);
    position = node->position;
    sprite = node->sprite;
    sprite->source = directional_effect_sprite_data;
    sprite->tpage_abr = BLEND_ADD;
    sprite->flags |= SPRITE_SET_SEMI_TRANS | SPRITE_SEMI_TRANS;
    body = NODE_BODY(node);
    body->start_angle = angle;
    if (mirrored != 0) body->start_angle = angle + ANGLE_HALF_TURN;
    body->orbit_angle = ANGLE_FULL_TURN - body->start_angle;
    if (target == NULL) {
        origin = &reference_tile_object;
        direction = FACING_DIRECTION(angle);
        coordinate = tile_center(origin->tile_x + dir_step_x[direction]);
        position->x.w.i = coordinate;
        body->center_x = coordinate;
        coordinate_y = tile_center(origin->tile_y + dir_step_y[direction]);
        position->y.w.i = coordinate_y;
        body->center_y = coordinate_y;
        body->center_z = position->z.w.i = primary_actor_record->creature.ground_height;
    } else {
        target_position = NODE_HEADER(target)->position;
        body->center_x = position->x.w.i = target_position->x.w.i;
        body->center_y = position->y.w.i = target_position->y.w.i;
        body->center_z = target_position->z.w.i;
        height = sample_terrain_surface_height(position->x.w.i, position->y.w.i, target_position->z.w.i);
        if (height > TERRAIN_NO_FLOOR) height = target_position->z.w.i;
        position->z.w.i = height;
    }
    body->target = target;
    body->frames_left = 64;
    body->mirrored = mirrored;
}

/* Each update starts two mirrored spirals at the player's target, or on the tile ahead. Removes itself when its time
 * runs out or the stop flag is set. */
void update_spiral_spawner(SpiralingEffectObjectBody *effect_state) {
    ObjectNodeHeader *object_addr;
    u16 *counter_base = spiral_part_updates;
    object_addr = NODE_HEADER(effect_state);
    spawn_spiral_effect(object_addr, effect_state->facing, effect_state->spell_variant,
                        primary_actor_record->creature.target, (counter_base[0]++, 0));
    spawn_spiral_effect(object_addr, effect_state->facing, effect_state->spell_variant,
                        primary_actor_record->creature.target, 1);
    effect_state->frames_left--;
    if ((effect_state->frames_left < 0) || (spiral_effect_stop_flag != 0)) {
        NODE_MARK_REMOVE(effect_state);
    }
}

/* Creates a spawner of spiral sprites for the target, with the facing and spell variant, set to run for 64 updates. */
void create_spiral_spawner(ObjectNodeHeader *parent, s16 facing, s16 spell_variant, ActorRecord *target) {
    ObjectNodeHeader *object;
    SpiralingEffectObjectBody *body;

    object = alloc_list_node(NODE_EVICTABLE, &parent->next);
    if (object != NULL) {
        object->update_callback = update_spiral_spawner;
        body = NODE_BODY(object);
        body->facing = facing;
        body->target = target;
        body->spell_variant = spell_variant;
        body->frames_left = 64;
    }
}
