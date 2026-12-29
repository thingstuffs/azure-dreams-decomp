#ifndef SHARED_SPRITE_PART_COMMAND_H
#define SHARED_SPRITE_PART_COMMAND_H
/* Texture corner and size in texels, also filled on its own by glyph_id_to_rect. */
typedef struct SpritePartTextureRect {
    unsigned char u0, v0, width, height;
} SpritePartTextureRect;

/* Twelve-byte sprite part command: SpriteFrameState.source points at a list of them, and the sprite part
 * renderers (draw_transformed_sprite_parts, draw_sprite_parts_as_quad_grid, draw_wave_distorted_sprite,
 * render_rotated_effect_quads) advance by 12. */
enum SpritePartFlags {
    SPRITE_PART_FLIP_X = 0x1,      /* mirrored left to right; SPRITE_FLIP_X of the sprite turns it back */
    SPRITE_PART_FLIP_Y = 0x2,      /* mirrored top to bottom; SPRITE_FLIP_Y of the sprite turns it back */
    SPRITE_PART_CHANGED = 0x8,     /* in the first command of a list: its pages were changed once already
                                    * (offset_sprite_part_chains, with the palettes; set_sprite_parts_texture_page) */
    SPRITE_PART_CALLBACK = 0x20,   /* data.callback draws the part; there are no texture bytes */
    SPRITE_PART_OTHER_PAGE = 0x40, /* the texture stands apart from the sprite's own: it is not uploaded with the frame, and
                                    * offset_sprite_part_chains moves its page by an amount of its own */
    SPRITE_PART_LAST = 0x80        /* ends the list; the byte is negative then */
};
struct ObjectPosition;
struct SpriteFrameState;
struct SpritePartCommand;

/* Attachment callback of a sprite part command with SPRITE_PART_CALLBACK, called as callback(context, position, sprite, part,
 * packet) with the drawing node's body, its ObjectPosition and SpriteFrameState, the command and the next free
 * packet.  It returns an address: the next free packet (a KSEG0 address, negative as an int), or the
 * physical (positive) address of the command after which to go on.  draw_transformed_sprite_parts,
 * draw_sprite_parts_as_quad_grid and project_sprite_commands take either; draw_wave_distorted_sprite, render_rotated_effect_quads, build_textured_sprite_strips
 * and project_sprite_entries_to_quads take the result only as the next packet. transform_sprite_parts_to_quads,
 * render_textured_effect_parts, project_textured_quad_or_callback and draw_sprite_clipped pass no packet and drop
 * the result, so the type has no parameter list. */
typedef void *(*SpritePartCallback)();

typedef struct SpritePartCommand {
    unsigned char flags, code;
    signed char offset_x, offset_y; /* signed offsets of the part from the sprite origin */
    unsigned short tpage, clut; /* with SPRITE_PART_CALLBACK, clut is the number of the attachment point (find_flagged_record_by_id) */
    /* UNION: SPRITE_PART_CALLBACK in the flags of the command says which member it holds. draw_transformed_sprite_parts,
     * draw_sprite_parts_as_quad_grid, draw_wave_distorted_sprite and render_rotated_effect_quads walk the command list
     * of a sprite, test the flag of each command first, and read the texture bytes when it is clear and the callback
     * when it is set. */
    union {
        SpritePartTextureRect texture;
        SpritePartCallback callback;
    } data;
} SpritePartCommand;

/* The result of a SpritePartCallback that sends the drawer to a command: its address without the top bit. The drawing goes on
 * with the command after it. */
#define SPRITE_PART_JUMP(command) ((void *)((u32)(command) & 0x7FFFFFFF))
#define SPRITE_PART_IS_JUMP(result) ((s32)(result) > 0)
#define SPRITE_PART_JUMP_TARGET(result) ((SpritePartCommand *)((u32)(result) | 0x80000000))

/* Texture-only commands copied by the spell updater at halfword alignment. */
typedef struct SpritePartTexture {
    signed char flags; /* negative in the last record of a list */
    unsigned char code;
    signed char offset_x, offset_y;
    unsigned short tpage, clut;
    SpritePartTextureRect rect;
} SpritePartTexture;

/* Flags, code and offsets of the one part of a terrain tile effect: the last part of its list, a textured quad 8 units left of
 * and above the origin. The three creators store it as one number; a store for each of the four members gives other code. */
#define TILE_PART_HEAD 0xF8F82CC0

/* The texture byte offset selects the code field of SpritePartCommand. */
enum SpritePartByte {
    SPRITE_PART_CODE_OFFSET = 1, /* Read the drawing command byte immediately after the sprite part flags */
};

/* Byte stride of a SpritePartCommand in a sprite source list. */
enum SpritePartSize {
    SPRITE_PART_COMMAND_BYTES = 12, /* Copy or skip one complete sprite part command */
};

#endif
