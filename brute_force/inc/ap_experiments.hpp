#include <string>

void perform_ap_io_experiment(std::string dataset_name);
void perform_ap_indexing_trivial_experiment(std::string dataset_name);
void perform_ap_indexing_trivial_omp_experiment(std::string dataset_name);
void perform_ap_indexing_neon_experiment(std::string dataset_name);
void perform_ap_indexing_neon_omp_experiment(std::string dataset_name);
void perform_ap_searching_trivial_experiment(std::string dataset_name);
void perform_ap_searching_trivial_omp_experiment(std::string dataset_name);
void perform_ap_searching_neon_experiment(std::string dataset_name);
void perform_ap_searching_neon_omp_experiment(std::string dataset_name);

void index_with_neon(float *db, int db_size, int embedding_size);
