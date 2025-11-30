#include <hexagon_protos.h>

#include "dsp_util.hpp"
#include "hexagon_types.h"
#include "hvx_hexagon_protos.h"

#define RSQRT_CONST 0x5f3759df
#define ONE_HALF 0x3f000000
#define THREE_HALVES_QF32 0x6000007f

#define PREFETCH_STRIDE 1

__attribute__((always_inline)) HVX_Vector Q6_Vsf_rsqrt_Vsf(HVX_Vector sline) {
  // Algorithm :
  //
  //   x2 = input*0.5
  //   y  = * (long *) &input
  //   y  = 0x5f3759df - (y>>2)
  //   y  = y*(threehalfs - x2*y*y)

  HVX_Vector rsqrtconst = Q6_V_vsplat_R(RSQRT_CONST);
  HVX_Vector onehalf = Q6_V_vsplat_R(ONE_HALF);
  HVX_Vector threehalfs = Q6_V_vsplat_R(THREE_HALVES_QF32);

  HVX_Vector x2, y, ypower2, temp;

  x2 = Q6_Vqf32_vmpy_VsfVsf(sline, onehalf);
  x2 = Q6_Vqf32_vadd_Vqf32Vsf(x2, Q6_V_vzero());

  y = Q6_Vw_vasr_VwR(sline, 1);
  y = Q6_Vw_vsub_VwVw(rsqrtconst, y);

  ypower2 = Q6_Vqf32_vmpy_VsfVsf(y, y);
  ypower2 = Q6_Vqf32_vadd_Vqf32Vsf(ypower2, Q6_V_vzero());
  temp = Q6_Vqf32_vmpy_Vqf32Vqf32(x2, ypower2);
  temp = Q6_Vqf32_vsub_Vqf32Vqf32(threehalfs, temp);
  temp = Q6_Vqf32_vmpy_VsfVsf(y, Q6_Vsf_equals_Vqf32(temp));

  // 2nd iteration
  y = Q6_Vqf32_vadd_Vqf32Vsf(temp, Q6_V_vzero());
  ypower2 = Q6_Vqf32_vmpy_Vqf32Vqf32(y, y);
  ypower2 = Q6_Vqf32_vadd_Vqf32Vsf(ypower2, Q6_V_vzero());
  temp = Q6_Vqf32_vmpy_Vqf32Vqf32(x2, ypower2);
  temp = Q6_Vqf32_vsub_Vqf32Vqf32(threehalfs, temp);
  temp = Q6_Vqf32_vmpy_Vqf32Vqf32(y, temp);

  // 3rd iteration
  y = Q6_Vqf32_vadd_Vqf32Vsf(temp, Q6_V_vzero());
  ypower2 = Q6_Vqf32_vmpy_Vqf32Vqf32(y, y);
  ypower2 = Q6_Vqf32_vadd_Vqf32Vsf(ypower2, Q6_V_vzero());
  temp = Q6_Vqf32_vmpy_Vqf32Vqf32(x2, ypower2);
  temp = Q6_Vqf32_vsub_Vqf32Vqf32(threehalfs, temp);
  temp = Q6_Vqf32_vmpy_Vqf32Vqf32(y, temp);

  return Q6_Vsf_equals_Vqf32(temp);
}

__attribute__((always_inline)) HVX_Vector Q6_Vsf_vrsum_Vqf32(HVX_Vector vin) {
  HVX_VectorPair vsum_pair = Q6_W_vshuff_VVR(vin, vin, 64);
  vin = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(vsum_pair), Q6_V_hi_W(vsum_pair));

  vsum_pair = Q6_W_vshuff_VVR(vin, vin, 32);
  vin = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(vsum_pair), Q6_V_hi_W(vsum_pair));

  vsum_pair = Q6_W_vshuff_VVR(vin, vin, 16);
  vin = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(vsum_pair), Q6_V_hi_W(vsum_pair));

  vsum_pair = Q6_W_vshuff_VVR(vin, vin, 8);
  vin = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(vsum_pair), Q6_V_hi_W(vsum_pair));

  vsum_pair = Q6_W_vshuff_VVR(vin, vin, 4);
  vin = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(vsum_pair), Q6_V_hi_W(vsum_pair));

  return Q6_Vsf_equals_Vqf32(vin);
}

