#include "dsp_util.hpp"

#include <iostream>

#include "AEEStdErr.h"
#include "domain.h"
#include "dsp_rpc.h"
#ifndef IS_ITRACE_DISABLED
#include "itrace.h"
#include "itrace_dsp_events_pmu.h"
#endif
#include "remote.h"

#define RELATIVE_THREAD_PRIORITY -50
#define EVENT_READER_PERIOD_US 1000
#define EVENT_READER_THREAD_PRIORITY 128

remote_handle64 setup_session() {
  struct remote_rpc_control_unsigned_module data;
  data.domain = CDSP_DOMAIN_ID;
  data.enable = 1;
  int error_code =
      remote_session_control(DSPRPC_CONTROL_UNSIGNED_MODULE, (void *)&data, sizeof(data));
  if (error_code == AEE_EBADPARM) {
    std::cout << "Unsigned module loading is not supported" << std::endl;
    return error_code;
  } else if (error_code == AEE_EINVALIDDOMAIN) {
    std::cout << "Invalid domain" << std::endl;
    return error_code;
  }
  if (error_code != AEE_SUCCESS) {
    std::cout << "Error " << error_code << " in remote_session_control" << std::endl;
    return error_code;
  }
  remote_handle64 handle = -1;
  error_code = dsp_rpc_open(dsp_rpc_URI CDSP_DOMAIN, &handle);
  if (error_code != AEE_SUCCESS) {
    std::cout << "Error " << error_code << " in dsp_rpc_open" << std::endl;
    return error_code;
  }
  return handle;
}

void setup_itrace_logger(itrace_logger_handle_t &logger_handle,
                         itrace_profiler_handle_t &dsp_handle) {
#ifndef IS_ITRACE_DISABLED
  itrace_open_logger(CPU_DOMAIN_ID, &logger_handle);
  itrace_set_root_filename(logger_handle, "/data/local/tmp/itrace_results/dsp_from_cpu");

  char itracemp_root_filename[ITRACE_MAX_LENGTH_FILENAME];
  itrace_get_root_filename(logger_handle, itracemp_root_filename);
  std::cout << "Root filename: " << itracemp_root_filename << std::endl;
  itrace_open_profiler(logger_handle, CDSP_DOMAIN_ID, 1024 * 1024, &dsp_handle);
#endif
}

void add_events(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle) {
#ifndef IS_ITRACE_DISABLED
  // itrace_add_all_pmu_events(dsp_handle);
  itrace_event_t dsp_events_array[ITRACE_MAX_NUMBER_EVENTS_TO_REGISTER];
  dsp_events_array[0].event_id = ITRACE_DSP_EVENT_PMU_HVX_REG_ORDER;
  dsp_events_array[1].event_id = ITRACE_DSP_EVENT_PMU_HVXLD_L2;
  dsp_events_array[2].event_id = ITRACE_DSP_EVENT_PMU_HVXLD_L2_MISS;
  dsp_events_array[3].event_id = ITRACE_DSP_EVENT_PMU_HVXST_L2;
  dsp_events_array[4].event_id = ITRACE_DSP_EVENT_PMU_HVXST_L2_MISS;
  dsp_events_array[5].event_id = ITRACE_DSP_EVENT_PMU_DCACHE_DEMAND_MISS;
  dsp_events_array[6].event_id = ITRACE_DSP_EVENT_PMU_HVX_ST_L2_OUTSTANDING;
  dsp_events_array[7].event_id = ITRACE_DSP_EVENT_PMU_HVX_LD_L2_OUTSTANDING;
  itrace_add_events(dsp_handle, dsp_events_array, 8);
#endif
}

void register_events(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle) {
#ifndef IS_ITRACE_DISABLED
  itrace_event_t attempted_to_register_dsp_events[ITRACE_MAX_NUMBER_REGISTERED_EVENTS + 1];
  int num_attempted_to_register_dsp_events = 0;
  itrace_register_events(dsp_handle, attempted_to_register_dsp_events,
                         &num_attempted_to_register_dsp_events);
  std::cout << "Registered " << num_attempted_to_register_dsp_events << " events" << std::endl;
#endif
}

void close_itrace_logger(itrace_logger_handle_t &logger_handle,
                         itrace_profiler_handle_t &dsp_handle) {
#ifndef IS_ITRACE_DISABLED
  if (!dsp_handle) {
    return;
  }
  itrace_flush_logs(logger_handle);
  std::this_thread::sleep_for(std::chrono::seconds(1));
  itrace_close_profiler(dsp_handle);
  itrace_close_logger(logger_handle);
#endif
}

void start_tracing(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle,
                   std::string trace_name) {
#ifndef IS_ITRACE_DISABLED
  if (!dsp_handle) {
    return;
  }
  itrace_start_section(dsp_handle, trace_name.c_str(), NULL);
#endif
}

void stop_tracing(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle) {
#ifndef IS_ITRACE_DISABLED
  if (!dsp_handle) {
    return;
  }
  itrace_end_section(dsp_handle, NULL);
#endif
}

int set_relative_thread_priority() {
  struct remote_rpc_relative_thread_priority data;
  data.domain = CDSP_DOMAIN_ID;
  data.relative_thread_priority = RELATIVE_THREAD_PRIORITY;
  int error_code =
      remote_session_control(FASTRPC_RELATIVE_THREAD_PRIORITY, (void *)&data, sizeof(data));
  if (error_code != AEE_SUCCESS) {
    std::cout << "Error " << error_code << " in remote_session_control" << std::endl;
  }
  return error_code;
}

int close_session(remote_handle64 handle) {
  int error_code = dsp_rpc_close(handle);
  if (error_code != AEE_SUCCESS) {
    std::cout << "Error " << error_code << " in dsp_rpc_close" << std::endl;
    return error_code;
  }
  return error_code;
}
