#include "ap_util.hpp"

#include <cassert>
#include <fstream>
#include <iostream>

#include "rpcmem.h"

float *fvecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  std::ifstream f(fname, std::ios::binary);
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
  *d_out = d;
  *n_out = n;
  // std::cout << "d: " << d << ", n: " << n << std::endl;
  float *x =
      (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS, n * d * sizeof(float));
  f.seekg(0, std::ios::beg);
  float *dummy = new float[1];
  for (size_t i = 0; i < n; i++) {
    f.read((char *)dummy, sizeof(float));
    f.read((char *)(x + i * d), d * sizeof(float));
  }
  delete[] dummy;
  f.close();
  return x;
}
int *ivecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  return (int *)fvecs_read(fname, d_out, n_out);
}

dataset read_data(std::string dataset_name) {
  std::string parent_dir = "/data/local/tmp/";
  std::string learnfile = parent_dir + dataset_name + "/" + dataset_name + "_learn.fvecs";
  std::string basefile = parent_dir + dataset_name + "/" + dataset_name + "_base.fvecs";
  std::string queryfile = parent_dir + dataset_name + "/" + dataset_name + "_query.fvecs";
  std::string gtfile = parent_dir + dataset_name + "/" + dataset_name + "_groundtruth.ivecs";

  dataset d;
  d.learn = fvecs_read(learnfile, &d.dlearn, &d.nlearn);
  d.base = fvecs_read(basefile, &d.dbase, &d.nbase);
  d.query = fvecs_read(queryfile, &d.dquery, &d.nquery);
  d.nquery = 100;
  float *truncated_queries = (float *)rpcmem_alloc(RPCMEM_DEFAULT_HEAP, RPCMEM_DEFAULT_FLAGS,
                                                   100 * d.dquery * sizeof(float));
  for (size_t i = 0; i < 100 * d.dquery; i++) {
    truncated_queries[i] = d.query[i];
  }
  rpcmem_free(d.query);
  d.query = truncated_queries;

  d.groundtruth = ivecs_read(gtfile, &d.dgroundtruth, &d.ngroundtruth);
  return d;
}
