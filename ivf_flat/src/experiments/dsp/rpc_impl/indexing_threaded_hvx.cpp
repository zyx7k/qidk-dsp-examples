#include <hexagon_protos.h>
#include <hvx_hexagon_protos.h>

#include "HAP_etm_config.h"
#include "HAP_perf.h"
#include "assert.h"
#include "dsp_experiments.hpp"
#include "dsp_rpc.h"
#include "dsp_util.hpp"
#include "hexagon_types.h"
#include "hvx_hexagon_protos.h"
#include "qurt_error.h"
#include "qurt_thread.h"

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

struct normalization_args {
  float *db;
  int n, embedding_size;
};

void normalize_hvx(void *args) {
  struct normalization_args *nargs = (struct normalization_args *)args;
  float *db = nargs->db;
  int dbLen = nargs->n;
  int embedding_size = nargs->embedding_size;

  indexing_hvx_core(db, dbLen, embedding_size);
}

#define NUM_THREADS 4
#define STACK_SIZE 8 * 1024

AEEResult dsp_rpc_indexing_threaded_hvx(remote_handle64 _h, float *db, int dbLen,
                                        unsigned int embedding_size, int64 *duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  HAP_user_etm_enable();

  qurt_thread_t tid[NUM_THREADS];
  qurt_thread_attr_t attr[NUM_THREADS];

  void *stack[NUM_THREADS];
  for (int i = 0; i < NUM_THREADS; i++) {
    stack[i] = malloc(STACK_SIZE);
    if (stack[i] == NULL) {
      return -1;
    }
    qurt_thread_attr_init(&attr[i]);
    qurt_thread_attr_set_stack_addr(&attr[i], stack[i]);
    qurt_thread_attr_set_stack_size(&attr[i], STACK_SIZE);
    qurt_thread_attr_set_priority(&attr[i], QURT_THREAD_ATTR_PRIORITY_DEFAULT / 2);
  }

  struct normalization_args args[NUM_THREADS];
  int retcode[NUM_THREADS], status[NUM_THREADS];

  int num_embeddings = dbLen / embedding_size;
  int embeddings_per_thread = num_embeddings / NUM_THREADS;
  for (int i = 0; i < NUM_THREADS; i++) {
    args[i].db = db + i * embeddings_per_thread * embedding_size;
    args[i].n = embeddings_per_thread * embedding_size;
    args[i].embedding_size = embedding_size;
    retcode[i] = qurt_thread_create(&tid[i], &attr[i], normalize_hvx, &args[i]);
    assert(retcode[i] == QURT_EOK);
  }

  int join_status;
  for (int i = 0; i < NUM_THREADS; i++) {
    join_status = qurt_thread_join(tid[i], &status[i]);
    assert((join_status == QURT_EOK) || (join_status == QURT_ENOTHREAD));
  }

  for (int i = 0; i < NUM_THREADS; i++) {
    free(stack[i]);
  }

  HAP_user_etm_disable();
  uint64 end_time = HAP_perf_get_qtimer_count();

  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);

  return 0;
}
