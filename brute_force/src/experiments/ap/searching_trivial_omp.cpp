#include <cassert>
#include <chrono>
#include <cmath>
#include <iostream>
#include <queue>
#include <vector>

#include "ap_experiments.hpp"
#include "ap_util.hpp"

#ifndef CALCULATE_RECALL
#define CALCULATE_RECALL 0
#endif

#if CALCULATE_RECALL
#include <queue>
#include <set>
#endif

void perform_ap_searching_trivial_omp_experiment(std::string dataset_name) {
  dataset d = read_data(dataset_name);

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

  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
#if CALCULATE_RECALL
  float total_recall = 0;
#endif
#pragma omp parallel num_threads(8)
#pragma omp for schedule(monotonic : dynamic)
  for (size_t i = 0; i < d.nquery * d.dquery; i += d.dquery) {
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>,
                        std::greater<std::pair<float, int>>>
        heap;
    float query_denominator = 0;
    for (size_t k = 0; k < d.dquery; k++) {
      query_denominator += d.query[i + k] * d.query[i + k];
    }
    query_denominator = sqrtf(query_denominator);
    for (size_t k = 0; k < d.dquery; k++) {
      d.query[i + k] /= query_denominator;
    }
    for (size_t j = 0; j < d.nbase * d.dbase; j += d.dbase) {
      float distance = 0;
      for (size_t k = 0; k < d.dquery; k++) {
        distance += d.query[i + k] * d.base[j + k];
      }
      heap.push({distance, j / d.dbase});
      if (heap.size() > d.dgroundtruth) {
        heap.pop();
      }
    }
#if CALCULATE_RECALL
    int *groundtruth = d.groundtruth + (i / d.dquery) * d.dgroundtruth;
    std::set<int> groundtruth_set(groundtruth, groundtruth + d.dgroundtruth);
    std::set<int> result_set;
    while (!heap.empty()) {
      result_set.insert(heap.top().second);
      heap.pop();
    }
    std::vector<int> diff;
    std::set_difference(groundtruth_set.begin(), groundtruth_set.end(), result_set.begin(),
                        result_set.end(), std::back_inserter(diff));
    float recall = 1.0f - (float)diff.size() / d.dgroundtruth;
    total_recall += recall;
#endif
  }
#if CALCULATE_RECALL
  total_recall /= d.nquery;
  std::cout << "Recall: " << total_recall << std::endl;
#endif
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Searching time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
