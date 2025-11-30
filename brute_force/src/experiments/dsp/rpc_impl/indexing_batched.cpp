#include <iostream>

#include "HAP_perf.h"
#include "dsp_rpc.h"
#include "qhblas_hvx.h"

AEEResult dsp_rpc_indexing_batched(remote_handle64 _h, float* db, int dbLen, float* result,
                                   int resultLen, int64* duration) {
  uint64 start_time = HAP_perf_get_qtimer_count();
  float norm;
  qhblas_hvx_f_vector_norm_af(db, &norm, dbLen);
  qhblas_hvx_vector_scaling_af(db, 1.0f / norm, result, dbLen);
  uint64 end_time = HAP_perf_get_qtimer_count();
  std::cout << "Indexing time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;
  *duration = HAP_perf_qtimer_count_to_us(end_time - start_time);
  return 0;
}
