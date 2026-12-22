#ifndef TOWN_SCENE_SCORE_SPRITE_DATA_H
#define TOWN_SCENE_SCORE_SPRITE_DATA_H

#include "common.h"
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
    u8 *resource;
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

/* Both text callbacks keep the same controller and text pointer in their bodies. */
typedef struct RisingScoreTextDisplay {
    s16 state;
    u8 pad_02[2];
    const char *text;
    s16 *value;
    TownScoreCounterBody *controller;
    u32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
} RisingScoreTextDisplay;

typedef struct RisingScoreFade {
    s16 state;
    u8 pad_02[2];
    TownScoreCounterBody *controller;
    s32 color;
    s16 x;
    s16 y;
    s16 width;
    s16 height;
    s16 tpage_mode;
    u16 flags;
} RisingScoreFade;

struct ObjectPosition;
struct SpriteFrameState;
void advance_shop_item_panel(RisingScorePanel *panel, struct ObjectPosition *position, struct SpriteFrameState *sprite);
void create_object_position_configures_color(u32 color, s32 x, s32 y, s32 z);
void create_object_initializes_position_sprite(const RisingEffectObject *init_data, s32 y_position, s32 unused);
void create_rising_score_sprite(const RisingEffectObject *init_data, s32 y_position);

void run_scheduled_three_actor_display(TownScoreCounterBody *controller);
void set_record_flags_when_linked(RisingScoreTextDisplay *text_display);
void update_number_display_record(RisingScoreTextDisplay *text_display);

/* Source word of the frame entry selected by the bounce and slot-machine sprites. */
extern void *score_sprite_initial_value[];
/* The three kind-indexed sources in the Town score image table. */
extern void *score_object_images[3];
/* Address of the imported score-sprite draw callback at 0x8003C558. */
extern u8 score_sprite_draw_callback_address[];

extern u8 D_80095AAD;
extern u8 D_80095AAE;
extern u32 D_8012F140;
extern u8 shop_panel_alternate_sprite_entries[];
extern s32 D_805305A0;
extern s32 D_805305A4;
extern s32 D_805305A8;
extern s32 D_805305AC;
extern s32 D_805305B0;
extern s32 D_805305B4;
typedef struct RootPair {
    char *entries[2];
} RootPair;

extern RootPair shop_display_label_text_pair;
extern RootPair shop_display_counter_buffer_pair;

#endif
