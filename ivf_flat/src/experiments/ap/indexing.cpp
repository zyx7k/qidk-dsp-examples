#include <chrono>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

#include "ap_experiments.hpp"
#include "ap_util.hpp"

void perform_ap_indexing_experiment(std::string dataset_name) {
  dataset d = read_data(dataset_name);

  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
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
  for (size_t i = 0; i < d.nlearn * d.dlearn; i += d.dlearn) {
    float denominator = 0;
    for (size_t j = 0; j < d.dlearn; j++) {
      size_t id = i + j;
      denominator += d.learn[id] * d.learn[id];
    }

    denominator = sqrtf(denominator);
    for (size_t j = 0; j < d.dbase; j++) {
      d.learn[i + j] /= denominator;
    }
  }
  int ncentroids = 100, niterations = 20;
  float *centroids = new float[ncentroids * d.dlearn];
  // Initial assignment
  for (size_t i = 0, j = 0; i < d.nlearn; i += d.nlearn / ncentroids, j++) {
    for (size_t k = 0; k < d.dlearn; k++) {
      centroids[j * d.dlearn + k] = d.learn[i * d.dlearn + k];
    }
  }
  for (size_t i = 0; i < niterations; i++) {
    std::vector<std::vector<int>> buckets(ncentroids);
    for (size_t v = 0; v < d.nlearn; v++) {
      float max = -1;
      size_t max_idx = 0;
      for (size_t j = 0; j < 100; j++) {
        float sim = 0;
        for (size_t k = 0; k < d.dlearn; k++) {
          sim += d.learn[v * d.dlearn + k] * centroids[j * d.dlearn + k];
        }
        if (sim > max) {
          max = sim;
          max_idx = j;
        }
      }
      buckets[max_idx].push_back(v);
    }
    for (size_t b = 0; b < ncentroids; b++) {
      for (size_t j = 0; j < d.dlearn; j++) {
        float sum = 0;
        for (size_t k = 0; k < buckets[b].size(); k++) {
          sum += d.learn[buckets[b][k] * d.dlearn + j];
        }
        centroids[b * d.dlearn + j] = sum / buckets[b].size();
      }
    }
  }
  delete[] centroids;
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
