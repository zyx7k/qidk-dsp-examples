#include <string>

#include "ap_util.hpp"
#include "remote.h"

void perform_dsp_io_experiment(remote_handle64 handle, std::string dataset_name);
void perform_dsp_indexing_trivial_experiment(remote_handle64 handle, dataset d);
void perform_dsp_indexing_qhl_experiment(remote_handle64 handle, dataset d);
void perform_dsp_indexing_hvx_experiment(remote_handle64 handle, dataset d);
void perform_dsp_indexing_batched_experiment(remote_handle64 handle, dataset d);
void perform_dsp_indexing_threaded_experiment(remote_handle64 handle, dataset d);
void perform_dsp_indexing_threaded_hvx_experiment(remote_handle64 handle, dataset d);
void perform_dsp_searching_trivial_experiment(remote_handle64 handle, dataset d);
void perform_dsp_searching_qhl_experiment(remote_handle64 handle, dataset d);
void perform_dsp_searching_hybrid_experiment(remote_handle64 handle, dataset d);

void indexing_hvx_core(float *db, int dbLen, unsigned int embedding_size);
void dot_product_hvx_core(float *db, int dbLen, float *query, int queryLen, unsigned int batch_size,
                          unsigned int block_size, unsigned int embedding_size, float *result);
#ifdef __cplusplus
extern "C" {
#endif
void indexing_hvx_core_asm(float *db, int dbLen, unsigned int embedding_size);
void dot_product_hvx_core_asm(float *db, int dbLen, float *query, int queryLen,
                              unsigned int batch_size, unsigned int block_size,
                              unsigned int embedding_size, float *result);
#ifdef __cplusplus
}
#endif
