#ifndef SLUS_RENDER_WORDS_H
#define SLUS_RENDER_WORDS_H

/* Present C interface; historical filename and TU boundary remain inferred. */
#include "common.h"
#include "engine/window/attached_message_window.h"
#include "engine/node/allocation.h"
#include "engine/node/registration.h"
#include "engine/window.h"

/* The import declares the first 12 bytes of the 0x54-byte template. */
extern const u8 attached_node_default_parameters[12];
extern s16 attached_node_variant_data[];
extern u8 attached_node_default_render_data[12];

#endif
