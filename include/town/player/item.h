#ifndef TOWN_PLAYER_ITEM_H
#define TOWN_PLAYER_ITEM_H
struct TownPlayerRecord;
/* Prototypes of the functions defined in src/town/player/item/. */

#include "common.h"
#include "shared/town_object.h"

struct ObjectPosition;
struct SpriteFrameState;

/* start_player_approach_to_selected_object.c */
void start_player_approach_to_selected_object(struct TownPlayerRecord *player, struct ObjectPosition *position,
                                              struct SpriteFrameState *sprite);

/* plt_carry_item_del_ext.c */
void plt_carry_item_del_ext(void);

/* set_hold_item_callback.c */
s32 set_hold_item_callback(void);

/* set_deferred_dispatch_handler.c */
void set_deferred_dispatch_handler(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                   struct SpriteFrameState *unused_sprite);

/* set_player_approach_callback.c */
s32 set_player_approach_callback(void);

/* Set on a mode 4 pickup with Square to request the item menu when the pickup timer expires. */
extern s32 town_interaction_pending;

#endif
