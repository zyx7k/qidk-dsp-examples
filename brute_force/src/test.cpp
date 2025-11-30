#include <cstdlib>
#define VERIFY_PRINT_ERROR 1
#define FARF_ERROR 1

#include <remote.h>

#include <fstream>
#include <iostream>
#include <string>

#include "dsp_experiments.hpp"
#include "dsp_util.hpp"
#include "rpcmem.h"

float *test_fvecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  std::cout << "Opening " << fname << std::endl;
  std::ifstream f(fname.c_str(), std::ios::binary);
  if (!f) {
    std::cerr << "could not open " << fname << std::endl;
    perror("");
    abort();
  }
  int d;
  f.read((char *)&d, sizeof(int));
  f.seekg(0, std::ios::end);
  size_t sz = f.tellg();
  f.seekg(0, std::ios::beg);
  size_t n = sz / ((d + 1) * 4);
  // n = std::min<size_t>(n, 10000);
  *d_out = d;
  *n_out = n;
  std::cout << "d: " << d << ", n: " << n << std::endl;
  float *x =
      (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS, n * d * sizeof(float));
  f.seekg(0, std::ios::beg);
  float *dummy = new float[1];
  for (size_t i = 0; i < n; i++) {
    f.read((char *)dummy, sizeof(float));
    f.read((char *)(x + i * d), d * sizeof(float));
    if ((i + 1) % 1000 == 0) {
      std::cout << "Read " << i + 1 << "/" << n << " vectors" << std::endl;
    }
  }
  delete[] dummy;
  f.close();
  return x;
}
int *test_ivecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  return (int *)test_fvecs_read(fname, d_out, n_out);
}

dataset test_read_data(std::string dataset_name) {
  std::string parent_dir = "./";
  // std::string learnfile = parent_dir + dataset_name + "/" + dataset_name + "_learn.fvecs";
  std::string basefile = parent_dir + dataset_name + "/" + dataset_name + "_base.fvecs";
  // std::string queryfile = parent_dir + dataset_name + "/" + dataset_name + "_query.fvecs";
  // std::string gtfile = parent_dir + dataset_name + "/" + dataset_name + "_groundtruth.ivecs";

  dataset d;
  // d.learn = test_fvecs_read(learnfile, &d.dlearn, &d.nlearn);
  d.base = test_fvecs_read(basefile, &d.dbase, &d.nbase);
  // d.query = test_fvecs_read(queryfile, &d.dquery, &d.nquery);
  // d.groundtruth = test_ivecs_read(gtfile, &d.dgroundtruth, &d.ngroundtruth);
  return d;
}

dataset generate_test_data(int size, int dimension, int topk) {
  dataset d;
  d.dbase = dimension;
  d.nbase = size * 10;
  d.base = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                 d.nbase * d.dbase * sizeof(float));
  for (size_t i = 0; i < d.nbase; i++) {
    std::fill_n(d.base + i * d.dbase, d.dbase, i);
    if (i % 1000 == 0) {
      std::cout << "Generated " << i << " bases" << std::endl;
    }
  }
  // std::cout << "db[0] = [";
  // for (size_t i = 0; i < d.dbase; i++) {
  //   std::cout << d.base[i] << ", ";
  // }
  // std::cout << "]" << std::endl;
  // d.dquery = dimension;
  // d.nquery = size;
  // d.query = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
  //                                 d.nquery * d.dquery * sizeof(float));
  // for (size_t i = 0; i < d.nquery; i++) {
  //   for (size_t j = 0; j < d.dquery; j++) {
  //     d.query[i * dimension + j] = i;
  //   }
  //   if (i % 1000 == 0) {
  //     std::cout << "Generated " << i << " queries" << std::endl;
  //   }
  // }
  // d.dgroundtruth = topk;
  // d.ngroundtruth = size;
  // d.groundtruth = (int *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
  //                                     d.ngroundtruth * d.dgroundtruth * sizeof(int));
  // int x = 0;
  // d.groundtruth[x++] = 0;
  // d.groundtruth[x++] = 1;
  // d.groundtruth[x++] = 2;
  // for (size_t i = 1; i < d.nquery - 1; i++) {
  //   d.groundtruth[x++] = i - 1;
  //   d.groundtruth[x++] = i;
  //   d.groundtruth[x++] = i + 1;

  //   if (i % 1000 == 0) {
  //     std::cout << "Generated " << i << " groundtruths" << std::endl;
  //   }
  // }
  // d.groundtruth[x++] = d.nbase - 3;
  // d.groundtruth[x++] = d.nbase - 2;
  // d.groundtruth[x++] = d.nbase - 1;
  return d;
}

int main(int argc, char *argv[]) {
  if (argc < 3) {
    std::cout << "Usage: " << argv[0] << " <dataset_name> <experiment_name>" << std::endl;
    return -1;
  }
  std::string dataset_name = argv[1], experiment_name = argv[2];
  remote_handle64 handle = setup_session();
  // dataset d = test_read_data(dataset_name);
  dataset d = generate_test_data(1000, 128, 3);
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
  } else {
    std::cout << "Unknown experiment: " << experiment_name << std::endl;
  }
  close_session(handle);

  // rpcmem_free(d.learn);
  rpcmem_free(d.base);
  // rpcmem_free(d.query);
  // rpcmem_free(d.groundtruth);

  return 0;
}
