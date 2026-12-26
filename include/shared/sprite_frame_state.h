#ifndef SHARED_SPRITE_FRAME_STATE_H
#define SHARED_SPRITE_FRAME_STATE_H
/* Sprite/frame subrecord passed to func_80047784: the "sprite part" an object node points at through
 * ObjectNodeHeader.unk_0C (allocate_list_node puts it at node+0xF4 / +0x100 / +0x10C by flags). The
 * constructor and minigame selector both replace/read +2C frame tables. Byte +24/+25 and word +28 retain offset names until their roles are
 * proven. Named fields: color high: the whole word is copied into the primitive's rgb+code word and +0F
 * receives the primitive code (engine/graphics/sprite_projection.c); r/g/b written 0x80 (neutral) by 123
 * sites. tpage_abr high: when nonzero it replaces the semi-transparency bits of the command's tpage
 * (`tpage_abr + (tpage & 0xFF9F)`); written 0x20/0x60 (abr 1/3 << 5). clut high: copied to the POLY_FT4 clut
 * halfword; written 0x7DCF-style getClut() ids. angle_x/y/z high: the SVECTOR passed to RotMatrix. scale_x/y
 * high: the VECTOR passed to ScaleMatrix (vz = ONE); written 0x1000 (ONE) by 148 / 151 sites. */
#ifndef ONE
#define ONE 4096                  /* libgte fixed-point 1.0 */
#endif

/* GPU color/command word embedded in SpriteFrameState; sprite constructors initialize it. */
/* UNION: update_following_color_blend_effect compares and stores the red byte of its tint colour (c.r) and
 * adds one step to all three colour bytes through the whole word (word) of the same sprite colour. */
typedef union SpriteColor {
    unsigned int word; /* packed little-endian R/G/B/command word copied into the primitive */
    struct { unsigned char r /* red modulation byte; 0x80 is neutral */, g /* green modulation byte; 0x80 is neutral */, b /* blue modulation byte; 0x80 is neutral */, code; /* GPU primitive command byte */ } c;
} SpriteColor;

struct SpriteBundle;

/* SpriteFrameState.tpage_abr: semi-transparency bits of the texture page. */
#define BLEND_ADD 0x20 /* background + sprite */
#define BLEND_SUBTRACT 0x40 /* background - sprite */
#define BLEND_ADD_QUARTER 0x60 /* background + sprite / 4 */
#define BLEND_MASK 0x60 /* these bits of a texture page; a sprite with a blend mode of its own clears them in the page of each part */

/* SpriteColor: a texture is drawn unchanged when every channel is 0x80. */
#define COLOR_NEUTRAL 0x808080
#define COLOR_NEUTRAL_LEVEL 0x80

/* A palette id: the palette's first pixel is at x (a multiple of 16) and y of video memory. */
#define CLUT_ID(x, y) (((y) << 6) | ((x) >> 4))
/* The difference between a palette id and the one n rows below it. A sprite's own id is added to that of each of its parts, so it can be such a difference;
 * two rows above a character's palette is the one it is drawn with while translucent. */
#define CLUT_ROWS(n) ((n) << 6)

/* SpriteFrameState.flags. */
#define SPRITE_FLIP_X 0x1 /* mirrored left to right; combined with the same bit of each sprite part */
#define SPRITE_FLIP_Y 0x2 /* mirrored top to bottom; combined with the same bit of each sprite part */
#define SPRITE_SEMI_TRANS 0x4 /* draw semi-transparent; read only with SPRITE_SET_SEMI_TRANS */
#define SPRITE_SET_SEMI_TRANS 0x8 /* SPRITE_SEMI_TRANS replaces the semi-transparency of the sprite parts */
#define SPRITE_OWN_CLUT 0x100 /* use the sprite palette alone instead of adding it to the palette of the part */
#define SPRITE_ANIM_PAUSED 0x800 /* the animation does not advance */
#define SPRITE_ANIM_STEPPED 0x1000 /* a new animation frame was selected in this update */
#define SPRITE_ANIM_LOOPED 0x2000 /* the animation went back to its first frame in this update */
#define SPRITE_ANIM_ENDED 0x4000 /* the animation reached its last frame */
#define SPRITE_ANIM_DONE 0x6000 /* the animation looped or ended */
#define SPRITE_OFFSCREEN 0x8000 /* no part of the sprite was visible when it was last projected */
#define SPRITE_SHADE_TEXTURE 0x10 /* the sprite colour shades the texture */
#define SPRITE_UPLOAD_ONCE 0x20 /* the texture is uploaded at the next animation step, then the bit is cleared */
#define SPRITE_UPDATED_THIS_FRAME 0x40 /* the update of this frame is done: animation, bob and boss script steps wait until the next frame or until a frame is selected again */
#define SPRITE_HIDDEN 0x80 /* the draw chains skip the sprite */
#define SPRITE_UPLOAD_ALWAYS 0x200 /* the texture is uploaded at every animation step */
#define SPRITE_DOUBLE_OFFSETS 0x400 /* the part offsets are doubled, and upload_eligible_entries_by_mode uploads the textures */

