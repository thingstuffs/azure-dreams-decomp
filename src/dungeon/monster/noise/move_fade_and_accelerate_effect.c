#include "dungeon/actor/actor_page.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Noise actor creation and randomized moving, fading effects. */
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/effect/mesh.h"
#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"

/* Move and fade the effect, apply vertical acceleration, and flag it when its lifetime ends. */
void move_fade_and_accelerate_effect(NoiseDriftingPointBody *effect, ObjectPosition *position) {
    s16 life_left;
    s32 red;
    s32 green;
    s32 blue;
    s32 color_product;

    position->x.v += effect->velocity_x;
    position->y.v += effect->velocity_y;
    position->z.v += effect->velocity_z;

    color_product = effect->base_color.c.r * effect->remaining;
    red = color_product / effect->duration;
    effect->current_color.c.r = red;
    color_product = effect->base_color.c.g * effect->remaining;
    green = color_product / effect->duration;
    effect->current_color.c.g = green;
    color_product = effect->base_color.c.b * effect->remaining;
    blue = color_product / effect->duration;

    effect->velocity_z += effect->acceleration_z;
    life_left = --effect->remaining;
    effect->current_color.c.b = blue;
    effect->output_color = effect->current_color.word;

    if (life_left <= 0) {
        NODE_MARK_REMOVE(effect);
    }
}

/* Creates an offset Noise particle with randomized velocity, a two-step X/Y displacement, and copied
 * effect parameters. */
void spawn_random_velocity_offset_effect(ObjectNodeHeader *parent, s16 effect_id, s32 color, s32 unused, s16 x_offset,
                                         s16 y_offset, s16 z_offset) {
    ObjectPosition *position_x;
    ObjectPosition *position_y;
    NoiseDriftingPointBody *effect_state;
    ObjectNodeHeader *effect;

    effect = alloc_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
    if (effect == NULL) {
        return;
    }
    effect->update_callback = &move_fade_and_accelerate_effect;
    effect->position->x.w.i =
        (parent->position->x.w.i + x_offset);
    effect->position->y.w.i =
        (parent->position->y.w.i + y_offset);
    effect->position->z.w.i =
        (parent->position->z.w.i + z_offset);
    effect_state = NODE_BODY(effect);
    effect_state->velocity_x = ((rand() & 0x7FFF) - 0x4000) * 0x10;
    effect_state->velocity_y = ((rand() & 0x7FFF) - 0x4000) * 0x10;
    effect_state->velocity_z = ((rand() & 0x3FFF) - 0x6000) * 0x10;
    position_x = effect->position;
    position_x->x.v += effect_state->velocity_x * 2;
    position_y = effect->position;
    position_y->y.v += effect_state->velocity_y * 2;
    effect_state->acceleration_z = 0x8000;
    effect_state->effect_id = effect_id;
    effect_state->remaining = 20;
    effect_state->duration = 20;
    register_node(effect, &queue_projected_points_with_additive_blend);
    effect_state->base_color.word = color;
    effect_state->output_color = color;
}

/* Creates Noise at a tile. The spawn flags choose its side; with no flag set it starts asleep half of the time
 * unless it resists sleep. */
ActorRecord *spawn_noise(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height) {
    s32 spawn_side;
    ActorRecord *spawned_actor;
    ActorRecord *actor;
    ObjectNodeHeader *obj;
    ObjectPosition *node_position;
    SpriteFrameState *node_sprite;
    ObjectPosition *position;
    SpriteFrameState *sprite;
    u8 *direction_frames;
    s32 property_flags;
    s32 roll;
    s32 state_flags;
    s8 saved_tile_x;
    s8 saved_tile_y;

    spawned_actor = NULL;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = alloc_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != NULL) {
        actor = NODE_BODY(obj);
        spawned_actor = actor;
        obj->update_callback = update_monster_motion_and_facing_second;
        spawned_actor->creature.species = MONSTER_NOISE;
        register_node(obj, project_sprite_chain);

        direction_frames = noise_direction_frames;
        node_position = obj->position;
        position = node_position;
        position->z.w.i = spawn_height;
        node_sprite = obj->sprite;
        sprite = node_sprite;
        spawn_side = spawn_flags & MONSTER_SPAWN_SIDE_MASK;
        sprite->tile_y = saved_tile_y;
        sprite->frameTable = direction_frames;
        sprite->tile_x = saved_tile_x;

        if (spawn_side == MONSTER_SPAWN_FAMILIAR) {
            property_flags = spawned_actor->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            state_flags = spawned_actor->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else if (spawn_side >= MONSTER_SPAWN_HELPER) {
            property_flags = spawned_actor->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            state_flags = spawned_actor->creature.state_flags | ACTOR_PLAYER_SIDE;
            spawned_actor->creature.property_flags = property_flags;
            spawned_actor->creature.state_flags = state_flags;
        } else {
            if ((spawn_flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(spawned_actor->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    roll = generate_random_value();
                    if (roll & 1) {
                        set_or_clear_actor_status_slot(spawned_actor, STATUS_SLEEP,
                                                       NEW_MONSTER_SLEEP_TIME());
                        sprite->frameTable = noise_sleep_direction_frames;
                    }
                }
            }
        }
        init_actor_sprite_and_animation(obj, position, sprite, spawn_flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = ROUTE_ROOM_NONE;
        actor->action_callback.handler = update_noise_turn;
        try_move_actor_to_valid_position(actor, position, sprite, spawned_actor);
    }
    return spawned_actor;
}
