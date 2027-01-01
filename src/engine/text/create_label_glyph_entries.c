#include "slus.h"
#include "common.h"
#include "engine/audio/sequence.h"
#include "engine/util.h"
#include "sdk/libc.h"

#include "engine/resource.h"
#include "shared/sprite_part_command.h"

/* Build a label's glyph commands in a new node body; if the text yields none, mark it for removal and return NULL. */
SpritePartTexture *create_label_glyph_entries(const char *text, s32 glyph_style) {
    SpritePartTexture *entries;

    entries = alloc_node_body(0x100);
    if (entries != NULL) {
        if (decode_fullwidth_text(entries, text, glyph_style) != NULL) {
            if (count_sprite_part_commands(entries) < 0x16) {
                return entries;
            }
            puts(text);
            return entries;
        }
        flag_object_for_removal(entries);
        entries = NULL;
    }

    return entries;
}
