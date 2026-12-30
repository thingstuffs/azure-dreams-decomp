#include "slus.h"
#include "common.h"
#include "dungeon/monster/saber.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/effect/screen.h"
#include "dungeon/item/effect.h"
#include "dungeon/system.h"
#include "shared/direction.h"
#include "shared/monster_ids.h"

/* On the target tile within height reach, destroy walls and rocks with an impact effect. For other actors, resolve
 * Saber's prepared attack. */
void strike_actors_and_obstacles_on_tile(ActorRecord *actor, s32 target_x, s32 target_y, s32 target_height) {
    s32 sound;
    EffectDirectionOffsets offsets = saber_direction_tile_offsets;
    ActorRecord *head = actor;
    ActorRecord *owner = head;
    s32 match_x = target_x;
    s32 match_y;
    SpriteFrameState *owner_sprite = NODE_HEADER(head)->sprite;
    ObjectNodeHeader *next_link = head->creature.next_actor_header;
    ObjectPosition *position = NODE_HEADER(head)->position;
    s16 height_arg = target_height;
    s32 center_height;
    s32 low_height;

    actor = NODE_BODY(next_link);
    match_y = target_y;

    if (actor != head) {
        center_height = height_arg;
        low_height = center_height - ATTACK_HEIGHT_REACH;
        do {
            SpriteFrameState *node_sprite = NODE_HEADER(actor)->sprite;
            ObjectPosition *node_position = NODE_HEADER(actor)->position;
            s32 height;

            if ((node_sprite->tile_x == (match_x & 0xFFFF)) &&
                (node_sprite->tile_y == (match_y & 0xFFFF))) {
                height = node_position->z.w.i;
                if (((center_height + ATTACK_HEIGHT_REACH) >= height) && (low_height < height)) {
                    ActorRecord *current = actor;
                    if (current->creature.species >= MONSTER_WALL_OF_FIRE &&
                        current->creature.species <= MONSTER_ROCK) {
                        s16 angle;
                        SignedPair16 *offset;

                        current->creature.hp = 0;
                        current->creature.hp_delta = -1;
                        start_camera_shake(6, 0xC);
                        sound = AUDIO_IMPACT_1;
                        if (current->creature.species == MONSTER_WALL_OF_ICE) {
                            sound = AUDIO_ICE_BREAK;
                        }
                        play_sound_if_enabled(sound);

                        angle = owner->creature.facing;
                        offset = &offsets.entries[FACING_DIRECTION(angle)];
                        spawn_radial_particle_burst(
                            position->x.w.i + (offset->x * 32),
                            position->y.w.i +
                                ((offset->y << 16) >> 11),
                            position->z.w.i - 32,
                            owner->creature.property_flags,
                            angle);
                    } else {
                        resolve_attack_damage_and_effects(owner, owner_sprite,
                                                          owner->creature.facing, ATTACK_ADJACENT_TILE);
                    }
                }
            }
            actor = NODE_BODY(actor->creature.next_actor_header);
        } while (actor != head);
    }
}
