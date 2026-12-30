#ifndef TOWN_MINIGAME_STATE_H
#define TOWN_MINIGAME_STATE_H
struct MenuLineBody;
/* Prototypes of the functions defined in src/town/minigame/state/. */

#include "common.h"
#include "engine/text/glyph_body.h"
#include "town/scene/collision.h"
#include "shared/sprite_frame_state.h"
#include "town/minigame/position.h"

struct ObjectPosition;
struct LitMeshSprite;
struct SlotMachineBody;

struct TurningMeshBody;

/* advance_actor_state_nearby_activation.c */
struct TownObjectRecord;
void update_actor_state_nearby_activation(struct TownObjectRecord *actor, struct ObjectPosition *position,
                                          struct SpriteFrameState *unused_sprite);

/* update_turning_mesh_and_swap_picture.c */
void update_turning_mesh_and_swap_picture(struct TurningMeshBody *self, struct ObjectPosition *position,
                                          struct LitMeshSprite *mesh_sprite);

/* process_slot_machine_state.c */
void process_slot_machine_state(struct SlotMachineBody *machine, struct ObjectPosition *position);

struct TextGlyphBody;
/* remove_race_track_menu_text_on_close.c */
void remove_race_track_menu_text_on_close(struct TextGlyphBody *label);

/* remove_race_track_menu_tile_on_close.c */
void remove_race_track_menu_tile_on_close(struct MenuLineBody *tile);

/* retire_line_effect_on_linked_phase.c */
struct TownCollectionLine;
void retire_line_effect_on_linked_phase(struct TownCollectionLine *line);

/* retire_scene_label_after_completion_flag.c */
void retire_scene_label_after_completion_flag(struct TextGlyphBody *label);

/* retire_scene_text_after_terminal_phase.c */
struct TextGlyphBody;
void retire_scene_text_after_terminal_phase(struct TextGlyphBody *text);
void retire_delayed_scene_text_on_completion(struct TextGlyphBody *text);

/* update_value_text_entry.c */
void update_value_text_entry(TextGlyphBody *text_entry);

/* toggle_gym_sprite_by_scene_phase.c */
struct GymPhaseSpriteBody;
void toggle_gym_sprite_by_scene_phase(struct GymPhaseSpriteBody *body, struct ObjectPosition *unused_position,
                                      SpriteFrameState *sprite);

/* update_tile_row_position.c */
void update_tile_row_position(struct MenuLineBody *tile);

/* update_race_track_marker.c */
void update_race_track_marker(MenuLineBody *tile);

extern s16 slot_machine_symbol_payouts[16];
/* Active node update receives the body, motion record and sprite. */
void retire_scene_label_after_exit_flag(TextGlyphBody *label, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite);

#endif