// void indexing_hvx_core(float *db, int dbLen, unsigned int embedding_size) {
//   HVX_VectorPred p = Q6_Q_vsetq_R(0);

//   constexpr uint16_t stride = 128;
//   constexpr uint8_t width = 128, height = PREFETCH_STRIDE;
//   constexpr uint32_t rt = stride << 16 | width << 8 | height;

//   Q6_l2fetch_AR(db, rt);
//   for (int s = 0; s < dbLen; s += PREFETCH_STRIDE * 128) {
//     if (s + PREFETCH_STRIDE * 128 < dbLen) {
//       Q6_l2fetch_AR(db + s + PREFETCH_STRIDE * 128, rt);
//     }
//     for (int i = s; i < std::min(s + PREFETCH_STRIDE * 128, dbLen); i += 128) {
//       HVX_Vector *e1 = (HVX_Vector *)(db + i);
//       HVX_Vector *e2 = (HVX_Vector *)(db + i + 32);
//       HVX_Vector *e3 = (HVX_Vector *)(db + i + 64);
//       HVX_Vector *e4 = (HVX_Vector *)(db + i + 96);

//       HVX_Vector i1 = *e1;
//       HVX_Vector i2 = *e2;
//       HVX_Vector i3 = *e3;
//       HVX_Vector i4 = *e4;

//       HVX_Vector r1 = Q6_Vqf32_vmpy_VsfVsf(i1, i1);
//       HVX_Vector r2 = Q6_Vqf32_vmpy_VsfVsf(i2, i2);
//       HVX_Vector r3 = Q6_Vqf32_vmpy_VsfVsf(i3, i3);
//       HVX_Vector r4 = Q6_Vqf32_vmpy_VsfVsf(i4, i4);

//       HVX_Vector acc = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2),
//                                                 Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4));

//       acc = Q6_Vsf_vrsum_Vqf32(acc);
//       HVX_Vector norm = Q6_Vsf_rsqrt_Vsf(acc);

//       i1 = Q6_Vqf32_vmpy_VsfVsf(i1, norm);
//       i2 = Q6_Vqf32_vmpy_VsfVsf(i2, norm);
//       i3 = Q6_Vqf32_vmpy_VsfVsf(i3, norm);
//       i4 = Q6_Vqf32_vmpy_VsfVsf(i4, norm);

//       i1 = Q6_Vsf_equals_Vqf32(i1);
//       i2 = Q6_Vsf_equals_Vqf32(i2);
//       i3 = Q6_Vsf_equals_Vqf32(i3);
//       i4 = Q6_Vsf_equals_Vqf32(i4);

//       Q6_vmem_QnRIV(p, e1, i1);
//       Q6_vmem_QnRIV(p, e2, i2);
//       Q6_vmem_QnRIV(p, e3, i3);
//       Q6_vmem_QnRIV(p, e4, i4);
//     }
//   }
// }

// void indexing_hvx_core(float *db, int dbLen, unsigned int embedding_size) {
//   HVX_VectorPred p = Q6_Q_vsetq_R(0);

//   constexpr uint16_t stride = 128;
//   constexpr uint8_t width = 128, height = PREFETCH_STRIDE * 2;
//   constexpr uint32_t rt = stride << 16 | width << 8 | height;

//   Q6_l2fetch_AR(db, rt);
//   for (int s = 0; s < dbLen; s += PREFETCH_STRIDE * 256) {
//     if (s + PREFETCH_STRIDE * 256 < dbLen) {
//       Q6_l2fetch_AR(db + s + PREFETCH_STRIDE * 256, rt);
//     }
//     for (int i = s; i < std::min(s + PREFETCH_STRIDE * 256, dbLen); i += 256) {
//       HVX_Vector *e1 = (HVX_Vector *)(db + i);
//       HVX_Vector *e2 = (HVX_Vector *)(db + i + 32);
//       HVX_Vector *e3 = (HVX_Vector *)(db + i + 64);
//       HVX_Vector *e4 = (HVX_Vector *)(db + i + 96);

