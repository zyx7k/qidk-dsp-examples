#include <iostream>

#include "HAP_perf.h"
#include "assert.h"
#include "dsp_rpc.h"
#include "qhblas_hvx.h"
#include "qurt_error.h"
#include "qurt_thread.h"

struct normalization_args {
  float *db;
  float *result;
  int n, embedding_size;
};

void normalize(void *args) {
  struct normalization_args *nargs = (struct normalization_args *)args;
  float norm;
  std::cout << "T[" << qurt_thread_get_id() << "] n = " << nargs->n
            << ", embedding_size = " << nargs->embedding_size << std::endl;
  qurt_thread_exit(QURT_EOK);
  return;
  for (size_t i = 0; i < nargs->n; i += nargs->embedding_size) {
    qhblas_hvx_f_vector_norm_af(nargs->db + i, &norm, nargs->embedding_size);
    qhblas_hvx_vector_scaling_af(nargs->db + i, 1.0f / norm, nargs->result + i,
                                 nargs->embedding_size);
  }
  qurt_thread_exit(QURT_EOK);
}

#define NUM_THREADS 4
#define STACK_SIZE 8 * 1024

AEEResult dsp_rpc_indexing_threaded(remote_handle64 _h, float *db, int dbLen, float *result,
                                    int resultLen, unsigned int embedding_size, int64 *duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();

  qurt_thread_t tid[NUM_THREADS];
  qurt_thread_attr_t attr[NUM_THREADS];

  void *stack[NUM_THREADS];
  for (int i = 0; i < NUM_THREADS; i++) {
    stack[i] = malloc(STACK_SIZE);
    if (stack[i] == NULL) {
      std::cerr << "Error in malloc" << std::endl;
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
  std::cout << "Number of embeddings: " << num_embeddings << std::endl;
  std::cout << "Number of embeddings per thread: " << embeddings_per_thread << std::endl;
  for (int i = 0; i < NUM_THREADS; i++) {
    args[i].db = db + i * embeddings_per_thread * embedding_size;
    args[i].result = result + i * embeddings_per_thread * embedding_size;
    args[i].n = embeddings_per_thread * embedding_size;
    args[i].embedding_size = embedding_size;
    retcode[i] = qurt_thread_create(&tid[i], &attr[i], normalize, &args[i]);
    std::cout << "Thread " << i << " started with n = " << args[i].n
              << ", embedding_size = " << args[i].embedding_size << std::endl;
    assert(retcode[i] == QURT_EOK);
  }

  for (int i = 0; i < NUM_THREADS; i++) {
    qurt_thread_join(tid[i], &status[i]);
    std::cout << "Thread " << i << " exited with status " << status[i] << std::endl;
    assert((status[i] == QURT_EOK) || (status[i] == QURT_ENOTHREAD));
  }

  uint64 end_time = HAP_perf_get_qtimer_count();

  for (int i = 0; i < NUM_THREADS; i++) {
    free(stack[i]);
  }
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}