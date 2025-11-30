#include <chrono>
#include <iostream>

#include "dsp_experiments.hpp"
#include "dsp_rpc.h"

void perform_dsp_hello_world_experiment(remote_handle64 handle, dataset d) {
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_hello_world(handle);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_hello_world: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Experiment time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
