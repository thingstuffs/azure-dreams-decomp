#ifndef DUNGEON_ITEM_STATE_H
#define DUNGEON_ITEM_STATE_H
/* Prototypes of the functions defined in src/dungeon/item/state/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "shared/dungeon_item_entries.h"

/* Timer and room/item payload for the Holy Beam expiry node. */
typedef struct RegionFlagExpiryBody {
    u8 pad_00[0x8];
    u16 ticks_remaining;
    s16 item_id;
    s16 room_index;
} RegionFlagExpiryBody;

/* apply_item_and_update_matching_actor_state.c */
struct ActorRecord;
s32 apply_item_and_update_matching_actor_state(struct ActorRecord *entity, DungeonItemEntry *action_id, s16 action_arg);

/* create_timed_region_flag_expiry.c */
void *create_timed_region_flag_expiry(s32 unused0, s32 unused1, s32 unused2, s16 payloadValueA, s16 payloadValueC);

/* set_monster_reachability_flag.c */
s32 set_monster_reachability_flag(void);

/* tick_region_flag_expiry.c */
void tick_region_flag_expiry(RegionFlagExpiryBody *state);

struct SpriteFrameState;

/* update_actor_proximity_flag.c */
s32 update_actor_proximity_flag(struct SpriteFrameState *source, struct ActorRecord *state, s32 lower_limit, s32 upper_limit, s8 *result);

/* write_status_prefix_bytes.c */
void *write_status_prefix_bytes(void *dst);

extern u8 familiar_feed_partial_mp_suffix_text[];
extern u8 familiar_feed_max_mp_growth_suffix_text[];
extern u8 familiar_feed_full_mp_suffix_text[];
extern u8 item_invalid_target_message[];

#endif
