#include <rpcmem.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "ap_util.hpp"
#include "dsp_rpc.h"
#include "dsp_util.hpp"

void print_difference_count(float *dbase, size_t dnbase, size_t ddbase) {
  size_t num_diff = 0;
  for (size_t i = 0; i < dnbase * ddbase; i += ddbase) {
    float sum_sq = 0.0f;
    for (size_t j = 0; j < ddbase; j++) {
      sum_sq += dbase[i + j] * dbase[i + j];
    }
    if (fabs(sum_sq - 1.0f) > 1e-3) {
      num_diff++;
    }
  }
  std::cout << "Number of embeddings with norm != 1: " << num_diff << std::endl;
  std::cout << "db[1] = [";
  for (size_t i = 0; i < std::min<size_t>(10ul, ddbase); i++) {
    std::cout << dbase[128 + i] << ", ";
  }
  std::cout << "]" << std::endl;
}

void perform_dsp_io_experiment(remote_handle64 handle, std::string dataset_name) {
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_test_io(handle, dataset_name.c_str());
  if (error_code) {
    std::cerr << "Error in dsp_rpc_test_io: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "IO time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}

void perform_dsp_indexing_trivial_experiment(remote_handle64 handle, dataset d) {
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<unsigned long>(10ul, d.dbase); i++) {
    std::cout << d.base[i] << ", ";
  }
  std::cout << "]" << std::endl;
  int64 duration;
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_indexing_trivial(handle, d.base, d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Indexing time (From DSP): " << duration << "[µs]" << std::endl;
  print_difference_count(d.base, d.nbase, d.dbase);
}

void perform_dsp_indexing_qhl_experiment(remote_handle64 handle, dataset d) {
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<unsigned long>(10ul, d.dbase); i++) {
    std::cout << d.base[i] << ", ";
  }
  std::cout << "]" << std::endl;
  int64 duration;
  float *result = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                        d.nbase * d.dbase * sizeof(float));
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_indexing_qhl(handle, d.base, d.nbase * d.dbase, result,
                                        d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Indexing time (From DSP): " << duration << "[µs]" << std::endl;

  print_difference_count(result, d.nbase, d.dbase);

  rpcmem_free(result);
}

void perform_dsp_indexing_hvx_experiment(remote_handle64 handle, dataset d) {
  std::cout << "db[0] = [";
  for (size_t i = 0; i < d.dbase; i++) {
    std::cout << d.base[128 + i] << ", ";
  }
  std::cout << "]" << std::endl;
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_indexing_hvx(handle, d.base, d.nbase * d.dbase, d.dbase);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;

  // print_difference_count(d.base, d.nbase, d.dbase);
}

void perform_dsp_indexing_batched_experiment(remote_handle64 handle, dataset d) {
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<size_t>(10ul, d.dbase); i++) {
    std::cout << d.base[i] << ", ";
  }
  std::cout << "]" << std::endl;
  int64 duration, total = 0;
  size_t batch_size = 1000;
  float *result = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                        d.dbase * batch_size * sizeof(float));
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  for (size_t i = 0; i < d.nbase * d.dbase; i += d.dbase * batch_size) {
    int error_code = dsp_rpc_indexing_batched(handle, d.base + i, d.dbase * batch_size, result,
                                              d.dbase * batch_size, &duration);
    if (error_code) {
      std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
    }
    total += duration;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Indexing time (From DSP): " << total << "[µs]" << std::endl;
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<size_t>(10ul, d.dbase); i++) {
    std::cout << result[i] << ", ";
  }
  std::cout << "]" << std::endl;

  rpcmem_free(result);
}

void perform_dsp_indexing_threaded_experiment(remote_handle64 handle, dataset d) {
  int return_status = set_relative_thread_priority();
  if (return_status) {
    return;
  }
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<size_t>(10ul, d.dbase); i++) {
    std::cout << d.base[i] << ", ";
  }
  std::cout << "]" << std::endl;
  int64 duration;
  float *result = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                        d.nbase * d.dbase * sizeof(float));
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  int error_code = dsp_rpc_indexing_threaded(handle, d.base, d.nbase * d.dbase, result,
                                             d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Indexing time (From DSP): " << duration << "[µs]" << std::endl;
  std::cout << "db[0] = [";
  for (size_t i = 0; i < std::min<size_t>(10ul, d.dbase); i++) {
    std::cout << result[i] << ", ";
  }
  std::cout << "]" << std::endl;

  rpcmem_free(result);
}

