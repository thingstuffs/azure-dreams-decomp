#include "dungeon/actor/actor_page.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Noise actor creation and randomized moving, fading effects. */
#include "dungeon/actor/state_ids.h"
#include "shared/monster_ids.h"
#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"

/* Move and fade the effect, apply vertical acceleration, and flag it when its lifetime ends. */
void move_fade_and_accelerate_effect(NoiseDriftingPointBody *effect, ObjectPosition *position)
{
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

/* Moves and fades the effect until its lifetime expires. */

/* Spawns an effect at an offset from its parent with randomized velocity. */
/* Creates an offset Noise particle with randomized velocity, a two-step X/Y displacement, and copied
 * effect parameters. */
void spawn_random_velocity_offset_effect(ObjectNodeHeader *parent, s16 effect_id, s32 effect_param, s32 unused, s16 x_offset,
    s16 y_offset, s16 z_offset) {
    ObjectPosition *position_x;
    ObjectPosition *position_y;
    NoiseDriftingPointBody *effect_state;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(NODE_WITH_PLAIN_SPRITE | NODE_EVICTABLE, &parent->next);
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
    effect_state->remaining = 0x14;
    effect_state->duration = 0x14;
    register_node(effect, &func_80170D2C);
    effect_state->base_color.word = effect_param;
    effect_state->output_color = effect_param;
}

/* Spawn the overlay's 0x112 object: put it at the given tile and height, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or, with all flags clear, put it to sleep half of the time unless it resists sleep), and run the two setup calls. */
/* Creates Noise with default frames at noise_direction_frames, applies spawn flags, and attempts valid tile placement. */
ActorRecord *spawn_noise(s16 flags, s16 tile_x, s16 tile_y, s16 spawn_height)
{
    s32 kind;
    ActorRecord *work;
    ActorRecord *actor;
    ObjectNodeHeader *obj;
    void *part_storage;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    void *resource;
    s32 left;
    s32 right;
    s8 saved_tile_x;
    s8 saved_tile_y;

    work = 0;
    saved_tile_x = tile_x;
    saved_tile_y = tile_y;
    obj = allocate_list_node(NODE_WITH_ANIMATION, &scene_object_list_anchor.next);
    if (obj != 0) {
        actor = NODE_BODY(obj);
        work = actor;
        obj->update_callback = update_entity_callbacks_and_floor_motion;
        work->creature.species = MONSTER_NOISE;
        register_node(obj, project_sprite_chain);

        resource = noise_direction_frames;
        part_storage = obj->position;
        part_a = part_storage;
        part_a->z.w.i = spawn_height;
        part_storage = obj->sprite;
        part_b = part_storage;
        kind = flags & MONSTER_SPAWN_SIDE_MASK;
        part_b->tile_y = saved_tile_y;
        part_b->frameTable = resource;
        part_b->tile_x = saved_tile_x;

        if (kind == MONSTER_SPAWN_FAMILIAR) {
            left = work->creature.property_flags | (ACTOR_BASE_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            right = work->creature.state_flags | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else if (kind >= MONSTER_SPAWN_HELPER) {
            left = work->creature.property_flags | ACTOR_BASE_PLAYER_SIDE;
            right = work->creature.state_flags | ACTOR_PLAYER_SIDE;
            work->creature.property_flags = left;
            work->creature.state_flags = right;
        } else {
            if ((flags & ~MONSTER_SPAWN_SIDE_MASK) == 0) {
                if (!(work->creature.property_flags & ACTOR_RESIST_SLEEP)) {
                    left = generate_random_value();
                    if (left & 1) {
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      NEW_MONSTER_SLEEP_TIME());
                        part_b->frameTable = noise_sleep_direction_frames;
                    }
                }
            }
        }
        initialize_actor_sprite_and_animation(obj, part_a, part_b, flags);
        actor->action_id = ACTOR_STATE_NONE;
        actor->route_room = -1;
        actor->action_callback.handler = update_noise_behavior;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
