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

/* The fixed effect creator sets the interaction script and installs the interaction callback. */
typedef struct FixedInteractionEffectBody {
    /* 0x00 */ SceneCollider scene;
    /* 0x18 */ u8 pad_18[0x30];
    /* 0x48 */ const u8 *interaction_script;
    /* 0x4C */ u8 pad_4C[0x1C];
    /* 0x68 */ s16 state;
    /* 0x6A */ u8 pad_6A[2];
    /* 0x6C */ s16 ticks_left;
} FixedInteractionEffectBody;

/* advance_actor_state_nearby_activation.c */
struct TownObjectRecord;
void advance_actor_state_nearby_activation(struct TownObjectRecord *actor, struct ObjectPosition *position, struct SpriteFrameState *unused_sprite);

/* advance_interaction_state_animating_cursor.c */
void update_turning_mesh_and_swap_picture(FixedInteractionEffectBody *self, struct ObjectPosition *position, struct LitMeshSprite *cursor_data);

/* process_slot_machine_state.c */
void process_slot_machine_state(struct SlotMachineBody *state, struct ObjectPosition *position);

struct TextGlyphBody;
/* retire_text_when_linked_removed.c */
void remove_race_track_menu_text_on_close(struct TextGlyphBody *record);

/* retire_tile_when_linked_removed.c */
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
void toggle_gym_sprite_by_scene_phase(struct GymPhaseSpriteBody *body, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* update_tile_row_position.c */
void update_tile_row_position(struct MenuLineBody *tile);

/* update_object_state_and_size.c */
void update_race_track_marker(MenuLineBody *tile);

extern s16 slot_machine_symbol_payouts[16];
/* Active node update receives the body, motion record and sprite. */
void retire_scene_label_after_exit_flag(TextGlyphBody *label, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite);

#endif