void perform_dsp_indexing_threaded_hvx_experiment(remote_handle64 handle, dataset d) {
  int64 duration;
#ifdef IS_ITRACE_DISABLED
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
#endif
  int error_code =
      dsp_rpc_indexing_threaded_hvx(handle, d.base, d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
#ifdef IS_ITRACE_DISABLED
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Indexing time (From DSP): " << duration << "[µs]" << std::endl;
#endif
  print_difference_count(d.base, d.nbase, d.dbase);
}

void perform_dsp_searching_trivial_experiment(remote_handle64 handle, dataset d) {
  int64 duration;
  int error_code = dsp_rpc_indexing_trivial(handle, d.base, d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  unsigned *result = (unsigned *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                              d.nquery * d.dgroundtruth * sizeof(unsigned));
  error_code =
      dsp_rpc_searching_trivial(handle, d.base, d.nbase * d.dbase, d.dbase, d.query,
                                d.nquery * d.dquery, result, d.nquery * d.dgroundtruth, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_search: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();

  float total_recall = 0.0f;
  for (size_t i = 0; i < d.nquery * d.dquery; i += d.dquery) {
    int *groundtruth = d.groundtruth + (i / d.dquery) * d.dgroundtruth;
    std::set<int> groundtruth_set(groundtruth, groundtruth + d.dgroundtruth);
    unsigned int *result_subset = result + (i / d.dquery) * d.dgroundtruth;
    std::set<int> result_set(result_subset, result_subset + d.dgroundtruth);
    std::vector<int> diff;
    std::set_difference(groundtruth_set.begin(), groundtruth_set.end(), result_set.begin(),
                        result_set.end(), std::back_inserter(diff));
    float recall = 1.0f - (float)diff.size() / d.dgroundtruth;
    total_recall += recall;
  }
  total_recall /= d.nquery;
  std::cout << "Recall: " << total_recall << std::endl;

  std::cout << "Searching time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Searching time (From DSP): " << duration << "[µs]" << std::endl;

  rpcmem_free(result);
}

void perform_dsp_searching_qhl_experiment(remote_handle64 handle, dataset d) {
  int64 duration;
  int error_code = dsp_rpc_indexing_trivial(handle, d.base, d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  float *normalized_query = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                                  d.nquery * d.dquery * sizeof(float));
  error_code = dsp_rpc_indexing_qhl(handle, d.query, d.nquery * d.dquery, normalized_query,
                                    d.nquery * d.dquery, d.dquery, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  rpcmem_free(d.query);
  d.query = normalized_query;
  unsigned *result = (unsigned *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                              d.nquery * d.dgroundtruth * sizeof(unsigned));
  error_code =
      dsp_rpc_searching_qhl(handle, d.base, d.nbase * d.dbase, d.dbase, d.query,
                            d.nquery * d.dquery, result, d.nquery * d.dgroundtruth, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_search: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();

  float total_recall = 0.0f;
  for (size_t i = 0; i < d.nquery; i++) {
    int *groundtruth = d.groundtruth + i * d.dgroundtruth;
    std::set<int> groundtruth_set(groundtruth, groundtruth + d.dgroundtruth);
    unsigned int *result_subset = result + i * d.dgroundtruth;
    std::set<int> result_set(result_subset, result_subset + d.dgroundtruth);
    std::vector<int> diff;
    std::set_difference(groundtruth_set.begin(), groundtruth_set.end(), result_set.begin(),
                        result_set.end(), std::back_inserter(diff));
    float recall = 1.0f - (float)diff.size() / d.dgroundtruth;
    total_recall += recall;
  }
  total_recall /= d.nquery;
  std::cout << "Recall: " << total_recall << std::endl;

  std::cout << "Searching time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Searching time (From DSP): " << duration << "[µs]" << std::endl;

  rpcmem_free(result);
}

struct element {
  float distance;
  int index;
  bool operator>(const element &other) const { return distance > other.distance; }
};

void perform_dsp_searching_hybrid_experiment(remote_handle64 handle, dataset d) {
  int64 duration;
  int64 total_dsp_duration = 0, total_rpc_duration = 0;
  int batch_size = 32;
  int error_code =
      dsp_rpc_indexing_threaded_hvx(handle, d.base, d.nbase * d.dbase, d.dbase, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }
  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();

  error_code =
      dsp_rpc_indexing_threaded_hvx(handle, d.query, d.nquery * d.dquery, d.dquery, &duration);
  if (error_code) {
    std::cerr << "Error in dsp_rpc_index: " << error_code << std::endl;
  }

  std::chrono::system_clock::time_point rpc_end = std::chrono::system_clock::now();
  total_rpc_duration +=
      std::chrono::duration_cast<std::chrono::microseconds>(rpc_end - begin).count();
  total_dsp_duration += duration;
  uint32_t *rankings = (uint32_t *)malloc(d.nquery * d.dgroundtruth * sizeof(uint32_t));
  float *result = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                        d.nbase * batch_size * sizeof(float));

  int64 heap_time = 0;
  std::vector<std::vector<element>> heaps(batch_size);
  for (auto &heap : heaps) {
    heap.reserve(d.dgroundtruth + 1);
  }

  for (size_t i = 0; i < d.nquery; i += batch_size) {
    std::chrono::system_clock::time_point rpc_begin = std::chrono::system_clock::now();
    error_code = dsp_rpc_searching_dot_product(
        handle, d.base, d.nbase * d.dbase, d.query + i * d.dquery,
        d.dquery * std::min(d.nquery - i, (size_t)batch_size), batch_size, d.dquery, result,
        d.nbase * batch_size, &duration);
    total_dsp_duration += duration;
    if (error_code) {
      std::cerr << "Error in dsp_rpc_search: " << error_code << std::endl;
    }
    std::chrono::system_clock::time_point rpc_end = std::chrono::system_clock::now();
    total_rpc_duration +=
        std::chrono::duration_cast<std::chrono::microseconds>(rpc_end - rpc_begin).count();
    std::chrono::system_clock::time_point heap_begin = std::chrono::system_clock::now();
    for (size_t j = 0; j < d.nbase; j++) {
      for (size_t q = 0; q < batch_size; q++) {
        if (i + q >= d.nquery) {
          break;
        }
        float distance = result[j * batch_size + q];
        if (heaps[q].size() == d.dgroundtruth && distance < heaps[q].front().distance) {
          continue;
        }
        heaps[q].push_back({distance, (int)j});
        std::push_heap(heaps[q].begin(), heaps[q].end(), std::greater<element>());
        if (heaps[q].size() > d.dgroundtruth) {
          std::pop_heap(heaps[q].begin(), heaps[q].end(), std::greater<element>());
          heaps[q].pop_back();
        }
      }
    }
    for (size_t q = 0; q < batch_size; q++) {
      if (i + q >= d.nquery) {
        heaps[q].clear();
        break;
      }
      for (size_t j = 0; j < d.dgroundtruth; j++) {
        rankings[(i + q) * d.dgroundtruth + j] = heaps[q][j].index;
      }
      heaps[q].clear();
    }
    std::chrono::system_clock::time_point heap_end = std::chrono::system_clock::now();
    heap_time +=
        std::chrono::duration_cast<std::chrono::microseconds>(heap_end - heap_begin).count();
  }
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "End-to-end searching time (From AP): "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
  std::cout << "Total DSP runtime: " << total_dsp_duration << "[µs]" << std::endl;
  std::cout << "Heap calculation time: " << heap_time << "[µs]" << std::endl;
  std::cout << "RPC time: " << total_rpc_duration - total_dsp_duration << "[µs]" << std::endl;

  free(rankings);
  rpcmem_free(result);

  float total_recall = 0.0f;
  for (size_t i = 0; i < d.nquery; i++) {
    int *groundtruth = d.groundtruth + i * d.dgroundtruth;
    std::set<int> groundtruth_set(groundtruth, groundtruth + d.dgroundtruth);
    uint32_t *result_subset = rankings + i * d.dgroundtruth;
    std::set<int> result_set(result_subset, result_subset + d.dgroundtruth);
    std::vector<int> diff;
    std::set_difference(groundtruth_set.begin(), groundtruth_set.end(), result_set.begin(),
                        result_set.end(), std::back_inserter(diff));
    float recall = 1.0f - (float)diff.size() / d.dgroundtruth;
    total_recall += recall;
  }
  total_recall /= d.nquery;
  std::cout << "Recall: " << total_recall << std::endl;
}
