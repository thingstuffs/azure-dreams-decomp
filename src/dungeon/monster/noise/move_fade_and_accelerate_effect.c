#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/actor_status_ids.h"
/* Noise actor creation and randomized moving, fading effects. */
#include "dungeon/monster/noise/move_fade_and_accelerate_effect.h"
#include "shared/entity.h"
#include "shared/object_node.h"

/* Move and fade the effect, apply vertical acceleration, and flag it when its lifetime ends. */
void move_fade_and_accelerate_effect(T_80170F0C_S_func_80D1170C_1 *effect, IntVector3 *position)
{
    s16 life_left;
    s32 red;
    s32 green;
    s32 blue;
    s32 color_product;
    s32 *flag_page;

    position->x += effect->velocity_x;
    position->y += effect->velocity_y;
    position->z += effect->velocity_z;

    color_product = effect->red * effect->remaining;
    red = color_product / effect->duration;
    effect->unk_04.bytes.unk_04 = red;
    color_product = effect->green * effect->remaining;
    green = color_product / effect->duration;
    effect->unk_04.bytes.unk_05 = green;
    color_product = effect->blue * effect->remaining;
    blue = color_product / effect->duration;

    effect->velocity_z += effect->acceleration_z;
    life_left = effect->remaining;
    life_left -= 1;
    effect->remaining = life_left;
    effect->unk_04.bytes.unk_06 = blue;
    effect->output_color = effect->unk_04.unk_04;

    if ((life_left << 16) <= 0) {
        NODE_HEADER(effect)->flags |= NODE_REMOVE;
        flag_page = (s32 *)0x80080000;
        flag_page[0x14A0 / sizeof(s32)] =
            flag_page[0x14A0 / sizeof(s32)] | 0x8000;
    }
}

/* Moves and fades the effect until its lifetime expires. */

/* Spawns an effect at an offset from its parent with randomized velocity. */
/* Creates an offset Noise particle with randomized velocity, a two-step X/Y displacement, and copied
 * effect parameters. */
void spawn_random_velocity_offset_effect(ObjectNodeHeader *parent, s16 effect_id, s32 effect_param, s32 unused, s16 x_offset,
    s16 y_offset, s16 z_offset) {
    register s16 saved_effect_id = effect_id;
    register s32 saved_effect_param = effect_param;
    ObjectPosition *position_x;
    ObjectPosition *position_y;
    T_80170F0C_S_func_80D1170C_1 *effect_state;
    ObjectNodeHeader *effect;

    effect = allocate_list_node(0x211, &parent->next);
    if (effect == NULL) {
        return;
    }
    effect->update_callback = &move_fade_and_accelerate_effect;
    (effect->position)->x.w.i =
        (s16) (parent->position->x.w.i + x_offset);
    (effect->position)->y.w.i =
        (s16) (parent->position->y.w.i + y_offset);
    (effect->position)->z.w.i =
        (s16) (parent->position->z.w.i + z_offset);
    effect_state = NODE_BODY(effect);
    effect_state->velocity_x = (s32) (((rand() & 0x7FFF) - 0x4000) * 0x10);
    effect_state->velocity_y = (s32) (((rand() & 0x7FFF) - 0x4000) * 0x10);
    effect_state->velocity_z = (s32) (((rand() & 0x3FFF) - 0x6000) * 0x10);
    position_x = effect->position;
    position_x->x.v = (s32) (position_x->x.v + (effect_state->velocity_x * 2));
    position_y = effect->position;
    position_y->y.v = (s32) (position_y->y.v + (effect_state->velocity_y * 2));
    effect_state->acceleration_z = 0x8000;
    effect_state->effect_id = saved_effect_id;
    effect_state->remaining = 0x14;
    effect_state->duration = 0x14;
    register_node(effect, &func_80170D2C);
    ((T_80171020_S_80171020_0 *)effect)->unk_20 = saved_effect_param;
    effect_state->output_color = saved_effect_param;
}

/* Spawn the overlay's 0x112 object: fill its two sub-parts from kind_id/variant/spawn_value, apply the 0x6000 or 0x2000 flag pair the low two bits of flags select (or the random 0x20-mask variant), and run the two setup calls. */
/* Creates Noise with default frames at noise_direction_frames, applies spawn flags, and attempts valid tile placement. */
void *spawn_noise(s16 flags, s16 kind_id, s16 variant, s16 spawn_value)
{
    s32 kind;
    ActorRecord *work;
    ActorRecord *body;
    ObjectNodeHeader *obj;
    void *part_storage;
    ObjectPosition *part_a;
    SpriteFrameState *part_b;
    void *resource;
    ActorRecord *actor;
    s32 left;
    s32 right;
    s8 saved_kind_id;
    s16 saved_spawn;
    s8 saved_variant;
    void *call_a1;

    work = 0;
    saved_kind_id = kind_id;
    saved_spawn = spawn_value;
    saved_variant = variant;
    obj = allocate_list_node(0x112, &scene_object_list_anchor.next);
    if (obj != 0) {
        body = NODE_BODY(obj);
        work = body;
        obj->update_callback = D_80171358;
        work->species = 0x17;
        register_node(obj, project_sprite_chain);

        resource = noise_direction_frames;
        part_storage = obj->position;
        part_a = part_storage;
        part_a->z.w.i = saved_spawn;
        part_storage = obj->sprite;
        part_b = part_storage;
        kind = flags & 3;
        part_b->tile_y = saved_variant;
        actor = body;
        part_b->frameTable = resource;
        part_b->tile_x = saved_kind_id;

        if (kind == 1) {
            left = work->flags14 | (ACTOR_CLASS_ENABLED | ACTOR_PARTY_MEMBER);
            right = work->flags1C | (ACTOR_PLAYER_SIDE | ACTOR_PARTY_MEMBER);
            work->flags14 = left;
            work->flags1C = right;
        } else if (kind >= 2) {
            left = work->flags14 | ACTOR_CLASS_ENABLED;
            right = work->flags1C | ACTOR_PLAYER_SIDE;
            work->flags14 = left;
            work->flags1C = right;
        } else {
            call_a1 = obj;
            if (((flags & ~3) << 16) == 0) {
                if (!(work->flags14 & ACTOR_RESIST_SLEEP)) {
                    call_a1 = part_a;
                    left = generate_random_value();
                    call_a1 = obj;
                    if (left & 1) {
                        set_or_clear_actor_status_slot(work, STATUS_SLEEP,
                                      (generate_random_value() & 0x3F) | 0x20);
                        part_b->frameTable = noise_frame_set;
                    }
                }
            }
        }
        call_a1 = obj;
        initialize_actor_sprite_and_animation((ObjectNodeHeader *)call_a1, part_a, part_b, flags);
        actor->action_id = 0xFF;
        actor->route_room = -1;
        actor->unk_8C.address = &update_noise_behavior;
        try_move_actor_to_valid_position(actor, part_a, part_b, work);
    }
    return work;
}
