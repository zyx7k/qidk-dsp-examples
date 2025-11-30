#include <chrono>
#include <iostream>

#include "ap_experiments.hpp"
#include "ap_util.hpp"

void perform_ap_io_experiment(std::string dataset_name) {
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  dataset d = read_data(dataset_name);
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();

  std::cout << "Load time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;

  std::cout << "nlearn: " << d.nlearn << std::endl;
  std::cout << "nbase: " << d.nbase << std::endl;
  std::cout << "nquery: " << d.nquery << std::endl;
  std::cout << "ngroundtruth: " << d.ngroundtruth << std::endl;
}
