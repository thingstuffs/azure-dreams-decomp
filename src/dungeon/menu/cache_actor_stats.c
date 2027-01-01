/* Format the experience gauge and combat stats for the player and familiars. The player panel shows equipment bonuses and the familiar panel shows MP and species. */
/* Format the experience gauge and combat stats for the player and familiars. The player panel shows equipment bonuses and the familiar panel shows MP and species. */
#include "engine/util.h"
#include "dungeon/player.h"
#include "town/shop/position.h"
#include "slus.h"
#include "sdk/libc.h"
#include "dungeon/actor.h"
#include "dungeon/menu_cache_stats.h"
#include "engine/effect.h"
#include "engine/text.h"
#include "town/shop/stat_display.h"
#include "town/shop.h"
#include "town/shop/object.h"

/* Append experience markers and restore the default text style. */
char *format_cached_gauge_text(char *output, ActorRecord *actor) {
    u32 gauge_fill;
    u32 has_half;
    s32 pair_test;
    s16 fill;
    char format_buf[64];
    s16 pair_count;
    s32 pair_index;

    memcpy(output, cached_gauge_prefix, 5);
    strcat(output, uint_to_dec_str(GLYPH_LABEL_STYLE, format_buf));
    gauge_fill = compute_gauge_fill(actor);
    fill = gauge_fill;
    pair_test = fill / 2;
    pair_index = 0;
    if (pair_test > 0) {
        pair_count = pair_test;
        do {
            strcat(output, cached_full_gauge_marker);
            pair_index++;
        } while (pair_index < pair_count);
    }
    has_half = fill & 1;
    if (has_half) {
        strcat(output, cached_half_gauge_marker);
    }
    strcat(output, cached_gauge_suffix);
    strcat(output, uint_to_dec_str(GLYPH_BASE_STYLE, format_buf));
    return output;
}

/* Format the weapon and shield bonuses as two three-digit fields. */
char *format_cached_equipment_bonuses(char *output, ActorRecord *actor) {
    char digits[64];
    s16 attack_bonus;

    memcpy(output, cached_equipment_prefix, 7);
    attack_bonus = get_clamped_attack_bonus(actor);
    format_int_space_padded(attack_bonus, 3, digits);
    strcat(output, digits);
    strcat(output, cached_equipment_separator);
    format_int_space_padded(get_clamped_defense_bonus(actor), 3, digits);
    strcat(output, digits);
    return output;
}

/* Show effective attack and defense with indicators for changes from their baselines. */
char *format_cached_attack_defense(char *output, ActorRecord *actor) {
    char digits[12];
    s32 indicator;
    const char *defense_separator;

    memcpy(output, cached_comparison_prefix, 3);
    indicator = compare_values_to_display_code(actor->creature.base_attack, actor->creature.current_attack);
    if (indicator != STAT_UNCHANGED) {
        strcat(output, cached_comparison_marker_separator);
        strcat(output, uint_to_dec_str(indicator, digits));
    }
    strcat(output, cached_comparison_attack_separator);
    format_int_space_padded(actor->creature.current_attack, 3, digits);
    strcat(output, digits);
    strcat(output, cached_comparison_marker_separator);
    strcat(output, uint_to_dec_str(GLYPH_BASE_STYLE, digits));
    indicator = compare_values_to_display_code(actor->creature.base_defense, actor->creature.current_defense);
    if (indicator != STAT_UNCHANGED) {
        strcat(output, cached_comparison_marker_separator);
        strcat(output, uint_to_dec_str(indicator, digits));
    }
    defense_separator = cached_comparison_defense_separator;
    strcat(output, defense_separator);
    format_int_space_padded(actor->creature.current_defense, 3, digits);
    strcat(output, digits);
    strcat(output, cached_comparison_marker_separator);
    strcat(output, uint_to_dec_str(GLYPH_BASE_STYLE, digits));
    strcat(output, cached_status_separator);
    strcat(output, cached_comparison_base_separator);
    format_int_space_padded(actor->creature.base_attack, 3, digits);
    strcat(output, digits);
    strcat(output, defense_separator);
    format_int_space_padded(actor->creature.base_defense, 3, digits);
    strcat(output, digits);
    return output;
}

