#include "cop.h"
#include "board.h"

#define HALF_W  (DECK_W_CM / 2.0f)
#define HALF_H  (DECK_H_CM / 2.0f)

void COP_Compute(const float f[4], float *sum, float *x_cm, float *y_cm)
{
    float total = f[0] + f[1] + f[2] + f[3];

    *sum = total;
    *x_cm = 0.0f;
    *y_cm = 0.0f;
    if (total < NO_LOAD_THRESHOLD) {
        return;
    }

    float right = f[1] + f[3];
    float left  = f[0] + f[2];
    float top   = f[0] + f[1];
    float bot   = f[2] + f[3];

    *x_cm = ((right - left) / total) * HALF_W;
    *y_cm = ((top - bot) / total) * HALF_H;
}
