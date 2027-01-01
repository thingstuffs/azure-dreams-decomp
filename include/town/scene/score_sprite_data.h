#ifndef TOWN_SCENE_SCORE_SPRITE_DATA_H
#define TOWN_SCENE_SCORE_SPRITE_DATA_H

#include "common.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "town/minigame/tako.h"
#include "town/minigame/tako_child_body.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"

extern TakoRoundTiming old_tako_timing_table[][TAKO_ROUND_COUNT];

struct ObjectPosition;
struct SpriteFrameState;
void old_tako_update_target(TakoChildBody *target, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_tako_create_projectile(const TakoProjectileBody *init_data, s32 y_position, s32 unused);

void old_tako_update_controller(TakoMinigameState *controller);
void old_tako_retire_label_on_exit(TextGlyphBody *text_display);
void old_tako_update_value_text(TextGlyphBody *text_display);

/* Source word of the frame entry selected by the bounce and slot-machine sprites. */
extern void *score_sprite_initial_value[];
/* The three kind-indexed sources in the Town score image table. */
extern void *score_object_images[WHEEL_COIN_KIND_COUNT];

extern u8 old_tako_target_throw_frames[];
/* Start position of the player object that old_minigame_initialize_global_player_object makes. */
extern struct ObjectPosition devkit_player_start_position;
typedef struct RootPair {
    char *row_text[2];
} RootPair;

extern RootPair old_tako_score_labels;
extern RootPair old_tako_counter_buffers;

#endif