/* Sprite selection, transform and map-location state referenced by an object header.
 * allocate_list_node reserves it; sprite constructors and set_sprite_animation_frame initialize its contents. */
typedef struct SpriteFrameState {
    /* 0x00 */ void *frame_entry; /* selected frame/source entry; set_sprite_animation_frame reads its leading halfword for the rate */
    /* 0x04 */ signed char frame_index; /* current source/frame entry index, stored by the selection helpers */
    /* 0x05 */ signed char frame_ticks; /* animation rate byte; frame selection divides by animation_tick_scale, source selection copies the table-base byte */
    /* 0x06 */ short depth_bias; /* signed depth-sort bias subtracted from projected depth before ordering-table selection */
    /* 0x08 */ void *source; /* sprite command/attachment source referenced by the renderer */
    /* 0x0C */ SpriteColor color; /* packed red, green, blue and GPU command byte; 0x80 is neutral per color channel */
    /* 0x10 */ unsigned short tpage_abr; /* texture-page blend override; nonzero values replace tpage bits 5..6 */
    /* 0x12 */ unsigned short clut; /* GPU CLUT identifier copied into textured primitive packets: x / 16 of the palette in bits 0-5, y above, as getClut(x, y) */
    /* 0x14 */ unsigned short flags; /* sprite status/render bits; frame selection clears 0x6000, projection sets 0x8000 */
    /* 0x16 */ unsigned short angle_x; /* X rotation supplied to RotMatrix; 0x1000 units per turn */
    /* 0x18 */ unsigned short angle_y; /* Y rotation supplied to RotMatrix; 0x1000 units per turn */
    /* 0x1A */ unsigned short angle_z; /* Z rotation supplied to RotMatrix; 0x1000 units per turn */
    /* 0x1C */ unsigned short scale_x; /* horizontal scale supplied to ScaleMatrix; 0x1000 = 1.0 */
    /* 0x1E */ unsigned short scale_y; /* vertical scale supplied to ScaleMatrix; 0x1000 = 1.0 */
    /* 0x20 */ unsigned short offset_x; /* sprite width/extent consumed by sprite projection */
    /* 0x22 */ unsigned short offset_y; /* sprite height/extent consumed by sprite projection */
    /* 0x24 */ unsigned char tile_x; /* current map column, in tiles; distinct from ActorRecord MP at +0x24 */
    /* 0x25 */ unsigned char tile_y; /* current map row, in tiles; distinct from ActorRecord MP at +0x25 */
    /* 0x26 */ signed char room_index; /* room lookup result for the sprite tile; signed by opposite-sign compile trial (every function identical, 75 signed value casts drop) */
    /* 0x27 */ unsigned char movement_index; /* room route entry or defeat orbit step */
    /* 0x28 */ struct SpriteBundle **animation_resource; /* slot of the loaded sprite bundle; frame selection follows it to the frame-group list */
    /* 0x2C */ void *frameTable; /* borrowed action/direction table; handlers index it with ((viewAngle + facing + 0x100) >> 9) & 7 */
} SpriteFrameState;

/* The sprite part of a node drawn by draw_linked_lit_meshes, which indexes the map face table with mesh_index.
 * A creator that registers that routine converts the node's sprite slot to this record; all other nodes hold a
 * SpriteFrameState there. The two agree up to +0x07 and from +0x0C to +0x1E. */
typedef struct LitMeshSprite {
    void *frame_entry;
    signed char frame_index;
    unsigned char frame_ticks;
    short depth_bias;
    int mesh_index;
    SpriteColor color;
    unsigned short tpage_abr;
    unsigned short clut;
    unsigned short flags;
    short rotation[3];
    unsigned short scale[3];
} LitMeshSprite;



/* Sprite status flags and signed map index; sparse 0x28 view. */

#endif
