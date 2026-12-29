#include "shared/sprite_frame_state.h"
#include "dungeon/player/object.h"
#include "dungeon/actor/spell_resource_ids_data.h"
#include "common.h"
#include "dungeon/system/random.h"
#include "shared/object_node.h"
#include "shared/record_ptrs.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/actor.h"
#include "dungeon/actor/state.h"
#include "dungeon/effect/sprite.h"


/* Tries to poison the actors within two tiles of the center that the source can affect, for a time that grows with
 * power. */
void try_poison_nearby_actors(s16 center_x, s16 center_y, ActorRecord *source, s32 power) {
    s32 chance;
    s16 base_duration;
    s32 duration;
    s32 distance_x;
    s32 distance_y;
    ActorRecord *target;
    SpriteFrameState *target_sprite;

    target = &dungeon_player_actor->actor;
    base_duration = ((u32)(power & 0xFF) >> 2) + 0x10;
    do {
        if (check_entity_interaction_compatibility(source, target) != 0) {
            target_sprite = NODE_HEADER(target)->sprite;
            distance_x = target_sprite->tile_x - center_x;
            if (distance_x < 0) {
                distance_x = 0 - distance_x;
            }
            if (distance_x < 3) {
                distance_y = target_sprite->tile_y - center_y;
                if (distance_y < 0) {
                    distance_y = 0 - distance_y;
                }
                if (distance_y < 3) {
                    if (check_actor_targetable(target) != 0) {
                        duration = base_duration + (generate_random_value() & 3);
                        chance = POISON_SPIRAL_THRESHOLD;
                        if (current_spell_effect_variant == SPELL_VARIANT_MAGIC_BALL) {
                            chance = POISON_BYPASS_LUCK;
                        }
                        try_apply_poison_effect(target, chance, duration);
                    }
                }
            }
        }
        target = NODE_BODY(target->creature.next_actor_header);
    } while (target != &dungeon_player_actor->actor);
}

