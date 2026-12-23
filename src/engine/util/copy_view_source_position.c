/* Copies three shorts (x, y, z) from a nested pointer into g_game_work at offsets
 * 0xBC, 0xBE and 0xC0, the ones copy_camera_position_from_object writes too:
 * source is a pointer to a struct whose offset 0 holds a pointer to a small
 * struct of three shorts at offsets 0x0/0x2/0x4. */

#include "shared/vec3s.h"

struct S_Src {
    struct Vec3s *ptr; /* offset 0x0 */
};

/* g_game_work is declared here with its own local layout and size on purpose; without it the access does not match. */
extern struct {
    char pad[0xBC];
    short field_BC;
    short field_BE;
    short field_C0;
} g_game_work;

/* Copies the nested position into the global state. */
#include "engine/util.h"

void copy_view_source_position(struct S_Src *source)
{
    struct Vec3s *position = source->ptr;

    g_game_work.field_BC = position->x;
    g_game_work.field_BE = position->y;
    g_game_work.field_C0 = position->z;
}
