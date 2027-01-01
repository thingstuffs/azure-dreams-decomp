#ifndef FRONTEND_SETTINGS_H
#define FRONTEND_SETTINGS_H
struct ObjectPosition;
struct SpriteFrameState;
/* Prototypes of the functions defined in src/frontend/settings/. */

#include "common.h"
#include "engine/menu.h"
#include "shared/transition_slots.h"
#include "shared/entity.h"
#include "shared/sprite_frame_state.h"
#include "frontend/settings/controller_body.h"

/* One of the ten light spots that update_title_lens_flare makes anew for every frame. */
typedef struct LensFlareSpotBody {
    /* PAD: Bytes 0x00-0x0B keep the body layout.
     * Nothing uses them after the node is cleared. Observed from creation to removal. */
    u8 pad_00[0x0C];
    s16 index; /* place in the row of spots; written, never read */
} LensFlareSpotBody;

enum TitleFlarePhase {
    TITLE_FLARE_BRIGHTEN = 0,
    TITLE_FLARE_ROTATE = 1,
    TITLE_FLARE_STOP = 0xFF
};

/* The lens flare of the title screen: ten spots on a line through the middle of the screen that turns. */
typedef struct TitleLensFlareBody {
    /* 0x00 */ TitleMenuBody *owner;
    /* 0x04 */ s32 color;
    /* 0x08 */ s16 phase; /* enum TitleFlarePhase */
    /* 0x0A */ u16 ticks;
    /* 0x0C */ u8 pad_0C[2];
    /* 0x0E */ s16 angle;
} TitleLensFlareBody;

/* Settings screen body created by create_settings_screen and read by its callbacks. */
typedef struct Menu {
    /* 0x00 */ TransitionSlot fade;
    /* 0x08 */ s16 state;
    /* 0x0A */ s16 timer;
    /* 0x0C */ s16 row;
    /* 0x0E */ s16 color_channels[3];
    /* 0x14 */ s16 blend_mode;
    /* 0x16 */ u16 flags;
} SettingsScreenBody;

/* Bits of SettingsScreenBody.flags. */
enum SettingsScreenFlags {
    SETTINGS_SECONDARY_CHOICE = 0x1, /* Brighten the second label when the alternate selector reads a set bit */
    /* Brighten the enabled choice and clear party protection when the setting is saved */
    SETTINGS_ALLOW_PARTY_ATTACK = 0x2,
    SETTINGS_CLOSE_CHILDREN = 0x8000, /* The children of the screen remove themselves */
};

/* SettingsScreenBody.color_channels follows the byte order of the saved colour. */
enum SettingsColorChannel {
    CHANNEL_RED = 0, /* Edit the red component of the menu colour */
    CHANNEL_GREEN = 1, /* Edit the green component of the menu colour */
    CHANNEL_BLUE = 2, /* Edit the blue component of the menu colour */
};

/* The settings screen copies each 0x30-byte label into its callback node. */
typedef struct ColorEffect {
    u16 state;
    u16 timer;
    u8 *text;
    u8 pad_08[4];
    SettingsScreenBody *owner;
    s32 color;
    s16 x;
    s16 y;
    s16 blend_mode;
    s16 clut;
    u16 flags;
    u8 pad_1E[2];
    s32 flag_mask_index;
    u32 choice_index;
    u8 pad_28[8];
} ColorEffect;

/* Values of ColorEffect.choice_index. */
enum LabelChoice {
    LABEL_WHEN_CLEAR = 0, /* Brighten the first label when the selected flag is clear and dim it when set */
    LABEL_WHEN_SET = 1, /* Brighten the second label when the selected flag is set and dim it when clear */
};

/* Values of ColorEffect.state. */
enum LabelCycleState {
    /* Hold the neutral tint until the delay expires, then enable blending and start the fade at gray 192 */
    LABEL_HOLD_NEUTRAL = 0,
    LABEL_DIM = 1, /* Dim each channel by 16 per tick until the label reaches black */
    LABEL_HOLD_BLACK = 2, /* Keep the label black for 60 ticks before brightening */
    LABEL_BRIGHTEN = 3, /* Brighten to gray 192, restore neutral color and clear the blend flag for a 90-tick pause */
};

/* Display entry body shared by the settings table callbacks. Creating one copies a 40-byte body; the
 * callbacks use its owner, panel and index. */