//       HVX_Vector *e5 = (HVX_Vector *)(db + i + 128);
//       HVX_Vector *e6 = (HVX_Vector *)(db + i + 160);
//       HVX_Vector *e7 = (HVX_Vector *)(db + i + 192);
//       HVX_Vector *e8 = (HVX_Vector *)(db + i + 224);

//       HVX_Vector i1 = *e1;
//       HVX_Vector i2 = *e2;
//       HVX_Vector i3 = *e3;
//       HVX_Vector i4 = *e4;

//       HVX_Vector i5 = *e5;
//       HVX_Vector i6 = *e6;
//       HVX_Vector i7 = *e7;
//       HVX_Vector i8 = *e8;

//       HVX_Vector r1 = Q6_Vqf32_vmpy_VsfVsf(i1, i1);
//       HVX_Vector r5 = Q6_Vqf32_vmpy_VsfVsf(i5, i5);
//       HVX_Vector r2 = Q6_Vqf32_vmpy_VsfVsf(i2, i2);
//       HVX_Vector r6 = Q6_Vqf32_vmpy_VsfVsf(i6, i6);
//       HVX_Vector r3 = Q6_Vqf32_vmpy_VsfVsf(i3, i3);
//       HVX_Vector r7 = Q6_Vqf32_vmpy_VsfVsf(i7, i7);
//       HVX_Vector r4 = Q6_Vqf32_vmpy_VsfVsf(i4, i4);
//       HVX_Vector r8 = Q6_Vqf32_vmpy_VsfVsf(i8, i8);

//       HVX_Vector ps1 = Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2);
//       HVX_Vector ps3 = Q6_Vqf32_vadd_Vqf32Vqf32(r5, r6);
//       HVX_Vector ps2 = Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4);
//       HVX_Vector ps4 = Q6_Vqf32_vadd_Vqf32Vqf32(r7, r8);

//       HVX_Vector acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(ps1, ps2);
//       HVX_Vector acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(ps3, ps4);

//       HVX_VectorPair pair1 = Q6_W_vshuff_VVR(acc1, acc1, 64);
//       HVX_VectorPair pair2 = Q6_W_vshuff_VVR(acc2, acc2, 64);
//       acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair1), Q6_V_hi_W(pair1));
//       acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair2), Q6_V_hi_W(pair2));

//       pair1 = Q6_W_vshuff_VVR(acc1, acc1, 32);
//       pair2 = Q6_W_vshuff_VVR(acc2, acc2, 32);
//       acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair1), Q6_V_hi_W(pair1));
//       acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair2), Q6_V_hi_W(pair2));

//       pair1 = Q6_W_vshuff_VVR(acc1, acc1, 16);
//       pair2 = Q6_W_vshuff_VVR(acc2, acc2, 16);
//       acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair1), Q6_V_hi_W(pair1));
//       acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair2), Q6_V_hi_W(pair2));

//       pair1 = Q6_W_vshuff_VVR(acc1, acc1, 8);
//       pair2 = Q6_W_vshuff_VVR(acc2, acc2, 8);
//       acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair1), Q6_V_hi_W(pair1));
//       acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair2), Q6_V_hi_W(pair2));

//       pair1 = Q6_W_vshuff_VVR(acc1, acc1, 4);
//       pair2 = Q6_W_vshuff_VVR(acc2, acc2, 4);
//       acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair1), Q6_V_hi_W(pair1));
//       acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(Q6_V_lo_W(pair2), Q6_V_hi_W(pair2));

//       HVX_Vector rsqrtconst = Q6_V_vsplat_R(RSQRT_CONST);
//       HVX_Vector onehalf = Q6_V_vsplat_R(ONE_HALF);
//       HVX_Vector threehalfs = Q6_V_vsplat_R(THREE_HALVES_QF32);

//       HVX_Vector x2_1, y_1, ypower2_1, temp_1;
//       HVX_Vector x2_2, y_2, ypower2_2, temp_2;

//       x2_1 = Q6_Vqf32_vmpy_VsfVsf(Q6_Vsf_equals_Vqf32(acc1), onehalf);
//       x2_2 = Q6_Vqf32_vmpy_VsfVsf(Q6_Vsf_equals_Vqf32(acc2), onehalf);
//       x2_1 = Q6_Vqf32_vadd_Vqf32Vsf(x2_1, Q6_V_vzero());
//       x2_2 = Q6_Vqf32_vadd_Vqf32Vsf(x2_2, Q6_V_vzero());

