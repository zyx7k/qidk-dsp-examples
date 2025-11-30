#include <AEEStdDef.h>
#include <remote.h>

#include "HAP_etm_config.h"
#include "HAP_perf.h"
#include "assert.h"
#include "dsp_rpc.h"
#include "dsp_util.hpp"
#ifndef IS_ITRACE_DISABLED
#include "itrace.h"
#endif
#include <AEEStdDef.h>
#include <hvx_hexagon_protos.h>
#include <remote.h>

#include <cstdint>
#include <cstdio>

#include "assert.h"
#include "dsp_experiments.hpp"
#include "dsp_util.hpp"
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qurt_error.h"
#include "qurt_thread.h"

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
}

struct dot_product_query_args {
  float *db, *query, *result;
  int nbase, query_len, embedding_size, block_size, batch_size;
};

void dot_product_query(void *args) {
#ifndef IS_ITRACE_DISABLED
  itrace_start_section(NULL, "dot_product_query", NULL);
#endif
  struct dot_product_query_args *nargs = (struct dot_product_query_args *)args;
  float *db = nargs->db;
  float *query = nargs->query;
  float *result = nargs->result;
  int dbLen = nargs->nbase;
  int queryLen = nargs->query_len;
  int block_size = nargs->block_size;
  int embedding_size = nargs->embedding_size;
  int batch_size = nargs->batch_size;
  dot_product_hvx_core(db, dbLen, query, queryLen, batch_size, block_size, embedding_size, result);
#ifndef IS_ITRACE_DISABLED
  itrace_end_section(NULL, NULL);
#endif
}

#define NUM_THREADS 4
#define STACK_SIZE 8 * 1024

AEEResult dsp_rpc_searching_dot_product(remote_handle64 _h, float *db, int dbLen, float *query,
                                        int queryLen, unsigned int batch_size,
                                        unsigned int embedding_size, float *result, int resultLen,
                                        int64 *duration) {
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

  struct dot_product_query_args args[NUM_THREADS];
  int retcode[NUM_THREADS], status[NUM_THREADS];

  int num_embeddings = dbLen / embedding_size;
  int embeddings_per_thread = num_embeddings / NUM_THREADS;

  // constexpr uint16_t stride = 128;
  // constexpr uint8_t width = 128;
  // uint8_t height = batch_size * 4;
  // uint32_t rt = stride << 16 | width << 8 | height;
  // Q6_l2fetch_AR(query, rt);
  // Q6_l2fetch_AR(db, stride << 16 | width << 8 | 4);

  for (int i = 0; i < NUM_THREADS; i++) {
    args[i].db = db + i * embeddings_per_thread * embedding_size;
    args[i].block_size = embeddings_per_thread * embedding_size;
    args[i].nbase = num_embeddings;
    args[i].query = query;
    args[i].query_len = queryLen;
    args[i].result = result + i * embeddings_per_thread * batch_size;
    args[i].embedding_size = embedding_size;
    args[i].batch_size = batch_size;
    retcode[i] = qurt_thread_create(&tid[i], &attr[i], dot_product_query, &args[i]);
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
