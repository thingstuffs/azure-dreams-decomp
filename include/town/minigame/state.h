#ifndef TOWN_MINIGAME_STATE_H
#define TOWN_MINIGAME_STATE_H
struct SceneTileObject;
/* Prototypes of the functions defined in src/town/minigame/state/. */

#include "common.h"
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
    /* 0x6C */ s16 counter;
} FixedInteractionEffectBody;

/* Body shared by the zero-state text callback and its creator. */
typedef struct TextEntryObject {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ char *text;
    /* 0x08 */ s16 *value;
    /* 0x0C */ struct TakoMinigameState *configuration;
    /* 0x10 */ s32 color;
    /* 0x14 */ s16 x;
    /* 0x16 */ s16 y;
    /* 0x18 */ s16 blend_mode;
    /* 0x1A */ s16 clut;
} TextEntryObject;

/* Left Tako label created with retire_scene_label_after_exit_flag as its update callback. */
typedef struct TakoLabelBody {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 pad_02[2];
    /* 0x04 */ void *text;
    /* 0x08 */ u8 pad_08[4];
    /* 0x0C */ void *parent;
    /* 0x10 */ s32 color;
    /* 0x14 */ s16 x;
    /* 0x16 */ s16 y;
    /* 0x18 */ s16 blend_mode;
    /* 0x1A */ s16 clut;
} TakoLabelBody;

/* advance_actor_state_nearby_activation.c */
struct TownObjectRecord;
void advance_actor_state_nearby_activation(struct TownObjectRecord *actor, struct ObjectPosition *position, s32 check_param, s32 check_mode);

/* advance_interaction_state_animating_cursor.c */
void advance_interaction_state_animating_cursor(FixedInteractionEffectBody *self, struct ObjectPosition *position, struct LitMeshSprite *cursor_data);

/* process_slot_machine_state.c */
void process_slot_machine_state(struct SlotMachineBody *state, struct ObjectPosition *position);

struct TownTextSpriteInit;
/* retire_text_when_linked_removed.c */
void retire_text_when_linked_removed(struct TownTextSpriteInit *record);

/* retire_tile_when_linked_removed.c */
void retire_tile_when_linked_removed(struct SceneTileObject *tile);

/* retire_line_effect_on_linked_phase.c */
struct TownCollectionLine;
void retire_line_effect_on_linked_phase(struct TownCollectionLine *line);

/* retire_scene_label_after_completion_flag.c */
void retire_scene_label_after_completion_flag(struct TownTextSpriteInit *label);

/* retire_scene_text_after_terminal_phase.c */
struct TownCollectionText;
void retire_scene_text_after_terminal_phase(struct TownCollectionText *text);
void retire_delayed_scene_text_on_completion(struct TownCollectionText *text);

/* update_value_text_entry.c */
void update_value_text_entry(TextEntryObject *text_entry);

/* toggle_gym_sprite_by_scene_phase.c */
struct GymPhaseSpriteBody;
void toggle_gym_sprite_by_scene_phase(struct GymPhaseSpriteBody *body, struct ObjectPosition *unused_position, SpriteFrameState *sprite);

/* update_tile_row_position.c */
void update_tile_row_position(struct SceneTileObject *tile);

/* update_object_state_and_size.c */
void update_object_state_and_size(SceneTileObject *tile);

extern s16 slot_machine_symbol_payouts[16];
/* Active node update receives the body, motion record and sprite. */
void retire_scene_label_after_exit_flag(TakoLabelBody *label, struct ObjectPosition *unused_position,
                                        struct SpriteFrameState *unused_sprite);

#endif
