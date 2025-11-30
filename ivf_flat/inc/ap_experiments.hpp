#include <string>

void perform_ap_hello_world_experiment(std::string dataset_name);
void perform_ap_indexing_experiment(std::string dataset_name);
void perform_ap_searching_experiment(std::string dataset_name);
void index_with_neon(float *db, int db_size, int embedding_size);
