#ifndef TOWN_MINIGAME_POSITION_H
#define TOWN_MINIGAME_POSITION_H
/* Prototypes of the functions defined in src/town/minigame/position/ (one true prototype each; maintained by tools/headers). */

#include "common.h"
#include "engine/menu.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"

struct TownEffect;

/* Body of the casino's spinning model node: initialize_casino_minigame allocates it, stores it in
 * the display root (TownEffect.child), copies the node position into target and installs
 * update_effect_position_spin_phases, which moves target and steps the spin phases. */
typedef struct SpinPhaseWork {
    /* 0x00 */ struct TownEffect *owner; /* the display root */
    /* 0x04 */ s32 previous_x;
    /* 0x08 */ s32 previous_y;
    /* 0x0C */ u8 mode_record[0x48]; /* scene node record of init_scene_node_mode_3 */
    /* 0x54 */ void *callback_data;
    /* 0x58 */ ObjectPosition target; /* the position handed to init_scene_node_mode_3 */
    /* 0x70 */ s16 phase;
    /* 0x72 */ u16 phase_value;
    /* 0x74 */ u16 stop_ticks;
} SpinPhaseWork;

/* Body of a minigame scene-tile object (the payload after its ObjectNodeHeader).  Creators allocate the node
 * with allocate_list_node(1, ...), install one of the fade_/show_ scene-tile update callbacks below and
 * register the node under build_menu_line_tile_packets, which draws every chained body as a TILE plus a
 * draw-mode packet from the embedded panel. The update callbacks step the state, count down
 * the delay, check the linked object's status and fade the color before marking the node for removal. */
typedef struct SceneTileObject {
    /* 0x00 */ s16 state; /* callback phase; stepped both as s16 and u16 in retail */
    /* 0x02 */ u16 delay; /* frames before the tile is shown (state 0) */
    /* 0x04 */ void *linked; /* object whose status bits end the current phase */
    MenuLinePanel panel;
    u8 pad_18[0x10]; /* create_menu_line_object copies all 0x28 bytes */
} SceneTileObject;

/* fade_delayed_scene_tile_on_completion.c */
void fade_delayed_scene_tile_on_completion(SceneTileObject *effect);

/* fade_scene_tile_across_terminal_phase.c */
void fade_scene_tile_across_terminal_phase(SceneTileObject *effect);

/* fade_scene_tile_after_completion_flag.c */
void fade_scene_tile_after_completion_flag(struct SceneTileObject *state, s32 unused_lower_color, s32 unused_saved_upper_color, s32 unused_upper_color);

/* fade_scene_tile_after_linked_flag.c */
void fade_scene_tile_after_linked_flag(SceneTileObject *effect);

/* fade_scene_tile_when_linked_state_clears.c */
void fade_scene_tile_when_linked_state_clears(SceneTileObject *entry);

/* show_delayed_scene_tile_until_complete.c */
void show_delayed_scene_tile_until_complete(SceneTileObject *object);

/* update_effect_position_spin_phases.c */
void update_effect_position_spin_phases(SpinPhaseWork *state_arg, ObjectPosition *target_arg, LitMeshSprite *effect_arg);

extern RECT spin_phase_icon_upload_rect[];
extern u32 spin_phase_icon_pixel_frames[3][8];

#endif