/* Populate the status panel with level, HP and the formatted stat lines. */
void draw_cached_actor_stats(ActorRecord *actor, ItemMenuPart **panels) {
    char digits[64];
    char text[64];

    memcpy(text, cached_stat_prefix, 5);

    format_int_space_padded(actor->creature.level, 2, digits);
    convert_string_digits_to_small_glyphs(digits);
    strcat(text, digits);
    strcat(text, cached_stat_suffix);
    strcat(text, cached_stat_line_break);

    format_int_space_padded(actor->creature.hp, 3, digits);
    strcat(text, digits);
    strcat(text, cached_stat_separator);

    format_int_space_padded(actor->creature.max_hp, 3, digits);
    strcat(text, digits);

    set_menu_part_text_at(panels[PLAYER_PANEL_VITALS], text, GLYPH_BASE_STYLE, 108, 152);
    set_menu_part_text_at(panels[STATUS_PART_STAT_LABELS], cached_stat_column_labels, GLYPH_BASE_STYLE, 72, 184);
    set_menu_part_text_at(panels[PLAYER_PANEL_GAUGE], format_cached_gauge_text(text, actor), GLYPH_BASE_STYLE, 72,
                          200);
    set_menu_part_text_at(panels[STATUS_PART_STAT_VALUES], format_cached_attack_defense(text, actor), GLYPH_BASE_STYLE,
                          72, 184);
    set_menu_part_text_at(panels[PLAYER_PANEL_BONUSES], format_cached_equipment_bonuses(text, actor), GLYPH_BASE_STYLE,
                          72, 176);
}

/* Draw the party actor version with HP, MP and a species label. */
void draw_party_actor_stats(ActorRecord *actor, ItemMenuPart **panels) {
    char digits[64];
    char text[64];
    const char *species_name;
    s32 text_style;

    memcpy(text, cached_stat_prefix, 5);

    format_int_space_padded(actor->creature.level, 2, digits);
    convert_string_digits_to_small_glyphs(digits);
    strcat(text, digits);
    strcat(text, cached_stat_suffix);
    strcat(text, cached_stat_line_break);

    format_int_space_padded(actor->creature.hp, 3, digits);
    strcat(text, digits);
    strcat(text, cached_stat_separator);

    format_int_space_padded(actor->creature.max_hp, 3, digits);
    strcat(text, digits);
    strcat(text, cached_hp_mp_break);

    format_int_space_padded(actor->creature.mp, 3, digits);
    strcat(text, digits);
    strcat(text, cached_stat_separator);

    format_int_space_padded(actor->creature.max_mp, 3, digits);
    strcat(text, digits);

    set_menu_part_text_at(panels[MONSTER_PANEL_VITALS], text, GLYPH_BASE_STYLE, 108, 152);
    species_name = monster_get_species_name_text(normalize_monster_status_species_code(actor->creature.species));
    text_style = GLYPH_BASE_STYLE;
    if (actor->creature.town_monster_slot >= TOWN_MONSTER_FREE_THRESHOLD) {
        text_style = GLYPH_REDUCED_STYLE;
    }
    set_display_entry_text_and_position(panels[MONSTER_PANEL_SPECIES], species_name, text_style, 104, 152);
    set_menu_part_text_at(panels[MONSTER_PANEL_GAUGE], format_cached_gauge_text(text, actor), GLYPH_BASE_STYLE, 72,
                          200);
    set_menu_part_text_at(panels[STATUS_PART_STAT_LABELS], cached_stat_column_labels, GLYPH_BASE_STYLE, 72, 184);
    set_menu_part_text_at(panels[STATUS_PART_STAT_VALUES], format_cached_attack_defense(text, actor), GLYPH_BASE_STYLE,
                          72, 184);
}
