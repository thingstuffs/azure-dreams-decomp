#ifndef TOWN_MINIGAME_POSITION_H
#define TOWN_MINIGAME_POSITION_H
struct ObjectPosition;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/town/minigame/position/. */

#include "common.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame/betting_game.h"
#include "town/scene/collision.h"

/* fade_delayed_scene_tile_on_completion.c */
void fade_delayed_scene_tile_on_completion(MenuLineBody *effect);

/* fade_scene_tile_across_terminal_phase.c */
void fade_scene_tile_across_terminal_phase(MenuLineBody *effect);

/* fade_scene_tile_after_completion_flag.c */
void fade_scene_tile_after_completion_flag(struct MenuLineBody *tile, struct ObjectPosition *unused_position,
                                           struct SpriteFrameState *unused_sprite);

/* fade_scene_tile_after_linked_flag.c */
void fade_scene_tile_after_linked_flag(MenuLineBody *effect);

/* fade_scene_tile_when_linked_state_clears.c */
void fade_scene_tile_when_linked_state_clears(MenuLineBody *tile);

/* show_delayed_scene_tile_until_complete.c */
void show_delayed_scene_tile_until_complete(MenuLineBody *tile);

/* update_casino_wheel.c */
void update_casino_wheel(BettingWheel *wheel, ObjectPosition *position, LitMeshSprite *sprite);

extern RECT spin_phase_icon_upload_rect[];
/* The winning lights cycle through the spin_phase_icon_pixel_frames table. */
#define WHEEL_ICON_FRAME_COUNT 3 /* Wrap each winning light's animation to the first frame after the last image */

extern u32 spin_phase_icon_pixel_frames[WHEEL_ICON_FRAME_COUNT][8];

#endif
