#include <iostream>

#include "HAP_perf.h"
#include "dsp_rpc.h"
#include "qhblas_hvx.h"

AEEResult dsp_rpc_indexing_qhl(remote_handle64 _h, float* db, int dbLen, float* result,
                               int resultLen, unsigned int embedding_size, int64* duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  float norm;
  for (size_t i = 0; i < dbLen; i += embedding_size) {
    qhblas_hvx_f_vector_norm_af(db + i, &norm, embedding_size);
    qhblas_hvx_vector_scaling_af(db + i, 1.0f / norm, result + i, embedding_size);
  }
  uint64 end_time = HAP_perf_get_qtimer_count();
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}