typedef struct MainTitleValueEntry {
    s16 flags;
    u8 pad_02[2];
    SettingsScreenBody *owner;
    MenuLinePanel panel;
    s32 slider_index;
    u8 pad_1C[0xC];
} MainTitleValueEntry;

struct MainTitleValueEntry;
struct TitleMenuBody;
struct SettingsPositionPair;

/* build_settings_sprite_tiles.c */
s32 build_settings_sprite_tiles(SettingsScreenBody *node_data, struct ObjectPosition *position,
                                struct SpriteFrameState *unused_sprite);

/* create_title_menu.c */
void create_title_menu(void);

struct ObjectNodeHeader;
struct SettingsOwnerLinkedBody;
/* create_settings_sprite_object.c */
struct ObjectNodeHeader *create_settings_sprite_object(
    struct SettingsPositionPair *position,
    void (*update_callback)(struct SettingsOwnerLinkedBody *, struct ObjectPosition *, struct SpriteFrameState *),
    struct SpritePartCommand *sprite_source, SettingsScreenBody *owner);

/* handle_settings_menu_input.c */
void handle_settings_menu_input(SettingsScreenBody *menu);

/* create_settings_color_effect.c */
void create_settings_color_effect(void (*update)(ColorEffect *), const ColorEffect *template);

/* create_settings_value_entry.c */
void create_settings_value_entry(void (*update)(MainTitleValueEntry *), const MainTitleValueEntry *template);

/* initialize_settings_screen.c */
void create_settings_screen(void);

/* update_color_channel_entry.c */
void update_color_channel_entry(MainTitleValueEntry *entry);

/* load_signed_state.c */
void update_settings_color_cycle(struct ColorEffect *effect);

/* update_volume_slider_entry.c */
void update_volume_slider_entry(struct MainTitleValueEntry *value_entry);

/* update_packed_color_entry.c */
void update_packed_color_entry(MainTitleValueEntry *destination);

/* remove_value_entry_with_marked_source.c */
void remove_value_entry_with_marked_source(MainTitleValueEntry *value_entry);

/* draw_title_background.c */
s32 draw_title_background(struct TitleMenuBody *menu, struct ObjectPosition *position,
                          struct SpriteFrameState *unused_sprite);

/* update_settings_effect.c */
void update_title_lens_flare(TitleLensFlareBody *effect);

/* update_settings_effect_color.c */
void update_settings_effect_color(struct ColorEffect *effect);

/* update_title_menu_item.c */
void update_title_menu_item(TitleMenuSpriteBody *effect, ObjectPosition *motion, SpriteFrameState *sprite);

/* update_title_menu.c */
void update_title_menu(TitleMenuBody *menu, ObjectPosition *position);

/* update_title_menu_cursor.c */
void update_title_menu_cursor(TitleMenuSpriteBody *effect, ObjectPosition *position, SpriteFrameState *sprite);

/* Remove a callback object when its linked owner is marked. */
void remove_record_with_marked_owner(struct SettingsOwnerLinkedBody *body, struct ObjectPosition *position,
                                     struct SpriteFrameState *sprite);
void remove_effect_with_marked_owner(ColorEffect *body);

/* Volume slider levels, 0 to 0x100: sequence music, sound effects, and sound read from the disc. */
extern s32 volume_slider_levels[3];
void update_title_menu_highlight(struct MenuLineBody *body);

/* The audio and RGB sliders share an inclusive endpoint one step above the largest byte. */
#define SETTINGS_SLIDER_MAX 0x100 /* Use the rightmost slider position for full volume or a saturated colour channel */

/* The settings and title renderers share the tiled background layout. */
enum TitleBackgroundLayout {
    TITLE_BACKGROUND_ROWS = 2, /* Draw two rows of 256-pixel tiles for each layer */
    TITLE_BACKGROUND_OT = 495, /* Queue background sprites and their draw modes in the last scene depth bucket */
    TITLE_BACKGROUND_CLUT_Y = 496, /* Select the palette row used by both versions of the background */
};

/* The volume slider index selects a level in volume_slider_levels. */
enum VolumeSliderIndex {
    SLIDER_SEQUENCE = 0, /* Adjust the music played by the sequence player */
    SLIDER_EFFECTS = 1, /* Change voice gain and play the coin sound as a preview */
    SLIDER_CD = 2, /* Set playback volume for sound streamed from the CD */
};

#endif
