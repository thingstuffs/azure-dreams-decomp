#ifndef ENGINE_MENU_ANIMATED_PANEL_H
#define ENGINE_MENU_ANIMATED_PANEL_H
#include "common.h"
#include "shared/object_node.h"
#include "shared/menu_display.h"

struct SpritePartTexture;

/* The 13 resident records pair a texture command list with a style mask. */
typedef struct MenuPanelStyle {
    struct SpritePartTexture *commands;
    s32 mask;
} MenuPanelStyle;

extern MenuPanelStyle menu_mask_value_records[13];

/* Panel and backdrop chains link the preceding display directly. */
typedef struct AnimatedPanelLink {
    void *draw_commands;
    MenuDisplayBlock *block;
    DisplayPositionWords *vector;
    struct AnimatedPanelLink *next;
} AnimatedPanelLink;

typedef struct AnimatedPanelElement {
    MenuDisplayBlock block;
    AnimatedPanelLink link;
} AnimatedPanelElement;

/* The panel builds the label background in a separate node body. */
typedef struct {
    u8 background_commands[0x60];
} Template96;

typedef struct AnimatedMenuPanelBody {
    u16 flags;
    u8 pad_02[2];
    s16 target_x;
    s16 target_y;
    Template96 *template_buffer;
    u8 pad_0C[8];
    Template96 *background;
    struct SpritePartTexture *label;
    struct SpritePartTexture *style_commands;
    AnimatedPanelElement elements[4];
    DisplayPositionWords vector;
} AnimatedMenuPanelBody;
typedef struct AnimatedMenuPanelNode {
    ObjectNodeHeader header;
    AnimatedMenuPanelBody body;
} AnimatedMenuPanelNode;
void init_menu_record_from_template(AnimatedMenuPanelBody *panel, Template96 *dst, u32 value, u32 unused_word);
void ease_panel_toward_target(AnimatedMenuPanelBody *position);
#endif
