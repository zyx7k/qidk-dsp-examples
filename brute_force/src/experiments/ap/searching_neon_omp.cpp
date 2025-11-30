#include <arm_acle.h>
#include <arm_neon.h>

#include <algorithm>
#include <chrono>
#include <iostream>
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

struct heap_element {
  float distance;
  int index;
  bool operator>(const heap_element &other) const { return distance > other.distance; }
  operator int() const { return index; }
};

void perform_ap_searching_neon_omp_experiment(std::string dataset_name) {
  dataset d = read_data(dataset_name);

  index_with_neon(d.base, d.nbase, d.dbase);

  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  index_with_neon(d.query, d.nquery, d.dquery);

#if CALCULATE_RECALL
  float total_recall = 0;
#endif

#pragma omp parallel num_threads(8)
  {
    std::vector<heap_element> heap;
    heap.reserve(d.dgroundtruth + 1);

#pragma omp for schedule(monotonic : dynamic)
    for (size_t i = 0; i < d.nquery * d.dquery; i += d.dquery) {
      for (int j = 0; j < d.nbase * d.dbase; j += d.dbase) {
        float32x4_t acc1 = vdupq_n_f32(0.0f), acc2 = vdupq_n_f32(0.0f), acc3 = vdupq_n_f32(0.0f),
                    acc4 = vdupq_n_f32(0.0f);
        for (int k = 0; k < d.dquery; k += 16) {
          float32x4x4_t base_elements = vld4q_f32(d.base + j + k);
          float32x4x4_t query_elements = vld4q_f32(d.query + i + k);
          acc1 = vmlaq_f32(acc1, query_elements.val[0], base_elements.val[0]);
          acc2 = vmlaq_f32(acc2, query_elements.val[1], base_elements.val[1]);
          acc3 = vmlaq_f32(acc3, query_elements.val[2], base_elements.val[2]);
          acc4 = vmlaq_f32(acc4, query_elements.val[3], base_elements.val[3]);
        }
        float32_t dot_product =
            vaddvq_f32(acc1) + vaddvq_f32(acc2) + vaddvq_f32(acc3) + vaddvq_f32(acc4);
        heap.push_back({dot_product, j / (int)d.dbase});
        std::push_heap(heap.begin(), heap.end(), std::greater<heap_element>());
        if (heap.size() > d.dgroundtruth) {
          std::pop_heap(heap.begin(), heap.end(), std::greater<heap_element>());
          heap.pop_back();
        }
      }
#if CALCULATE_RECALL
      int *groundtruth = d.groundtruth + (i / d.dquery) * d.dgroundtruth;
      std::set<int> groundtruth_set(groundtruth, groundtruth + d.dgroundtruth);
      std::set<int> result_set(heap.begin(), heap.end());
      std::vector<int> diff;
      std::set_difference(groundtruth_set.begin(), groundtruth_set.end(), result_set.begin(),
                          result_set.end(), std::back_inserter(diff));
      float recall = 1.0f - (float)diff.size() / d.dgroundtruth;
      total_recall += recall;
#endif
      heap.clear();
    }
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();

#if CALCULATE_RECALL
  std::cout << "Recall: " << total_recall / d.nquery << std::endl;
#endif

  std::cout << "Searching time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
