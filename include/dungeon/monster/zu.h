#include "dungeon/level/terrain_surface_height_api.h"
#include "dungeon/actor/spend_actor_mp_api.h"
#include "shared/object_node.h"
#ifndef DUNGEON_OVL_FA7000_H
#define DUNGEON_OVL_FA7000_H
#include "engine/node/registration.h"
#include "dungeon/level/update_map_cell_flags_with_item_limit_api.h"
struct ActorRecord;
#include "common.h"
#include "sdk/libgte_matrix.h"
#include "shared/entity.h"
#include "shared/tile_object.h"
#include "shared/sprite_frame_state.h"
#include "shared/dungeon_moving_views.h"
#include "dungeon/system.h"
#include "engine/node/allocation.h"
#include "engine/node.h"
#include "dungeon/actor/status.h"
#include "engine/graphics/select_sprite_entry_api.h"
#include "dungeon/item/get_actor_height_difference_api.h"
struct ObjectNodeHeader;
struct SpriteFrameState;
extern ActorActionHandler zu_callbacks[];
extern u8 zu_direction_frames[];
/* This retail bank used the signed-halfword declaration. */
struct ActorRecord *spawn_zu(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
void update_zu_motion_and_facing(ActorRecord *entity, ObjectPosition *position, SpriteFrameState *sprite);
void update_zu_turn(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void advance_zu_path(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 try_zu_attack(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void begin_zu_attack(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
s16 resolve_zu_turn_choice(struct ActorRecord *actor, ObjectPosition *position, SpriteFrameState *sprite,
                           s32 force_move);
void walk_zu_to_tile(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void update_pushed_monster(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                           ActorRecord *actor);
void update_zu_attack(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_spell_cast(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_recoil(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_defeat(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_recall(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_monster_removal_second(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite,
                                   ActorRecord *actor);
void update_monster_arrival(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                            ActorRecord *actor);
void update_sleeping_zu(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void wait_zu_mp_recovery(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_carried_zu(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                       ActorRecord *actor);
void update_thrown_monster(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                           ActorRecord *actor);
void settle_monster_on_free_tile(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                                 ActorRecord *actor);
void update_monster_random_warp(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                                ActorRecord *actor);
void update_monster_fade_in(ActorRecord *body, ObjectPosition *position, struct SpriteFrameState *sprite,
                            ActorRecord *unused_actor);
struct BankEffectFadeBody;
void update_zu_effect_fade(struct BankEffectFadeBody *effect, ObjectPosition *position,
                           struct SpriteFrameState *sprite);
struct CylindricalEffectWork;

void begin_zu_bark(ActorRecord *body, ObjectPosition *unused_position, SpriteFrameState *sprite, ActorRecord *actor);
void update_zu_bark(ActorRecord *body, ObjectPosition *position, SpriteFrameState *sprite, ActorRecord *actor);
void update_blinking_light_beam(struct CylindricalEffectWork *beam);
extern const u8 zu_action_message_suffix[20];

struct ObjectPosition;

/* ActorRecord.action_id of this monster; the values below 23 are in enum ActorState. */
#define ZU_STATE_BARK 0x17 /* bark at the actor ahead: unless a bark proof talent stops it, moves a familiar that is not in FAMILIAR_STANDS to the next AI mode, tries to paralyse anyone else */

struct CylindricalEffectWork;
s32 draw_linked_gradient_quads(struct CylindricalEffectWork *body, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite);

/* ActorRecord.action_phase of the bark. */
enum ZuBarkPhase {
    ZU_BARK_BEGIN = 0, /* wait for the end of the frames, then create the light beam; off screen act on the target at once */
    ZU_BARK_HOLD = 1, /* shake the target, act on it when twenty ticks are left */
    ZU_BARK_FINISH = 2, /* at the end of the frames or off screen, spend 8 MP and give control back */
};

/* ActorRecord.action_timer counts down through Zu’s bark hold and target scaling. */
enum ZuBarkTimer {
    ZU_BARK_SCALE_BASE = 0x12, /* Subtract the lowest included timer value to index both scale tables */
    ZU_BARK_APPLY_AT = 20, /* Apply the bark to the target when this many ticks remain */
    ZU_BARK_SCALE_END = 0x17, /* Apply the scale tables only below this exclusive upper bound */
    ZU_BARK_HOLD_TICKS = 30, /* Start the hold countdown when the bark sounds */
};

#endif

struct ActorRecord *spawn_zu_slot_f(s16 spawn_flags, s16 tile_x, s16 tile_y, s16 spawn_height);
