#include <rpcmem.h>
#include <sys/stat.h>

#include <cassert>
#include <dsp_util.hpp>
#include <iostream>

#include "ap_experiments.hpp"
#include "dsp_experiments.hpp"

#ifndef IS_ITRACE_DISABLED
#include "itrace.h"
#include "itrace_multipass.h"
#endif

int main(int argc, char *argv[]) {
  int error_code = 0;
  if (argc != 3) {
    std::cout << "Usage: " << argv[0] << " <dataset_name> <experiment_name>" << std::endl;
    return -1;
  }
  std::string dataset_name = argv[1], experiment_name = argv[2];

  if (experiment_name.find("ap_") == 0) {
    if (experiment_name == "ap_io") {
      perform_ap_io_experiment(dataset_name);
      return 0;
    }
    dataset d = read_data(dataset_name);
    if (experiment_name == "ap_indexing_trivial") {
      perform_ap_indexing_trivial_experiment(dataset_name);
    } else if (experiment_name == "ap_indexing_trivial_omp") {
      perform_ap_indexing_trivial_omp_experiment(dataset_name);
    } else if (experiment_name == "ap_indexing_neon") {
      perform_ap_indexing_neon_experiment(dataset_name);
    } else if (experiment_name == "ap_indexing_neon_omp") {
      perform_ap_indexing_neon_omp_experiment(dataset_name);
    } else if (experiment_name == "ap_searching_trivial") {
      perform_ap_searching_trivial_experiment(dataset_name);
    } else if (experiment_name == "ap_searching_trivial_omp") {
      perform_ap_searching_trivial_omp_experiment(dataset_name);
    } else if (experiment_name == "ap_searching_neon") {
      perform_ap_searching_neon_experiment(dataset_name);
    } else if (experiment_name == "ap_searching_neon_omp") {
      perform_ap_searching_neon_omp_experiment(dataset_name);
    }
  } else if (experiment_name.find("dsp_") == 0) {
    remote_handle64 handle = setup_session();

#ifndef IS_ITRACE_DISABLED
    itrace_logger_handle_t logger_handle, dsp_handle;
    setup_itrace_logger(logger_handle, dsp_handle);
    add_events(logger_handle, dsp_handle);
    ITRACE_MULTI_PASS_START_LOOP(logger_handle, dsp_handle);
    register_events(logger_handle, dsp_handle);
    start_tracing(logger_handle, dsp_handle, experiment_name);
#endif
    dataset d = read_data(dataset_name);
    if (experiment_name == "dsp_io") {
      perform_dsp_io_experiment(handle, dataset_name);
    } else if (experiment_name == "dsp_indexing_trivial") {
      perform_dsp_indexing_trivial_experiment(handle, d);
    } else if (experiment_name == "dsp_indexing_qhl") {
      perform_dsp_indexing_qhl_experiment(handle, d);
    } else if (experiment_name == "dsp_indexing_hvx") {
      perform_dsp_indexing_hvx_experiment(handle, d);
    } else if (experiment_name == "dsp_indexing_batched") {
      perform_dsp_indexing_batched_experiment(handle, d);
    } else if (experiment_name == "dsp_indexing_threaded") {
      perform_dsp_indexing_threaded_experiment(handle, d);
    } else if (experiment_name == "dsp_indexing_threaded_hvx") {
      perform_dsp_indexing_threaded_hvx_experiment(handle, d);
    } else if (experiment_name == "dsp_searching_trivial") {
      perform_dsp_searching_trivial_experiment(handle, d);
    } else if (experiment_name == "dsp_searching_qhl") {
      perform_dsp_searching_qhl_experiment(handle, d);
    } else if (experiment_name == "dsp_searching_hybrid") {
      perform_dsp_searching_hybrid_experiment(handle, d);
    } else {
      std::cout << "Unknown experiment: " << experiment_name << std::endl;
    }
    rpcmem_free(d.learn);
    rpcmem_free(d.base);
    rpcmem_free(d.query);
    rpcmem_free(d.groundtruth);

#ifndef IS_ITRACE_DISABLED
    stop_tracing(logger_handle, dsp_handle);
    ITRACE_MULTI_PASS_END_LOOP(logger_handle, dsp_handle);
    close_itrace_logger(logger_handle, dsp_handle);
#endif

    close_session(handle);
  }

  return error_code;
}
