#include <string>

#include "itrace_types.h"
#include "remote.h"

remote_handle64 setup_session();
int set_relative_thread_priority();
int close_session(remote_handle64 handle);
void setup_itrace_logger(itrace_logger_handle_t &logger_handle,
                         itrace_profiler_handle_t &dsp_handle);
void close_itrace_logger(itrace_logger_handle_t &logger_handle,
                         itrace_profiler_handle_t &dsp_handle);
void add_events(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle);
void register_events(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle);
void start_tracing(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle,
                   std::string trace_name);
void stop_tracing(itrace_logger_handle_t &logger_handle, itrace_profiler_handle_t &dsp_handle);
