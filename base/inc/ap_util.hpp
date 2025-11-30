#include <stddef.h>

#include <string>

struct dataset {
  float *learn, *base, *query;
  int *groundtruth;
  size_t nlearn, nbase, nquery, ngroundtruth;
  size_t dlearn, dbase, dquery, dgroundtruth;
};

dataset read_data(std::string dataset_name);
