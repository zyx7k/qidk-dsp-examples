#include <cmath>
#include <iostream>
#include <queue>
#include <vector>

#include "HAP_perf.h"
#include "dsp_rpc.h"

#ifndef CALCULATE_RECALL
#define CALCULATE_RECALL 1
#endif

AEEResult dsp_rpc_searching_trivial(remote_handle64 _h, const float* db, int dbLen,
                                    unsigned int embedding_size, const float* query, int queryLen,
                                    unsigned int* result, int resultLen, int64* duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  unsigned* result_ptr = result;
  float* normalized_query = new float[embedding_size];
  for (size_t i = 0; i < queryLen; i += embedding_size) {
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>,
                        std::greater<std::pair<float, int>>>
        heap;
    float query_denominator = 0;
    for (size_t k = 0; k < embedding_size; k++) {
      query_denominator += query[i + k] * query[i + k];
    }
    query_denominator = sqrtf(query_denominator);
    for (size_t k = 0; k < embedding_size; k++) {
      normalized_query[k] = query[i + k] / query_denominator;
    }

    for (size_t j = 0; j < dbLen; j += embedding_size) {
      float distance = 0;
      for (size_t k = 0; k < embedding_size; k++) {
        distance += normalized_query[k] * db[j + k];
      }
      heap.push({distance, (int)(j / embedding_size)});
      if (heap.size() > queryLen) {
        heap.pop();
      }
    }
    while (!heap.empty()) {
      *result_ptr = heap.top().second;
      heap.pop();
      result_ptr++;
    }
  }
  delete[] normalized_query;

  uint64 end_time = HAP_perf_get_qtimer_count();
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}