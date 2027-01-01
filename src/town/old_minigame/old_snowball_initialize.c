#include "common.h"
#include "town/scene/collection.h"
#include "town/scene/dialogue.h"
#include "town/scene/object.h"
#include "town/scene/score_sprite_data.h"
#include "town/scene/flags.h"
#include "shared/entity.h"
#include "shared/object_node.h"
#include "shared/sprite_frame_state.h"
#include "town/devkit/old_minigame_imports.h"
#include "town/scene/object/menu_visual_data.h"
#include "town/minigame/position.h"
#include "town/data.h"
#include "engine/text.h"
#include "engine/util.h"
#include "shared/audio_commands.h"

/* Starts the older snowball game: its controller, the actor, and the panel with its lines and texts. */
s32 old_snowball_initialize(void) {
    char *score_label;
    char *header_label;
    TextGlyphBody text_template;
    MenuLineBody rect_record;
    s16 *round_item_count;
    s16 *score_text;
    s32 column_index;
    s32 zero_char;
    s32 color_or_flags;
    ObjectNodeHeader *node;
    TownCollectionSequence *root;
    SpriteFrameState *render_state;
    TownCollectionActor *actor;

    root = NULL;
    old_minigame_SD_Call(AUDIO_FAMILIAR_MAGIC);
    old_minigame_set_packed_2bit_flag(0x3C, CATALOG_MARK_AVAILABLE);
    old_minigame_set_packed_2bit_flag(0x3D, CATALOG_MARK_AVAILABLE);
    node = old_minigame_allocate_list_node(NODE_PLAIN_SPRITE, &old_minigame_node_list);
    if (node != NULL) {
        root = NODE_BODY(node);
        node->update_callback = old_snowball_update_controller;
    }
    node = old_minigame_allocate_list_node(NODE_WITH_ANIMATION | NODE_TOWN_OBJECT, &old_minigame_node_list);
    /* BUG: Nothing here asks whether the root part was allocated. With the node pool exhausted, retail stores
     * through the null root part pointer here; the low 64 KB is mapped on the console, so the store does not fault. */
    root->actor_node = node;
    if (node != NULL) {
        node->update_callback = old_snowball_update_actor;
        old_minigame_register_node(node, old_minigame_project_sprite_chain);
        render_state = node->sprite;
        node->position->x.v = WORLD_UNITS(928);
        node->position->y.v = WORLD_UNITS(480);
        node->position->z.v = WORLD_UNITS(32);
        actor = NODE_BODY(node);
        actor->sequence = root;
        render_state->scale_x = render_state->scale_y = ONE;
        old_minigame_select_sprite_source_entry(render_state, collection_actor_jump_frames, 0);
        render_state->color.word = COLOR_NEUTRAL;
        old_minigame_init_scene_node_mode_2(NODE_BODY(node), node->position, collection_actor_collision_bounds);
    }

    column_index = SNOWBALL_LAST_ROUND;
    zero_char = SNOWBALL_ROUND_TEXT_ZERO;
    score_text = collection_round_score_texts_tail;
    round_item_count = collection_round_item_counts_tail;
    while (column_index >= 0) {
        *round_item_count = 0;
        *score_text = zero_char;
        score_text--;
        column_index--;
        round_item_count--;
    }

    color_or_flags = MINIGAME_PANEL_GRAY;
    rect_record.panel.color = color_or_flags;
    color_or_flags = rect_record.panel.flags;
    *(s32 *)old_snowball_total_score_text = SNOWBALL_TOTAL_TEXT_ZERO; /* a blank and "0" */
    rect_record.panel.x = 48;
    rect_record.panel.y = 160;
    rect_record.panel.width = 224;
    rect_record.panel.height = 34;
    rect_record.panel.blend_mode = BLEND_RATE_SUBTRACT;
    rect_record.state = 0;
    rect_record.timer = 16;
    rect_record.owner = root;
    color_or_flags |= MENU_LINE_SEMI_TRANS | MENU_LINE_HIDDEN;
    rect_record.panel.flags = color_or_flags;
    old_snowball_create_panel_tile(old_snowball_fade_tile_on_completion, &rect_record);

    rect_record.panel.y = 162;
    rect_record.panel.width = 1;
    rect_record.panel.height = 30;
    rect_record.panel.blend_mode = BLEND_RATE_HALF;
    rect_record.panel.color = COLOR_NEUTRAL;
    rect_record.state = 0;
    rect_record.owner = root;
    rect_record.panel.flags |= 0xFFFD;
    column_index = SNOWBALL_TOTAL_COLUMN;
    while (column_index >= 0) {
        rect_record.panel.x = 96 + column_index * 16;
        old_snowball_create_panel_tile(old_snowball_show_tile_until_complete, &rect_record);
        column_index--;
    }

    rect_record.panel.x = 50;
    rect_record.panel.y = 176;
    rect_record.panel.width = 220;
    rect_record.panel.height = 1;
    old_snowball_create_panel_tile(old_snowball_show_tile_until_complete, &rect_record);

    color_or_flags = COLOR_NEUTRAL;
    text_template.color = color_or_flags;
    score_label = collection_score_label_pointer;
    text_template.x = 52;
    text_template.y = 182;
    text_template.blend_mode = BLEND_RATE_ADD_QUARTER;
    text_template.flags = TEXT_HIDDEN;
    text_template.clut = CLUT_ID(0, GLYPH_CLUT_ROW);
    text_template.state = 0;
    text_template.timer = 16;
    text_template.owner = root;
    text_template.text = score_label;
    old_minigame_create_text(old_snowball_retire_text_on_completion, &text_template);

    text_template.y = 164;
    column_index = SNOWBALL_TOTAL_COLUMN;
    while (column_index >= 0) {
        TownCollectionTextUpdate update_callback;

        update_callback = old_snowball_retire_text_on_completion;
        header_label = collection_header_label_ptrs[column_index];
        text_template.x = 100 + column_index * 16;
        text_template.text = header_label;
        old_minigame_create_text(update_callback, &text_template);
        column_index--;
    }

    text_template.x = 244;
    text_template.y = 182;
    text_template.text = old_snowball_total_score_text;
    old_minigame_create_text(old_snowball_update_total_text, &text_template);
    return 0;
}
