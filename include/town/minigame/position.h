#ifndef TOWN_MINIGAME_POSITION_H
#define TOWN_MINIGAME_POSITION_H
/* Prototypes of the functions defined in src/town/minigame/position/. */

#include "common.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "town/scene/collision.h"

struct TownEffect;

/* Body of the casino's spinning model node: initialize_casino_minigame allocates it, stores it in
 * the display root (TownEffect.child), copies the node position into target and installs
 * update_effect_position_spin_phases, which moves target and steps the spin phases. */
typedef struct SpinPhaseWork {
    /* 0x00 */ struct TownEffect *owner; /* the display root */
    /* 0x04 */ s32 previous_x;
    /* 0x08 */ s32 previous_y;
    /* 0x0C */ SceneCollider scene;
    /* 0x24 */ u8 pad_24[0x30];
    /* 0x54 */ const u8 *interaction_script;
    /* 0x58 */ ObjectPosition target; /* the position handed to init_scene_node_mode_3 */
    /* 0x70 */ s16 phase;
    /* 0x72 */ u16 phase_value;
    /* 0x74 */ u16 stop_ticks;
} SpinPhaseWork;

/* fade_delayed_scene_tile_on_completion.c */
void fade_delayed_scene_tile_on_completion(MenuLineBody *effect);

/* fade_scene_tile_across_terminal_phase.c */
void fade_scene_tile_across_terminal_phase(MenuLineBody *effect);

/* fade_scene_tile_after_completion_flag.c */
void fade_scene_tile_after_completion_flag(struct MenuLineBody *tile, s32 unused_lower_color, s32 unused_saved_upper_color, s32 unused_upper_color);

/* fade_scene_tile_after_linked_flag.c */
void fade_scene_tile_after_linked_flag(MenuLineBody *effect);

/* fade_scene_tile_when_linked_state_clears.c */
void fade_scene_tile_when_linked_state_clears(MenuLineBody *tile);

/* show_delayed_scene_tile_until_complete.c */
void show_delayed_scene_tile_until_complete(MenuLineBody *tile);

/* update_effect_position_spin_phases.c */
void update_effect_position_spin_phases(SpinPhaseWork *state_arg, ObjectPosition *position, LitMeshSprite *effect_arg);

extern RECT spin_phase_icon_upload_rect[];
extern u32 spin_phase_icon_pixel_frames[3][8];

#endif
