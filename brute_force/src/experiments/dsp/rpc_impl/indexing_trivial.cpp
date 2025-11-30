#include <cmath>
#include <iostream>

#include "HAP_perf.h"
#include "dsp_rpc.h"

AEEResult dsp_rpc_indexing_trivial(remote_handle64 _h, float* db, int dbLen,
                                   unsigned int embedding_size, int64* duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  for (size_t i = 0; i < dbLen; i += embedding_size) {
    float denominator = 0;
    for (size_t j = 0; j < embedding_size; j++) {
      size_t id = i + j;
      denominator += db[id] * db[id];
    }

    denominator = sqrtf(denominator);
    for (size_t j = 0; j < embedding_size; j++) {
      db[i + j] /= denominator;
    }
  }
  uint64 end_time = HAP_perf_get_qtimer_count();
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}