#include "common.h"
#include "town/devkit.h"


/* Scale the stored value by eight and add the scale base word. */
void scale_stored_value_and_base(void) {
    D_80702C14[0] = (D_80702C14[0] * 8) + devkit_scale_base;
}
