#include <iostream>
#include <queue>
#include <vector>

#include "HAP_perf.h"
#include "dsp_rpc.h"
#include "qhblas_hvx.h"

AEEResult dsp_rpc_searching_qhl(remote_handle64 _h, float* db, int dbLen,
                                unsigned int embedding_size, float* query, int queryLen,
                                unsigned int* result, int resultLen, int64* duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  unsigned* result_ptr = result;
  for (size_t i = 0; i < queryLen; i += embedding_size) {
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>,
                        std::greater<std::pair<float, int>>>
        heap;
    float distance;
    for (size_t j = 0; j < dbLen; j += embedding_size) {
      qhblas_hvx_f_vector_dot_af(query + i, db + j, &distance, embedding_size);
      heap.push({distance, (int)(j / embedding_size)});
      if (heap.size() > resultLen / (queryLen / embedding_size)) {
        heap.pop();
      }
    }
    while (!heap.empty()) {
      *result_ptr = heap.top().second;
      heap.pop();
      result_ptr++;
    }
  }

  uint64 end_time = HAP_perf_get_qtimer_count();
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}
