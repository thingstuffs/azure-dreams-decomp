#ifndef TOWN_PLAYER_BEGIN_TOWN_PLAYER_ACTIONS_H
#define TOWN_PLAYER_BEGIN_TOWN_PLAYER_ACTIONS_H
#include "shared/town_handler_entries.h"
#include "shared/sprite_frame_state.h"
#include "common.h"
#include "shared/action_handler_tables_data.h"
#include "shared/town_object.h"
#include "shared/entity.h"
struct TownPlayerRecord;
struct SpriteFrameState;
#include "shared/town_handler.h"
extern void update_player_jump_wind_up(void);
#include "shared/audio_commands.h"
extern u8 *interaction_fallback_direction_frames[];
extern void dispatch_actor_interaction_with_fallback(void);
#include "town/player/interaction_updates.h"
extern u8 *threshold_interaction_direction_frames[];
void begin_player_movement_for_three_ticks(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                           struct SpriteFrameState *sprite);
void begin_town_player_jump(struct TownPlayerRecord *player, ObjectPosition *position, struct SpriteFrameState *sprite);
void begin_six_tick_player_landing(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                   struct SpriteFrameState *sprite);
#include "town/player/action_object.h"
#include "town/player/init_movement_action.h"
void init_actor_position_interaction_action(struct TownPlayerRecord *player, ObjectPosition *unused_position,
                                            struct SpriteFrameState *sprite);
void begin_town_jump_while_carrying(struct TownPlayerRecord *player, ObjectPosition *position,
                                    struct SpriteFrameState *sprite);
#endif
