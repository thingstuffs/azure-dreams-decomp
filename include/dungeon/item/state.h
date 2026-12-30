#ifndef DUNGEON_ITEM_STATE_H
#define DUNGEON_ITEM_STATE_H
/* Prototypes of the functions defined in src/dungeon/item/state/. */

#include "common.h"
#include "shared/dungeon_item_entries.h"

/* Timer of a room made holy. When it runs out, the node is marked for removal; ROOM_HOLY_BEAM is cleared only if
 * item_id is ITEM_HOLY_BELL. */
typedef struct RegionFlagExpiryBody {
    u8 pad_00[0x8];
    s16 ticks_remaining;
    s16 item_id;
    s16 room_index;
} RegionFlagExpiryBody;

/* feed_item_to_restore_or_raise_max_mp.c */
struct ActorRecord;
s32 feed_item_to_restore_or_raise_max_mp(struct ActorRecord *entity, DungeonItemEntry *item, s16 action_type);

/* create_timed_region_flag_expiry.c */
struct ObjectNodeHeader;
struct ObjectNodeHeader *create_timed_region_flag_expiry(s32 unused0, s32 unused1, s32 unused2, s16 item_id,
                                                         s16 room_index);

/* check_floor_collapse_limits.c */
s16 check_floor_collapse_limits(void);

/* tick_holy_bell_room_timer.c */
void tick_holy_bell_room_timer(RegionFlagExpiryBody *body);

struct SpriteFrameState;

/* update_actor_proximity_flag.c */
s32 update_actor_proximity_flag(struct SpriteFrameState *sprite, struct ActorRecord *actor, s32 lower_limit,
                                s32 upper_limit, s8 *route_room);

/* append_sixteen_frame_wait.c */
u8 *append_sixteen_frame_wait(u8 *dst);

extern u8 familiar_feed_partial_mp_suffix_text[];
extern u8 familiar_feed_max_mp_growth_suffix_text[];
extern u8 familiar_feed_full_mp_suffix_text[];
extern u8 item_invalid_target_message[];

#endif
