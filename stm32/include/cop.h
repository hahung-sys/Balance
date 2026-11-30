#ifndef COP_H
#define COP_H

// f[0] trên-trái, f[1] trên-phải, f[2] dưới-trái, f[3] dưới-phải.
// Tổng lực dưới ngưỡng không tải thì x = y = 0.
void COP_Compute(const float f[4], float *sum, float *x_cm, float *y_cm);

#endif
