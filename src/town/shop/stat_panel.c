#include "town/data.h"
#include "sdk/libc.h"
/* Initialize display entries and draw entity statistics panels. */
#include "town/shop/stat_panel.h"
#include "shared/monster_ids.h"
#include "engine/text.h"
#include "dungeon/system.h"
#include "slus.h"
#include "town/shop.h"
#include "engine/texture/sprite_part_list.h"

/* On completion, clear both handles, update the cache and upload the texture. Upload the palette only for a nonzero
 * slot. Always clear the image buffer pointer last. */
void complete_display_transfer(ShopFirstCallbackObject *status) {
    s32 table_index;
    RECT rect;
    SpritePartCommand *texture;
    s16 *slot_table;

    if (status->completion_handle != 0) {
        DrawSync(GPU_SYNC_WAIT);
        slot_table = display_resource_cache_keys;
        table_index = status->slot_index;
        texture = status->texture;
        status->read_handle = 0;
        status->completion_handle = 0;
        slot_table[table_index * STATUS_KEY_STRIDE] = status->species_code;
        slot_table[(status->slot_index * STATUS_KEY_STRIDE) + STATUS_KEY_PALETTE] = status->palette_index;

        rect.x = (texture->data.texture.u0 >> 2) + ((texture->tpage << 6) & TPAGE_VRAM_X_MASK);
        rect.y = texture->data.texture.v0 + ((texture->tpage * 0x10) & TPAGE_VRAM_Y_MASK);
        rect.w = texture->data.texture.width >> 2;
        rect.h = texture->data.texture.height;
        LoadImage(&rect, status->image_buffer);
        if (status->slot_index != CACHED_STATUS_PLAYER_SLOT) {
            u16 palette_y;
            s32 palette_index;
            u32 *data_base;

            rect.x = (texture->clut & CLUT_COLUMN_MASK) * 0x10;
            palette_y = texture->clut;
            rect.w = PALETTE_COLORS;
            rect.h = 1;
            palette_y >>= CLUT_Y_SHIFT;
            rect.y = palette_y;

            palette_index = status->palette_index;
            data_base = status->image_buffer;

            LoadImage(&rect, &data_base[palette_index * 8 + 0x80]);
        }
        DrawSync(GPU_SYNC_WAIT);
    }
    status->image_buffer = NULL;
}

/* Place the shared sprites and supplied texture at (-56, 8) and the actor's patterned element icon at (-16, 22). */
void initialize_three_display_entries(ActorRecord *actor, ItemMenuPart **entries, SpritePartCommand *texture) {
    s32 entry_offset = 8;

    entries[STATUS_PART_SHARED_SPRITE]->position->x = -0x38;
    entries[STATUS_PART_SHARED_SPRITE]->position->y = entry_offset;
    entries[STATUS_PART_SHARED_SPRITE]->handler = &status_display_shared_sprite_commands[0];

    entries[STATUS_PART_PICTURE]->position->x = -0x38;
    entries[STATUS_PART_PICTURE]->position->y = entry_offset;
    entries[STATUS_PART_PICTURE]->handler = texture;

    entries[MONSTER_PANEL_ELEMENT]->position->x = -0x10;
    entries[MONSTER_PANEL_ELEMENT]->position->y = 0x16;
    entries[MONSTER_PANEL_ELEMENT]->handler = lookup_patterned_display_icon(get_actor_element_priority(actor));
}

/* Return the first town status label in town. Elsewhere choose a label from the actor's status. */
char *get_monster_status_label(ActorRecord *actor) {
    if (runtime_dispatch_state.mode != SCENE_CATEGORY_TOWN) {
        /* linked against the dungeon program; no path to it found in the town */
        return select_status_text(actor);
    }
    return shop_mode_one_status_labels[0];
}

/* Display the actor's name and status label together on part 4. */
void draw_formatted_monster_status_text(ActorRecord *actor, ItemMenuPart **display) {
    u8 text[64];

    memcpy(text, status_name_line_prefix_text, 5);
    strcat(text, actor->creature.name);
    strcat(text, monster_status_name_separator_text);
    strcat(text, get_monster_status_label(actor));
    set_display_entry_text_and_position(display[MONSTER_PANEL_NAME], text, GLYPH_BASE_STYLE, 0x47, 0x88);
}

/* Gives Kewne for the guide of the first visit and every other species unchanged. */
s32 normalize_monster_status_species_code(s32 species) {
    s32 mapped_value;

    mapped_value = MONSTER_KEWNE;
    if (species != MONSTER_KEWNE_FIRST_VISIT) {
        mapped_value = species;
    }
    return mapped_value;
}

/* Display level, HP, MP, species, experience progress and current attack and defense compared with their base
 * values. */
void draw_entity_stats_panel(ActorRecord *entity, ItemMenuPart **panel) {
    char number_text[0x40];
    char text[0x40];
    const char *species_name;
    s32 text_style;

    memcpy(text, level_line_indent, 5);
    format_int_space_padded(entity->creature.level, 2, number_text);
    convert_string_digits_to_small_glyphs(number_text);
    strcat(text, number_text);
    strcat(text, level_line_break_text);
    strcat(text, hp_label_text);

    format_int_space_padded(entity->creature.hp, 3, number_text);
    strcat(text, number_text);
    strcat(text, stat_pair_separator);

    format_int_space_padded(entity->creature.max_hp, 3, number_text);
    strcat(text, number_text);
    strcat(text, hp_mp_stat_line_separator);

    format_int_space_padded(entity->creature.mp, 3, number_text);
    strcat(text, number_text);
    strcat(text, stat_pair_separator);

    format_int_space_padded(entity->creature.max_mp, 3, number_text);
    strcat(text, number_text);

    set_menu_part_text_at(panel[MONSTER_PANEL_VITALS], text, GLYPH_BASE_STYLE, 0x6C, 0x98);
    species_name = monster_get_species_name_text(normalize_monster_status_species_code(entity->creature.species));
    text_style = GLYPH_BASE_STYLE;
    if (entity->creature.town_monster_slot >= TOWN_MONSTER_FREE_THRESHOLD) {
        text_style = GLYPH_REDUCED_STYLE;
    }
    set_display_entry_text_and_position(panel[MONSTER_PANEL_SPECIES], species_name, text_style, 0x68, 0x98);
    set_menu_part_text_at(panel[STATUS_PART_STAT_LABELS], attack_defense_labels, GLYPH_BASE_STYLE, 0x48, 0xB8);
    set_menu_part_text_at(panel[MONSTER_PANEL_GAUGE], format_gauge_text(text, entity), GLYPH_BASE_STYLE, 0x48, 0xC8);
    set_menu_part_text_at(panel[STATUS_PART_STAT_VALUES], format_compared_stat_pairs(text, entity), GLYPH_BASE_STYLE,
                          0x48, 0xB8);
}
