#include "engine/entity.h"
#include "shared/game_state.h"
#include "shared/actor_status_flags.h"
#include "shared/actor_property_flags.h"
#include "shared/monster_ids.h"

struct ObjectPosition;
#include "common.h"
#include "engine/audio/data.h"
#include "shared/sys_flags.h"
#include "shared/dungeon_floor.h"
#include "shared/dungeon_status.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "shared/object_node.h"
#include "dungeon/actor.h"
#include "dungeon/player/object.h"
#include "dungeon/effect.h"
#include "dungeon/system.h"

#include "engine/item.h"
#include "dungeon/effect/camera_follow.h"
#include "dungeon/level/floor_flags.h"
#include "shared/action_log_codes.h"
#include "shared/audio_commands.h"
#include "shared/actor_status_ids.h"

/* Raises the actor's level when its pending level-up can run. Returns 1 if a party monster, level 20 or more, is then
 * due to change form. */
s16 apply_pending_actor_level_up(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                 ActorRecord *actor) {
    s32 replacement_due;
    u8 type_id;

    replacement_due = 0;
    if (dungeon_floor_flags & FLOOR_LEVEL_UP_PENDING) {
        if (g_dungeon_status.active_actor != NULL) {
            if (g_dungeon_status.active_actor == actor) {
                if ((s16)g_dungeon_status.activity_counts.parts.pending_action_count == 0) {
                    if (!(g_dungeon_status.flags & TURN_PLAYER_STEP)) {
                        start_camera_tracking_if_near(NODE_HEADER(body), position, CAMERA_FOLLOW_FRAMES,
                                                      CAMERA_FOLLOW_DEPTH);
                        raise_entity_level(actor, LEVEL_UP_SHOW_MESSAGE);
                        play_sound_if_enabled(AUDIO_LEVEL_UP);
                        if (!(GAME_STATE->log.head.flags & LOG_RESTORE)) {
                            dungeon_music_restart_pending = 1;
                            scene_music_hold = SCENE_MUSIC_FREE;
                        }
                        if (!(actor->creature.talent_flags & TALENT_KEEPS_APPEARANCE) &&
                            (actor->creature.property_flags & ACTOR_PARTY_MEMBER)) {
                            type_id = actor->creature.species;
                            if (((monster_species_table[0] + type_id)[-1].flags & 0x80) && (type_id >= MONSTER_KEWNE) &&
                                (actor->creature.level >= 0x14U) &&
                                !(actor->creature.state_flags & (ACTOR_MP_EMPTY | ACTOR_PARALYZED | ACTOR_ASLEEP)) &&
                                (get_entity_effect_value(&actor->creature, STATUS_SHRINK_DEFEAT) == 0)) {
                                replacement_due = 1;
                            }
                        }
                        if (can_entity_gain_level(actor) != 0) {
                            return 0;
                        }
                        g_dungeon_status.active_actor = NULL;
                    } else {
                        return 0;
                    }
                } else {
                    return 0;
                }
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }
    return replacement_due;
}
