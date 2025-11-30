#include <hexagon_protos.h>
#include <hvx_hexagon_protos.h>

#include "HAP_etm_config.h"
#include "HAP_perf.h"
#include "assert.h"
#include "dsp_experiments.hpp"
#include "dsp_rpc.h"
#include "dsp_util.hpp"
#include "qurt_error.h"
#include "qurt_thread.h"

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