//       y_1 = Q6_Vw_vasr_VwR(acc1, 1);
//       y_2 = Q6_Vw_vasr_VwR(acc2, 1);
//       y_1 = Q6_Vw_vsub_VwVw(rsqrtconst, y_1);
//       y_2 = Q6_Vw_vsub_VwVw(rsqrtconst, y_2);

//       for (int i = 0; i < 3; i++) {
//         y_1 = Q6_Vqf32_vadd_Vqf32Vsf(temp_1, Q6_V_vzero());
//         y_2 = Q6_Vqf32_vadd_Vqf32Vsf(temp_2, Q6_V_vzero());
//         ypower2_1 = Q6_Vqf32_vmpy_VsfVsf(y_1, y_1);
//         ypower2_2 = Q6_Vqf32_vmpy_VsfVsf(y_2, y_2);
//         temp_1 = Q6_Vqf32_vmpy_Vqf32Vqf32(x2_1, ypower2_1);
//         temp_2 = Q6_Vqf32_vmpy_Vqf32Vqf32(x2_2, ypower2_2);
//         temp_1 = Q6_Vqf32_vsub_Vqf32Vqf32(threehalfs, temp_1);
//         temp_2 = Q6_Vqf32_vsub_Vqf32Vqf32(threehalfs, temp_2);
//         temp_1 = Q6_Vqf32_vmpy_VsfVsf(y_1, Q6_Vsf_equals_Vqf32(temp_1));
//         temp_2 = Q6_Vqf32_vmpy_VsfVsf(y_2, Q6_Vsf_equals_Vqf32(temp_2));
//       }
//       HVX_Vector norm1 = Q6_Vsf_equals_Vqf32(temp_1);
//       HVX_Vector norm2 = Q6_Vsf_equals_Vqf32(temp_2);

//       i1 = Q6_Vqf32_vmpy_VsfVsf(i1, norm1);
//       i5 = Q6_Vqf32_vmpy_VsfVsf(i5, norm2);

//       i2 = Q6_Vqf32_vmpy_VsfVsf(i2, norm1);
//       i6 = Q6_Vqf32_vmpy_VsfVsf(i6, norm2);

//       i3 = Q6_Vqf32_vmpy_VsfVsf(i3, norm1);
//       i7 = Q6_Vqf32_vmpy_VsfVsf(i7, norm2);

//       i4 = Q6_Vqf32_vmpy_VsfVsf(i4, norm1);
//       i8 = Q6_Vqf32_vmpy_VsfVsf(i8, norm2);

//       i1 = Q6_Vsf_equals_Vqf32(i1);
//       i2 = Q6_Vsf_equals_Vqf32(i2);
//       i3 = Q6_Vsf_equals_Vqf32(i3);
//       i4 = Q6_Vsf_equals_Vqf32(i4);

//       i5 = Q6_Vsf_equals_Vqf32(i5);
//       i6 = Q6_Vsf_equals_Vqf32(i6);
//       i7 = Q6_Vsf_equals_Vqf32(i7);
//       i8 = Q6_Vsf_equals_Vqf32(i8);

//       Q6_vmem_QnRIV(p, e1, i1);
//       Q6_vmem_QnRIV(p, e2, i2);
//       Q6_vmem_QnRIV(p, e3, i3);
//       Q6_vmem_QnRIV(p, e4, i4);

//       Q6_vmem_QnRIV(p, e5, i5);
//       Q6_vmem_QnRIV(p, e6, i6);
//       Q6_vmem_QnRIV(p, e7, i7);
//       Q6_vmem_QnRIV(p, e8, i8);
//     }
//   }
// }

#ifndef IS_ITRACE_DISABLED
#include "itrace.h"
#endif

