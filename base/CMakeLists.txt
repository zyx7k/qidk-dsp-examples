get_filename_component(PROJECT_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)

cmake_minimum_required(VERSION 3.14.3)
project(${PROJECT_NAME} C CXX ASM)
enable_language(ASM)
cmake_policy(SET CMP0115 OLD)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(HEXAGON_SDK_ROOT)
    include(${HEXAGON_SDK_ROOT}/build/cmake/hexagon_fun.cmake)
else()
    include(${HEXAGON_CMAKE_ROOT}/hexagon_fun.cmake)
endif()

if(EXISTS $ENV{ITRACE_DIR})
    set(ITRACE_DIR $ENV{ITRACE_DIR} )
else()
    set(ITRACE_DIR ${HEXAGON_SDK_ROOT}/libs/itrace)
endif()

find_program(
  CLANG_FORMAT_EXE
  NAMES "clang-format"
  DOC "Path to clang-format executable")

if(NOT CLANG_FORMAT_EXE)
  message(SEND_ERROR "clang-format executable not found")
else()
  message("** Found clang-format")
  message("** clang-format executable location: ${CLANG_FORMAT_EXE}")
endif()

file(
  GLOB_RECURSE
  ALL_SOURCE_FILES
  src/*.cpp
  inc/*.hpp)

add_custom_target(clangformat ALL COMMAND ${CLANG_FORMAT_EXE} -i
                                          ${ALL_SOURCE_FILES})

set(common_incs
    ${CMAKE_CURRENT_BINARY_DIR}/
    ${CMAKE_CURRENT_SOURCE_DIR}/src/
    ${CMAKE_CURRENT_SOURCE_DIR}/inc/
    ${HEXAGON_SDK_ROOT}/incs/
    ${HEXAGON_SDK_ROOT}/incs/HAP/
    ${HEXAGON_SDK_ROOT}/incs/stddef/
    ${HEXAGON_SDK_ROOT}/rtos/qurt/
    ${HEXAGON_SDK_ROOT}/utils/examples/
    ${ITRACE_DIR}/inc/
    qhl_hvx_incs
    qhl_incs
    )

if(NOT DEFINED ENV{TRACE})
  set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DIS_ITRACE_DISABLED")
  set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DIS_ITRACE_DISABLED")
else()
  message(STATUS "itrace directory: ${ITRACE_DIR}")
endif()

include_directories(${common_incs})

if(${OS_TYPE} MATCHES "HLOS")
    add_library(${PROJECT_NAME} SHARED ${CMAKE_CURRENT_BINARY_DIR}/dsp_rpc_stub)
    build_idl(inc/dsp_rpc.idl ${PROJECT_NAME})

    choose_dsprpc(${DSP_TYPE} dsprpc)

    file(GLOB experiment_srcs
      ${CMAKE_CURRENT_SOURCE_DIR}/src/experiments/ap/*.cpp
      ${CMAKE_CURRENT_SOURCE_DIR}/src/experiments/dsp/experiments.cpp)
    file(GLOB util_srcs ${CMAKE_CURRENT_SOURCE_DIR}/src/util/*.cpp)
    set(app_srcs ${CMAKE_CURRENT_SOURCE_DIR}/src/app
                  ${util_srcs}
                  ${experiment_srcs}
    )
    add_executable(${PROJECT_NAME}_device ${app_srcs})

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -ffast-math -funsafe-math-optimizations -march=armv8-a")
    if (CALCULATE_RECALL)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DCALCULATE_RECALL=${CALCULATE_RECALL}")
    endif()

    find_package(OpenMP)

    if (OPENMP_FOUND)
        set (CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${OpenMP_C_FLAGS}")
        set (CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} ${OpenMP_CXX_FLAGS}")
        set (CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} ${OpenMP_EXE_LINKER_FLAGS}")
    endif()

    set_target_properties(${PROJECT_NAME}_device PROPERTIES OUTPUT_NAME ${PROJECT_NAME})

    link_options(${PROJECT_NAME}_device)

    target_compile_definitions(${PROJECT_NAME}_device PUBLIC VERIFY_PRINT_ERROR)

    link_custom_library(${PROJECT_NAME}_device rpcmem)
    link_custom_library(${PROJECT_NAME}_device getopt_custom)
    link_custom_library(${PROJECT_NAME}_device ${dsprpc})
    link_custom_library(${PROJECT_NAME} ${dsprpc})

    include_directories(
        ${common_incs}
        ${HEXAGON_SDK_ROOT}/utils/examples/
    )

    target_link_libraries(${PROJECT_NAME} -fopenmp -static-openmp)
    add_dependencies(${PROJECT_NAME}_device ${PROJECT_NAME})
    target_link_libraries(${PROJECT_NAME}_device ${PROJECT_NAME} -fopenmp -static-openmp)

    copy_binaries(${PROJECT_NAME}_device ${PROJECT_NAME})

    set(ITRACE_HLOS_LIB ${CMAKE_CURRENT_BINARY_DIR}/libitrace.${DLL_EXT})

    if(DEFINED ENV{TRACE})
        if(EXISTS "${ITRACE_DIR}/prebuilt/${PREBUILT_LIB_DIR}/libitrace.so")
            file(COPY ${ITRACE_DIR}/prebuilt/${PREBUILT_LIB_DIR}/libitrace.so DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
            target_link_libraries(${PROJECT_NAME}_device ${ITRACE_HLOS_LIB})
        else()
            message(FATAL_ERROR "No prebuilt binaries were found at ${ITRACE_DIR}")
        endif()
    endif()

    file(COPY ${ITRACE_DIR}/configs/itrace_config_template.txt DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/ship)
else()
    set(ITRACE_DIR_PREBUILT_FOR_MOST_RECENT_ARCHITECTURE_PRESENT "")
    find_hexagon_prebuilt_folder(${ITRACE_DIR}/prebuilt/ ITRACE_DIR_PREBUILT_FOR_MOST_RECENT_ARCHITECTURE_PRESENT)

    file(GLOB rpc_impl_srcs ${CMAKE_CURRENT_SOURCE_DIR}/src/experiments/dsp/rpc_impl/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/experiments/dsp/rpc_impl/*.S)

    set(skel_srcs ${CMAKE_CURRENT_BINARY_DIR}/dsp_rpc_skel
                ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp
                ${rpc_impl_srcs}
    )
    add_library(${PROJECT_NAME}_skel SHARED ${skel_srcs})
    set_target_properties(${PROJECT_NAME}_skel PROPERTIES OUTPUT_NAME dsp_rpc_skel)

    set(q_srcs ${CMAKE_CURRENT_SOURCE_DIR}/src/test
                ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/util/ap_util.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/util/dsp_util.cpp
                ${CMAKE_CURRENT_SOURCE_DIR}/src/experiments/dsp/experiments.cpp
                ${rpc_impl_srcs}
    )
    add_library(${PROJECT_NAME}_q SHARED ${q_srcs})

    target_compile_definitions(${PROJECT_NAME}_q PUBLIC RUN_ON_SIM)

    add_compile_definitions(__V_DYNAMIC__)

    build_idl(inc/dsp_rpc.idl ${PROJECT_NAME}_q)

    link_custom_library(${PROJECT_NAME}_skel qhl_hvx BUILD_SOURCE)
    link_custom_library(${PROJECT_NAME}_skel qhl BUILD_SOURCE)
    link_custom_library(${PROJECT_NAME}_skel qprintf)
    link_custom_library(${PROJECT_NAME}_q qhl_hvx BUILD_SOURCE)
    link_custom_library(${PROJECT_NAME}_q qhl BUILD_SOURCE)
    link_custom_library(${PROJECT_NAME}_q rpcmem)
    link_custom_library(${PROJECT_NAME}_q qprintf)

    function(link_cpp_stdlib target)
        target_link_libraries(${target} ${CMAKE_CURRENT_BINARY_DIR}/ship/libc++abi.so.1)
        target_link_libraries(${target} ${CMAKE_CURRENT_BINARY_DIR}/ship/libc++.so.1 )
    endfunction()

    link_cpp_stdlib(${PROJECT_NAME}_skel)
    link_cpp_stdlib(${PROJECT_NAME}_q)

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fexceptions -std=c++14")
    file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
    file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
    file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++abi.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
    file(COPY ${HEXAGON_LIB_DIR}/${HEXAGON_ARCH}/G0/pic/libc++.so.1.0 DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

    #With Hexagon Tools 8.4.0x, new symbols are added for c++17 compliance,
    #whose definitions are not present on targets earlier to saipan.
    #Link this weak_refs.so to your library for weak definitions of these new symbols.
    string(FIND ${PREBUILT_LIB_DIR} "toolv81" is_toolv81)
    string(FIND ${PREBUILT_LIB_DIR} "toolv82" is_toolv82)
    string(FIND ${PREBUILT_LIB_DIR} "toolv83" is_toolv83)

    if (${is_toolv81} EQUAL -1 AND ${is_toolv82} EQUAL -1 AND ${is_toolv83} EQUAL -1)
        target_link_libraries(${PROJECT_NAME}_skel ${HEXAGON_SDK_ROOT}/libs/weak_refs/ship/hexagon_toolv84/weak_refs.a)
    endif()

    copy_binaries(${PROJECT_NAME}_q ${PROJECT_NAME}_skel)

    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Qunused-arguments -O3 -ffast-math -funsafe-math-optimizations -fexceptions -std=c++14")

    if(DEFINED ENV{TRACE})
        if(EXISTS "${ITRACE_DIR}/prebuilt/${PREBUILT_LIB_DIR}/libritrace_skel.so")
            set(ITRACE_DSP_PREBUILT_LIB ${CMAKE_CURRENT_BINARY_DIR}/ship/libritrace_skel.so)
            file(COPY ${ITRACE_DIR}/prebuilt/${PREBUILT_LIB_DIR}/libritrace_skel.so DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/ship/)
            target_link_libraries(${PROJECT_NAME}_skel ${ITRACE_DSP_PREBUILT_LIB})
        elseif(EXISTS "${ITRACE_DIR_PREBUILT_FOR_MOST_RECENT_ARCHITECTURE_PRESENT}/libritrace_skel.so")
            set(ITRACE_DSP_PREBUILT_LIB ${CMAKE_CURRENT_BINARY_DIR}/ship/libritrace_skel.so)
            file(COPY ${ITRACE_DIR_PREBUILT_FOR_MOST_RECENT_ARCHITECTURE_PRESENT}/libritrace_skel.so DESTINATION ${CMAKE_CURRENT_BINARY_DIR}/ship/)
            target_link_libraries(${PROJECT_NAME}_skel ${ITRACE_DSP_PREBUILT_LIB})
        else()
            message(FATAL_ERROR "No prebuilt binaries were found at ${ITRACE_DIR}")
        endif()
    endif()

    set(HEXAGON_EXEC ${PROJECT_NAME}_q)
    set(HEXAGON_EXEC_CMD_OPTIONS ${HEXAGON_EXEC_CMD_OPTIONS} "<cmd_args>")
    # set(HEXAGON_EXEC_SIM_OPTIONS ${HEXAGON_EXEC_SIM_OPTIONS} "--timing")
    # set(HEXAGON_EXEC_SIM_OPTIONS ${HEXAGON_EXEC_SIM_OPTIONS} "--packet_analyze ${CMAKE_CURRENT_BINARY_DIR}/stats.json")
    # set(HEXAGON_EXEC_SIM_OPTIONS ${HEXAGON_EXEC_SIM_OPTIONS} "--pctrace_nano ${CMAKE_CURRENT_BINARY_DIR}/pctrace.txt")
    # set(HEXAGON_EXEC_SIM_OPTIONS ${HEXAGON_EXEC_SIM_OPTIONS} "--uarchtrace ${CMAKE_CURRENT_BINARY_DIR}/uarch.txt")
    runMainOnHexagonSim(${PROJECT_NAME}_q)

    set(LLDB_EXE ${HEXAGON_TOOLCHAIN}/Tools/bin/hexagon-lldb)
    set(DEBUGGER_EXEC
        ${LLDB_EXE}
        ${RUN_MAIN_HEXAGON}
        -o "\"image search-paths add . ${CMAKE_CURRENT_BINARY_DIR}\""
        --
        -m${SIM_V_ARCH} --simulated_returnval
        --usefs ${CMAKE_CURRENT_BINARY_DIR}
        --pmu_statsfile ${CMAKE_CURRENT_BINARY_DIR}/pmu_stats.txt
        ${HEXAGON_EXEC_SIM_OPTIONS}
        --cosim_file ${CMAKE_CURRENT_BINARY_DIR}/q6ss.cfg
        --l2tcm_base 0xd800
        --rtos ${CMAKE_CURRENT_BINARY_DIR}/osam.cfg
        ${CUSTOM_RUNELF_PATH} --
         --
        lib${HEXAGON_EXEC}.so
        ${HEXAGON_EXEC_CMD_OPTIONS}
    )
    message(DEBUG "DEBUGGER_EXEC:${DEBUGGER_EXEC}")
    STRING(REPLACE ";" " " DEBUGGER_EXE "${DEBUGGER_EXEC}")
    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/debugger_cmd_line.txt "${DEBUGGER_EXE}")

endif()
