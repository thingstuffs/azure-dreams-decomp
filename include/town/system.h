#ifndef TOWN_SYSTEM_H
#define TOWN_SYSTEM_H
/* Prototypes of the functions defined in src/town/system/. */

#include "common.h"
struct DungeonItemEntry;
#include "shared/town_object.h"
#include "shared/object_flags.h"
#include "town/scene/flags.h"

struct SpriteFrameState;

struct KeimaState;

/* create_keima_result_sprite.c */
void create_keima_result_sprite(s32 signed_position, s32 source_index, struct KeimaState *settings, s32 scale_enabled);

/* The creator stores its argument at +4. The installed update is a no-op. */
typedef struct TownUserDataBody {
    u8 pad_00[4];
    s32 user_data;
} TownUserDataBody;

/* create_fixed_translucent_sprite.c */
void create_fixed_translucent_sprite(s32 user_data);

/* flag_test_conditions.c */
struct FlagPairObjectSet;
s32 set_choice_flag_if_flag_test_passes(struct FlagPairObjectSet *set, s32 choice_index);
s32 check_all_flags_set(s16 *flag_ids);

/* copy_and_clear_flag_pairs.c */
struct ScenePositionEntry;
u8 *copy_flag_pair_and_get_record_result(struct ScenePositionEntry *records, s16 *condition_ids,
                                         struct FlagPairObjectSet *set, s32 record_selector);
void clear_listed_flag_pairs(const FlagTestTargetPair16 *pairs, s32 pair_count);

/* sprite_animation_hold_and_frame_selection.c */
void advance_sprite_unless_held(TownObjectRecord *object, struct SpriteFrameState *sprite, s32 unused_a, s32 unused_b);
void clear_animation_hold_and_select_sprite_frame(TownObjectRecord *object, struct SpriteFrameState *sprite,
                                                  TownAnimationSource frames_or_group, s16 frame_index);

/* countdown_expiry_handlers.c */
void run_setup_on_timer_expiry(TownObjectRecord *object, struct ObjectPosition *position,
                               struct SpriteFrameState *sprite);
void install_handler_on_timer_expiry(TownObjectRecord *object, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite);

/* randomize_race_track_payout_factors.c */
s32 randomize_race_track_payout_factors(void);

/* play_overlay_height_sound.c */
void play_overlay_height_sound(void);

/* entry_selection.c */
struct GridMenuObject;
void toggle_selected_entry_flag(struct GridMenuObject *grid);
s32 sum_selected_shop_item_prices(struct DungeonItemEntry *item, s32 mode);

/* buy_and_sell_flagged_entries.c */
void buy_flagged_entries(struct DungeonItemEntry *entries);
void sell_flagged_entries(struct DungeonItemEntry *entries);

void D_80023FA8(void *body, struct ObjectPosition *position, struct SpriteFrameState *sprite);

/* Linked copy of create_keima_result_sprite. */
void func_80023E6C(s32, s32, struct KeimaState *, s32);
s32 input_angle_with_offset(s32 unused, s32 angle_offset);

#endif
