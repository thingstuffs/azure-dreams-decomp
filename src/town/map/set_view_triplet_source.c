#include "common.h"

#include "slus.h"
#include "town/map/camera.h"
#include "town/map.h"

/* Bind the view to the supplied position and retain its pointer as the town view source. */
void set_view_triplet_source(IntVector3 *source) {
    bind_view_triplet_source(source);
    town_view_triplet_source = source;
}