void indexing_hvx_core(float *db, int dbLen, unsigned int embedding_size) {
#ifndef IS_ITRACE_DISABLED
  itrace_start_section(NULL, "indexing_hvx_core", NULL);
#endif
  HVX_VectorPred p = Q6_Q_vsetq_R(0);

  constexpr uint16_t stride = 128;
  constexpr uint8_t width = 128, height = 4;
  constexpr uint32_t rt = stride << 16 | width << 8 | height;
  Q6_l2fetch_AR(db, rt);

  HVX_Vector i1 = *(HVX_Vector *)(db);
  HVX_Vector i2 = *(HVX_Vector *)(db + 32);
  HVX_Vector i3 = *(HVX_Vector *)(db + 64);
  HVX_Vector i4 = *(HVX_Vector *)(db + 96);

  HVX_Vector r1 = Q6_Vqf32_vmpy_VsfVsf(i1, i1);
  HVX_Vector r2 = Q6_Vqf32_vmpy_VsfVsf(i2, i2);
  HVX_Vector r3 = Q6_Vqf32_vmpy_VsfVsf(i3, i3);
  HVX_Vector r4 = Q6_Vqf32_vmpy_VsfVsf(i4, i4);

  HVX_Vector norm = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
      Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2), Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4))));

  r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, norm));
  r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i2, norm));
  r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, norm));
  r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i4, norm));
  HVX_Vector i5 = *(HVX_Vector *)(db + 128);
  HVX_Vector i6 = *(HVX_Vector *)(db + 160);
  HVX_Vector i7 = *(HVX_Vector *)(db + 192);
  HVX_Vector i8 = *(HVX_Vector *)(db + 224);

  int i = 0;
  for (; i < dbLen - 2 * 128; i += 128) {
    Q6_l2fetch_AR(db + i + 256, rt);

    Q6_vmem_QnRIV(p, db + i, r1);
    Q6_vmem_QnRIV(p, db + i + 32, r2);
    Q6_vmem_QnRIV(p, db + i + 64, r3);
    Q6_vmem_QnRIV(p, db + i + 96, r4);

    r1 = Q6_Vqf32_vmpy_VsfVsf(i5, i5);
    r2 = Q6_Vqf32_vmpy_VsfVsf(i6, i6);
    HVX_Vector t1 = Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2);
    r3 = Q6_Vqf32_vmpy_VsfVsf(i7, i7);
    r4 = Q6_Vqf32_vmpy_VsfVsf(i8, i8);
    HVX_Vector t2 = Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4);
    HVX_Vector t3 = Q6_Vqf32_vadd_Vqf32Vqf32(t1, t2);

    HVX_Vector norm1 = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(t3));

    r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i5, norm1));
    r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i6, norm1));
    r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i7, norm1));
    r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i8, norm1));

    i5 = *(HVX_Vector *)(db + i + 256);
    i6 = *(HVX_Vector *)(db + i + 288);
    i7 = *(HVX_Vector *)(db + i + 320);
    i8 = *(HVX_Vector *)(db + i + 352);
  }

  Q6_vmem_QnRIV(p, db + i, r1);
  Q6_vmem_QnRIV(p, db + i + 32, r2);
  Q6_vmem_QnRIV(p, db + i + 64, r3);
  Q6_vmem_QnRIV(p, db + i + 96, r4);

  r1 = Q6_Vqf32_vmpy_VsfVsf(i5, i5);
  r2 = Q6_Vqf32_vmpy_VsfVsf(i6, i6);
  r3 = Q6_Vqf32_vmpy_VsfVsf(i7, i7);
  r4 = Q6_Vqf32_vmpy_VsfVsf(i8, i8);

  norm = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
      Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2), Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4))));

  r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i5, norm));
  r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i6, norm));
  r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i7, norm));
  r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i8, norm));

  Q6_vmem_QnRIV(p, db + i + 128, r1);
  Q6_vmem_QnRIV(p, db + i + 160, r2);
  Q6_vmem_QnRIV(p, db + i + 192, r3);
  Q6_vmem_QnRIV(p, db + i + 224, r4);

#ifndef IS_ITRACE_DISABLED
  itrace_end_section(NULL, NULL);
#endif
}

// void indexing_hvx_core(float *db, int dbLen, unsigned int embedding_size) {
// #ifndef IS_ITRACE_DISABLED
//   itrace_start_section(NULL, "indexing_hvx_core", NULL);
// #endif
//   HVX_VectorPred p = Q6_Q_vsetq_R(0);

//   constexpr uint16_t stride = 128;
//   constexpr uint8_t width = 128, height = 4;
//   constexpr uint32_t rt = stride << 16 | width << 8 | height;
//   Q6_l2fetch_AR(db, rt);

