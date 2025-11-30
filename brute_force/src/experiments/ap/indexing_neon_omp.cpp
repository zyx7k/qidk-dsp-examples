#include <arm_acle.h>
#include <arm_neon.h>

#include <chrono>
#include <iostream>

#include "ap_experiments.hpp"
#include "ap_util.hpp"

void index_with_neon_omp(float *db, int db_size, int embedding_size) {
#pragma omp parallel num_threads(8)
#pragma omp for schedule(monotonic : dynamic)
  for (int i = 0; i < db_size * embedding_size; i += embedding_size) {
    float32x4_t acc1 = vdupq_n_f32(0.0f), acc2 = vdupq_n_f32(0.0f), acc3 = vdupq_n_f32(0.0f),
                acc4 = vdupq_n_f32(0.0f);
    float32_t denominator = 0.0f;
    float32x4x4_t elements0 = vld4q_f32(db + i), elements1 = vld4q_f32(db + i + 16),
                  elements2 = vld4q_f32(db + i + 32), elements3 = vld4q_f32(db + i + 48),
                  elements4 = vld4q_f32(db + i + 64), elements5 = vld4q_f32(db + i + 80),
                  elements6 = vld4q_f32(db + i + 96), elements7 = vld4q_f32(db + i + 112);
    // for (int j = i; j < i + embedding_size; j += 16) {
    //   float32x4x4_t elements = vld4q_f32(db + j);
    //   acc1 = vfmaq_f32(acc1, elements.val[0], elements.val[0]);
    //   acc2 = vfmaq_f32(acc2, elements.val[1], elements.val[1]);
    //   acc3 = vfmaq_f32(acc3, elements.val[2], elements.val[2]);
    //   acc4 = vfmaq_f32(acc4, elements.val[3], elements.val[3]);
    // }
    acc1 = vfmaq_f32(acc1, elements0.val[0], elements0.val[0]);
    acc2 = vfmaq_f32(acc2, elements0.val[1], elements0.val[1]);
    acc3 = vfmaq_f32(acc3, elements0.val[2], elements0.val[2]);
    acc4 = vfmaq_f32(acc4, elements0.val[3], elements0.val[3]);
    acc1 = vfmaq_f32(acc1, elements1.val[0], elements1.val[0]);
    acc2 = vfmaq_f32(acc2, elements1.val[1], elements1.val[1]);
    acc3 = vfmaq_f32(acc3, elements1.val[2], elements1.val[2]);
    acc4 = vfmaq_f32(acc4, elements1.val[3], elements1.val[3]);
    acc1 = vfmaq_f32(acc1, elements2.val[0], elements2.val[0]);
    acc2 = vfmaq_f32(acc2, elements2.val[1], elements2.val[1]);
    acc3 = vfmaq_f32(acc3, elements2.val[2], elements2.val[2]);
    acc4 = vfmaq_f32(acc4, elements2.val[3], elements2.val[3]);
    acc1 = vfmaq_f32(acc1, elements3.val[0], elements3.val[0]);
    acc2 = vfmaq_f32(acc2, elements3.val[1], elements3.val[1]);
    acc3 = vfmaq_f32(acc3, elements3.val[2], elements3.val[2]);
    acc4 = vfmaq_f32(acc4, elements3.val[3], elements3.val[3]);
    acc1 = vfmaq_f32(acc1, elements4.val[0], elements4.val[0]);
    acc2 = vfmaq_f32(acc2, elements4.val[1], elements4.val[1]);
    acc3 = vfmaq_f32(acc3, elements4.val[2], elements4.val[2]);
    acc4 = vfmaq_f32(acc4, elements4.val[3], elements4.val[3]);
    acc1 = vfmaq_f32(acc1, elements5.val[0], elements5.val[0]);
    acc2 = vfmaq_f32(acc2, elements5.val[1], elements5.val[1]);
    acc3 = vfmaq_f32(acc3, elements5.val[2], elements5.val[2]);
    acc4 = vfmaq_f32(acc4, elements5.val[3], elements5.val[3]);
    acc1 = vfmaq_f32(acc1, elements6.val[0], elements6.val[0]);
    acc2 = vfmaq_f32(acc2, elements6.val[1], elements6.val[1]);
    acc3 = vfmaq_f32(acc3, elements6.val[2], elements6.val[2]);
    acc4 = vfmaq_f32(acc4, elements6.val[3], elements6.val[3]);
    acc1 = vfmaq_f32(acc1, elements7.val[0], elements7.val[0]);
    acc2 = vfmaq_f32(acc2, elements7.val[1], elements7.val[1]);
    acc3 = vfmaq_f32(acc3, elements7.val[2], elements7.val[2]);
    acc4 = vfmaq_f32(acc4, elements7.val[3], elements7.val[3]);
    float32x4_t acc_wide = vaddq_f32(vaddq_f32(acc1, acc2), vaddq_f32(acc3, acc4));
    float32_t acc = vaddvq_f32(acc_wide);
    float32x4_t scale = vdupq_n_f32(vrsqrtes_f32(acc));
    // for (int j = i; j < i + embedding_size; j += 16) {
    //   float32x4x4_t elements = vld4q_f32(db + j);
    //   elements.val[0] = vmulq_f32(elements.val[0], scale);
    //   elements.val[1] = vmulq_f32(elements.val[1], scale);
    //   elements.val[2] = vmulq_f32(elements.val[2], scale);
    //   elements.val[3] = vmulq_f32(elements.val[3], scale);
    //   vst4q_f32(db + j, elements);
    // }
    elements0.val[0] = vmulq_f32(elements0.val[0], scale);
    elements0.val[1] = vmulq_f32(elements0.val[1], scale);
    elements0.val[2] = vmulq_f32(elements0.val[2], scale);
    elements0.val[3] = vmulq_f32(elements0.val[3], scale);
    elements1.val[0] = vmulq_f32(elements1.val[0], scale);
    elements1.val[1] = vmulq_f32(elements1.val[1], scale);
    elements1.val[2] = vmulq_f32(elements1.val[2], scale);
    elements1.val[3] = vmulq_f32(elements1.val[3], scale);
    elements2.val[0] = vmulq_f32(elements2.val[0], scale);
    elements2.val[1] = vmulq_f32(elements2.val[1], scale);
    elements2.val[2] = vmulq_f32(elements2.val[2], scale);
    elements2.val[3] = vmulq_f32(elements2.val[3], scale);
    elements3.val[0] = vmulq_f32(elements3.val[0], scale);
    elements3.val[1] = vmulq_f32(elements3.val[1], scale);
    elements3.val[2] = vmulq_f32(elements3.val[2], scale);
    elements3.val[3] = vmulq_f32(elements3.val[3], scale);
    elements4.val[0] = vmulq_f32(elements4.val[0], scale);
    elements4.val[1] = vmulq_f32(elements4.val[1], scale);
    elements4.val[2] = vmulq_f32(elements4.val[2], scale);
    elements4.val[3] = vmulq_f32(elements4.val[3], scale);
    elements5.val[0] = vmulq_f32(elements5.val[0], scale);
    elements5.val[1] = vmulq_f32(elements5.val[1], scale);
    elements5.val[2] = vmulq_f32(elements5.val[2], scale);
    elements5.val[3] = vmulq_f32(elements5.val[3], scale);
    elements6.val[0] = vmulq_f32(elements6.val[0], scale);
    elements6.val[1] = vmulq_f32(elements6.val[1], scale);
    elements6.val[2] = vmulq_f32(elements6.val[2], scale);
    elements6.val[3] = vmulq_f32(elements6.val[3], scale);
    elements7.val[0] = vmulq_f32(elements7.val[0], scale);
    elements7.val[1] = vmulq_f32(elements7.val[1], scale);
    elements7.val[2] = vmulq_f32(elements7.val[2], scale);
    elements7.val[3] = vmulq_f32(elements7.val[3], scale);
    vst4q_f32(db + i, elements0);
    vst4q_f32(db + i + 16, elements1);
    vst4q_f32(db + i + 32, elements2);
    vst4q_f32(db + i + 48, elements3);
    vst4q_f32(db + i + 64, elements4);
    vst4q_f32(db + i + 80, elements5);
    vst4q_f32(db + i + 96, elements6);
    vst4q_f32(db + i + 112, elements7);
  }
}

void perform_ap_indexing_neon_omp_experiment(std::string dataset_name) {
  dataset d = read_data(dataset_name);

  std::chrono::system_clock::time_point begin = std::chrono::system_clock::now();
  index_with_neon_omp(d.base, d.nbase, d.dbase);
  std::chrono::system_clock::time_point end = std::chrono::system_clock::now();
  std::cout << "Indexing time: "
            << std::chrono::duration_cast<std::chrono::microseconds>(end - begin).count() << "[µs]"
            << std::endl;
}
