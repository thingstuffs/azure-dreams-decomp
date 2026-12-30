#include "common.h"
#include "game.h"
#include "shared/def_table.h"
#include "engine/entity.h"
#include "slus.h"
#include "town/shop.h"

#include "town/shop/position.h"
#include "engine/text.h"
#include "town/shop/object.h"

/* Show the spell's name and effective level and position its element icon on the same row. */
void populate_spell_display_row(ActorAbility *ability, ItemMenuPart **parts, s32 row_index) {
    u8 text_buffer[12];
    s32 icon_id;
    s32 text_y = row_index * 16 + 216;
    SpellDefinition *entry = &spell_definitions[ability->id];

    set_display_entry_text_and_position(parts[row_index + MONSTER_PANEL_DETAIL_NAME_BASE], entry->normal_name,
                                        GLYPH_BASE_STYLE, 88, text_y);
    set_menu_part_text_at(parts[row_index + MONSTER_PANEL_DETAIL_VALUE_BASE],
                          format_ability_level_text(ability->effective_level, text_buffer), GLYPH_BASE_STYLE, 160,
                          text_y);
    icon_id = get_low_flag_priority(entry->element_flags);
    parts[row_index + MONSTER_PANEL_DETAIL_ICON_BASE]->handler = test_spell_element_pattern(ability->id) != 0
                                                                     ? get_patterned_display_icon(icon_id)
                                                                     : get_unpatterned_display_icon(icon_id);
    parts[row_index + MONSTER_PANEL_DETAIL_ICON_BASE]->position->x = -48;
    parts[row_index + MONSTER_PANEL_DETAIL_ICON_BASE]->position->y = row_index * 16 + 103;
}
