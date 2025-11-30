#include "dsp_experiments.hpp"
#include "dsp_rpc.h"

AEEResult dsp_rpc_indexing_hvx(remote_handle64 _h, float *db, int dbLen,
                               unsigned int embedding_size) {
  indexing_hvx_core(db, dbLen, embedding_size);
  return 0;
}