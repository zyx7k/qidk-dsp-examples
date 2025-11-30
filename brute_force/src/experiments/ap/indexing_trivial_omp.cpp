#include <chrono>
#include <cmath>
#include <iostream>

#include "ap_experiments.hpp"
#include "ap_util.hpp"

void perform_ap_indexing_trivial_omp_experiment(std::string dataset_name) {
  dataset d = read_data(dataset_name);

  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
#pragma omp parallel num_threads(8)
#pragma omp for
  for (size_t i = 0; i < d.nbase * d.dbase; i += d.dbase) {
    float denominator = 0;
    for (size_t j = 0; j < d.dbase; j++) {
      size_t id = i + j;
      denominator += d.base[id] * d.base[id];
    }

    denominator = sqrtf(denominator);
    for (size_t j = 0; j < d.dbase; j++) {
      d.base[i + j] /= denominator;
    }
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