//   HVX_Vector i1 = *(HVX_Vector *)(db);
//   HVX_Vector i2 = *(HVX_Vector *)(db + 32);
//   HVX_Vector i3 = *(HVX_Vector *)(db + 64);
//   HVX_Vector i4 = *(HVX_Vector *)(db + 96);

//   HVX_Vector norm1 = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, i1), Q6_Vqf32_vmpy_VsfVsf(i2, i2)),
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, i3), Q6_Vqf32_vmpy_VsfVsf(i4, i4)))));

//   HVX_Vector i5 = *(HVX_Vector *)(db + 128);
//   HVX_Vector i6 = *(HVX_Vector *)(db + 160);
//   HVX_Vector i7 = *(HVX_Vector *)(db + 192);
//   HVX_Vector i8 = *(HVX_Vector *)(db + 224);

//   HVX_Vector r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, norm1));
//   HVX_Vector r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i2, norm1));
//   HVX_Vector r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, norm1));
//   HVX_Vector r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i4, norm1));

//   HVX_Vector norm2 = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i5, i5), Q6_Vqf32_vmpy_VsfVsf(i6, i6)),
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i7, i7), Q6_Vqf32_vmpy_VsfVsf(i8, i8)))));

//   i1 = *(HVX_Vector *)(db + 256);
//   i2 = *(HVX_Vector *)(db + 288);
//   i3 = *(HVX_Vector *)(db + 320);
//   i4 = *(HVX_Vector *)(db + 352);

//   int i = 0;
//   for (; i < dbLen - 3 * 128; i += 128) {
//     Q6_l2fetch_AR(db + i + 384, rt);

//     Q6_vmem_QnRIV(p, db + i, r1);
//     Q6_vmem_QnRIV(p, db + i + 32, r2);
//     Q6_vmem_QnRIV(p, db + i + 64, r3);
//     Q6_vmem_QnRIV(p, db + i + 96, r4);

//     r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i5, norm2));
//     r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i6, norm2));
//     r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i7, norm2));
//     r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i8, norm2));

//     norm2 = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
//         Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, i1), Q6_Vqf32_vmpy_VsfVsf(i2, i2)),
//         Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, i3), Q6_Vqf32_vmpy_VsfVsf(i4, i4)))));

//     i5 = i1;
//     i6 = i2;
//     i7 = i3;
//     i8 = i4;

//     i1 = *(HVX_Vector *)(db + i + 384);
//     i2 = *(HVX_Vector *)(db + i + 416);
//     i3 = *(HVX_Vector *)(db + i + 448);
//     i4 = *(HVX_Vector *)(db + i + 480);
//   }

//   Q6_vmem_QnRIV(p, db + i, r1);
//   Q6_vmem_QnRIV(p, db + i + 32, r2);
//   Q6_vmem_QnRIV(p, db + i + 64, r3);
//   Q6_vmem_QnRIV(p, db + i + 96, r4);

//   r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i5, norm2));
//   r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i6, norm2));
//   r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i7, norm2));
//   r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i8, norm2));

//   norm1 = Q6_Vsf_rsqrt_Vsf(Q6_Vsf_vrsum_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, i1), Q6_Vqf32_vmpy_VsfVsf(i2, i2)),
//       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, i3), Q6_Vqf32_vmpy_VsfVsf(i4, i4)))));

//   Q6_vmem_QnRIV(p, db + i + 128, r1);
//   Q6_vmem_QnRIV(p, db + i + 160, r2);
//   Q6_vmem_QnRIV(p, db + i + 192, r3);
//   Q6_vmem_QnRIV(p, db + i + 224, r4);

//   r1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i1, norm1));
//   r2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i2, norm1));
//   r3 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i3, norm1));
//   r4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(i4, norm1));

//   Q6_vmem_QnRIV(p, db + i + 256, r1);
//   Q6_vmem_QnRIV(p, db + i + 288, r2);
//   Q6_vmem_QnRIV(p, db + i + 320, r3);
//   Q6_vmem_QnRIV(p, db + i + 352, r4);

// #ifndef IS_ITRACE_DISABLED
//   itrace_end_section(NULL, NULL);
// #endif
// }
