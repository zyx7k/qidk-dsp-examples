#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

#include "AEEStdErr.h"
#include "HAP_perf.h"
#include "dsp_rpc.h"

float *dsp_fvecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  std::cout << "Reading file: " << fname.c_str() << std::endl;
  std::ifstream f(fname.c_str(), std::ios::binary);
  if (!f) {
    std::cerr << "could not open " << fname.c_str() << std::endl;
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
  std::cout << "d: " << d << ", n: " << n << std::endl;
  float *x = new float[n * (d + 1)];

  std::cout << "Allocated memory" << std::endl;
  f.seekg(0, std::ios::beg);
  for (size_t i = 0; i < n; i++) {
    if (i % 1000 == 0) {
      std::cout << "Reading file: " << i << "/" << n << std::endl;
    }
    f.read((char *)(x + i * (d + 1)), (d + 1) * sizeof(float));
  }
  f.close();
  return x;
}
int *dsp_ivecs_read(std::string fname, size_t *d_out, size_t *n_out) {
  return (int *)dsp_fvecs_read(fname, d_out, n_out);
}

struct dataset {
  float *learn, *base, *query;
  int *groundtruth;
  size_t nlearn, nbase, nquery, ngroundtruth;
};

dataset read_data(std::string learnfile, std::string basefile, std::string queryfile,
                  std::string gtfile) {
  dataset d;
  size_t blearn, bbase, bquery, bgroundtruth;
  d.learn = dsp_fvecs_read(learnfile, &d.nlearn, &blearn);
  d.base = dsp_fvecs_read(basefile, &d.nbase, &bbase);
  d.query = dsp_fvecs_read(queryfile, &d.nquery, &bquery);
  d.groundtruth = dsp_ivecs_read(gtfile, &d.ngroundtruth, &bgroundtruth);
  return d;
}

AEEResult dsp_rpc_test_io(remote_handle64 _h, const char *name) {
  std::string dataset_name = name;
  std::string parent_dir = "./";

  std::stringstream learnfile_ss;
  learnfile_ss << parent_dir << dataset_name << "/" << dataset_name << "_learn.fvecs";
  std::string learnfile = learnfile_ss.str();
  std::stringstream basefile_ss;
  basefile_ss << parent_dir << dataset_name << "/" << dataset_name << "_base.fvecs";
  std::string basefile = basefile_ss.str();
  std::stringstream queryfile_ss;
  queryfile_ss << parent_dir << dataset_name << "/" << dataset_name << "_query.fvecs";
  std::string queryfile = queryfile_ss.str();
  std::stringstream gtfile_ss;
  gtfile_ss << parent_dir << dataset_name << "/" << dataset_name << "_groundtruth.ivecs";
  std::string gtfile = gtfile_ss.str();
  uint64 start_time = HAP_perf_get_qtimer_count();
  dataset d = read_data(learnfile, basefile, queryfile, gtfile);
  uint64 end_time = HAP_perf_get_qtimer_count();

  std::cout << "IO time (From DSP): " << HAP_perf_qtimer_count_to_us(end_time - start_time)
            << "[µs]" << std::endl;

  std::cout << "nlearn: " << d.nlearn << std::endl;
  std::cout << "nbase: " << d.nbase << std::endl;
  std::cout << "nquery: " << d.nquery << std::endl;
  std::cout << "ngroundtruth: " << d.ngroundtruth << std::endl;
  return AEE_SUCCESS;
}