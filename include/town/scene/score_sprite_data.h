#ifndef TOWN_SCENE_SCORE_SPRITE_DATA_H
#define TOWN_SCENE_SCORE_SPRITE_DATA_H

#include "common.h"
#include "engine/menu.h"
#include "engine/text/glyph_body.h"
#include "shared/minigame_body.h"
#include "shared/object_node.h"
#include "town/scene/animation.h"

/* Ten timed steps for each area. Each panel uses the launch data of its column. */
typedef struct ScoreColumnMotion {
    s32 velocity_x;
    s32 accel_x;
    u16 timer;
} ScoreColumnMotion;

typedef struct ScoreTimingStep {
    u16 delay;
    u16 pad_02;
    ScoreColumnMotion columns[3];
} ScoreTimingStep;

extern ScoreTimingStep town_display_timing_table[][10];

/* The panel stores its address in the rising sprite's initial body. The sprite
 * copies that address to both children, which set the panel flag while shrinking. */
typedef struct RisingScorePanel {
    TownScoreCounterBody *score;
    u8 work[0x48];
    const u8 *interaction_script;
    s16 mode;
    s16 timer;
    s16 progress;
    s16 column;
    u16 flags;
} RisingScorePanel;

typedef struct RisingScoreChild {
    RisingScorePanel *panel;
    s32 step_x;
} RisingScoreChild;

typedef struct RisingScorePanelNode {
    ObjectNodeHeader header;
    RisingScorePanel panel;
} RisingScorePanelNode;

struct ObjectPosition;
struct SpriteFrameState;
void old_tako_update_target(RisingScorePanel *panel, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void old_tako_create_projectile(const RisingEffectObject *init_data, s32 y_position, s32 unused);

void old_tako_update_controller(TownScoreCounterBody *controller);
void old_tako_retire_label_on_exit(TextGlyphBody *text_display);
void old_tako_update_value_text(TextGlyphBody *text_display);

/* Source word of the frame entry selected by the bounce and slot-machine sprites. */
extern void *score_sprite_initial_value[];
/* The three kind-indexed sources in the Town score image table. */
extern void *score_object_images[3];

extern u8 shop_panel_alternate_sprite_entries[];
/* Start position of the player object that initialize_global_player_object_8024A884 makes. */
extern struct ObjectPosition devkit_player_start_position;
typedef struct RootPair {
    char *entries[2];
} RootPair;

extern RootPair shop_display_label_text_pair;
extern RootPair shop_display_counter_buffer_pair;

#endif
