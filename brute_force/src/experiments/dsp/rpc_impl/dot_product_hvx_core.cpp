#include <AEEStdDef.h>
#include <hvx_hexagon_protos.h>
#include <remote.h>

#include <cstdint>
#include <cstdio>

#include "HAP_etm_config.h"
#include "assert.h"
#include "dsp_util.hpp"
#include "hexagon_protos.h"
#include "hexagon_types.h"

__attribute__((always_inline)) HVX_Vector Q6_Vsf_vrsumf_Vqf32(HVX_Vector vin) {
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

void dot_product_hvx_core(float *db, int dbLen, float *query, int queryLen, unsigned int batch_size,
                          unsigned int block_size, unsigned int embedding_size, float *result) {
  constexpr uint16_t stride = 128;
  constexpr uint8_t width = 128;
  constexpr uint8_t height = 4;
  constexpr uint32_t rt = stride << 16 | width << 8 | height;
  Q6_l2fetch_AR(db, rt);
  Q6_l2fetch_AR(db + embedding_size, rt);
  // Q6_l2fetch_AR(query, stride << 16 | width << 8 | (batch_size * 4));
  for (size_t j = 0, result_base = 0; j < block_size;
       j += embedding_size, result_base += batch_size) {
    if (j < block_size - 2 * embedding_size) {
      Q6_l2fetch_AR(db + j + 2 * embedding_size, rt);
    }
    HVX_Vector i1 = *(HVX_Vector *)(db + j);
    HVX_Vector i2 = *(HVX_Vector *)(db + j + 32);
    HVX_Vector i3 = *(HVX_Vector *)(db + j + 64);
    HVX_Vector i4 = *(HVX_Vector *)(db + j + 96);

    HVX_Vector result_vec = Q6_V_vzero();
    HVX_VectorPred write_pred = Q6_Q_vsetq_R(0);
    size_t result_vec_offset = 0, write_base = 0;
    for (size_t query_offset = 0; query_offset < queryLen; query_offset += embedding_size) {
      HVX_Vector q1 = *(HVX_Vector *)(query + query_offset);
      HVX_Vector q2 = *(HVX_Vector *)(query + query_offset + 32);
      HVX_Vector q3 = *(HVX_Vector *)(query + query_offset + 64);
      HVX_Vector q4 = *(HVX_Vector *)(query + query_offset + 96);

      HVX_Vector r1 = Q6_Vqf32_vmpy_VsfVsf(i1, q1);
      HVX_Vector r2 = Q6_Vqf32_vmpy_VsfVsf(i2, q2);
      HVX_Vector r3 = Q6_Vqf32_vmpy_VsfVsf(i3, q3);
      HVX_Vector r4 = Q6_Vqf32_vmpy_VsfVsf(i4, q4);

      HVX_Vector sum = Q6_Vsf_vrsumf_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
          Q6_Vqf32_vadd_Vqf32Vqf32(r1, r2), Q6_Vqf32_vadd_Vqf32Vqf32(r3, r4)));

      // result[result_base + i] = *(float *)&sum;
      result_vec = Q6_V_valign_VVR(sum, result_vec, sizeof(float));
      result_vec_offset += sizeof(float);
      if (result_vec_offset == 32 * sizeof(float)) {
        Q6_vmem_QnRIV(write_pred, result + result_base + write_base, result_vec);
        result_vec = Q6_V_vzero();
        result_vec_offset = 0;
        write_base += 32;
      }
    }
    if (result_vec_offset != 0) {
      write_pred = Q6_Q_not_Q(Q6_Q_vsetq_R(result_vec_offset));
      result_vec = Q6_V_vror_VR(result_vec, 32 * sizeof(float) - result_vec_offset);
      Q6_vmem_QnRIV(write_pred, result + result_base + write_base, result_vec);
    }
  }
  //==========
  // Q6_l2fetch_AR(query, stride << 16 | width << 8 | (batch_size * 4));
  // for (size_t j = 0, k = 0; j < block_size; j += embedding_size, k++) {
  //   if (j < block_size - 2 * embedding_size) {
  //     Q6_l2fetch_AR(db + j + 2 * embedding_size, rt);
  //   }
  //   HVX_Vector i1 = *(HVX_Vector *)(db + j);
  //   HVX_Vector i2 = *(HVX_Vector *)(db + j + 32);
  //   HVX_Vector i3 = *(HVX_Vector *)(db + j + 64);
  //   HVX_Vector i4 = *(HVX_Vector *)(db + j + 96);

  //   HVX_Vector q1 = *(HVX_Vector *)(query);
  //   HVX_Vector q2 = *(HVX_Vector *)(query + 32);
  //   HVX_Vector q3 = *(HVX_Vector *)(query + 64);
  //   HVX_Vector q4 = *(HVX_Vector *)(query + 96);

  //   HVX_Vector sum = Q6_Vsf_vrsumf_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
  //       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q1, i1), Q6_Vqf32_vmpy_VsfVsf(q2, i2)),
  //       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q3, i3), Q6_Vqf32_vmpy_VsfVsf(q4, i4))));

  //   float result1 = *(float *)&sum;

  //   HVX_Vector q5 = *(HVX_Vector *)(query + 128);
  //   HVX_Vector q6 = *(HVX_Vector *)(query + 160);
  //   HVX_Vector q7 = *(HVX_Vector *)(query + 192);
  //   HVX_Vector q8 = *(HVX_Vector *)(query + 224);

  //   size_t i = 0, query_offset = 0, result_base = 0;
  //   for (; i < batch_size - 2; i++, query_offset += embedding_size, result_base += dbLen) {
  //     result[result_base + k] = result1;

  //     sum = Q6_Vsf_vrsumf_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
  //         Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q5, i1), Q6_Vqf32_vmpy_VsfVsf(q6, i2)),
  //         Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q7, i3), Q6_Vqf32_vmpy_VsfVsf(q8, i4))));

  //     result1 = *(float *)&sum;

  //     q5 = *(HVX_Vector *)(query + query_offset + 256);
  //     q6 = *(HVX_Vector *)(query + query_offset + 288);
  //     q7 = *(HVX_Vector *)(query + query_offset + 320);
  //     q8 = *(HVX_Vector *)(query + query_offset + 352);
  //   }

  //   result[result_base + k] = result1;
  //   result_base += dbLen;

  //   sum = Q6_Vsf_vrsumf_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
  //       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q5, i1), Q6_Vqf32_vmpy_VsfVsf(q6, i2)),
  //       Q6_Vqf32_vadd_Vqf32Vqf32(Q6_Vqf32_vmpy_VsfVsf(q7, i3), Q6_Vqf32_vmpy_VsfVsf(q8, i4))));

  //   result[result_base + k] = *(float *)&sum;
  // }
}
