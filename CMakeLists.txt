cmake_minimum_required(VERSION 3.20)

project(zvmatch_applications LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(ZVMATCH_APPLICATIONS_STATIC_LINK
       "Link the test executables statically" ON)

if(NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
  set(isa_options -menable-experimental-extensions)
endif()

file(GLOB benchmark_cases CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/workloads/*/bench/*.c")
file(GLOB workload_kernels CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/src/workloads/*/kernel.c")

set(application_kernels
    src/workloads/csv/kernel.c
    src/workloads/database-in/kernel.c
    src/workloads/http/kernel.c
    src/workloads/image-palette/kernel.c
    src/workloads/json/kernel.c
    src/workloads/network-ports/kernel.c
    src/workloads/tokenizer-ascii/kernel.c
    src/workloads/tokenizer-split/kernel.c
    src/workloads/tokenizer-unicode/kernel.c)

set_source_files_properties(
  src/run.c src/bench/bench.c ${benchmark_cases}
  PROPERTIES COMPILE_OPTIONS "-fno-vectorize;-fno-slp-vectorize")

function(add_application_runner target driver march)
  add_executable(${target} ${driver} ${ARGN})
  target_include_directories(
    ${target}
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/common")
  target_compile_options(
    ${target}
    PRIVATE
      -O2
      -march=${march}
      ${isa_options}
      -Wall
      -Wextra
      -Werror)
  target_link_options(
    ${target}
    PRIVATE
      -march=${march}
      ${isa_options})

  if(ZVMATCH_APPLICATIONS_STATIC_LINK)
    target_link_options(${target} PRIVATE -static)
  endif()
endfunction()

function(add_application_variant name march)
  add_application_runner(run-${name} src/run.c ${march} ${application_kernels})
  add_application_runner(
    bench-${name} src/bench/bench.c ${march}
    ${benchmark_cases} ${workload_kernels})
  target_include_directories(bench-${name} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/bench")
  if(ARGN)
    target_compile_definitions(run-${name} PRIVATE ${ARGN})
    target_compile_definitions(bench-${name} PRIVATE ${ARGN})
  endif()
  set(run_targets ${run_targets} run-${name} PARENT_SCOPE)
  set(bench_targets ${bench_targets} bench-${name} PARENT_SCOPE)
endfunction()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
  add_application_variant(scalar armv8-a)
  target_compile_options(run-scalar PRIVATE -fno-vectorize -fno-slp-vectorize)
  target_compile_options(bench-scalar PRIVATE -fno-vectorize -fno-slp-vectorize)
  add_application_variant(neon armv8-a ZVMATCH_NEON)
  add_application_variant(sve2 armv8.5-a+sve2 ZVMATCH_SVE2)
else()
  add_application_variant(scalar rv64gc)
  add_application_variant(rvv rv64gcv)
  add_application_variant(zvmatch rv64gcv_zvmatch0p1)
  add_application_variant(zvmatch-vx rv64gcv_zvmatch0p1 ZVMATCH_VX_ONLY)
  add_application_variant(zvmatch-vs rv64gcv_zvmatch0p1 ZVMATCH_VS_ONLY)
endif()

add_custom_target(
  run
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-qemu.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS ${bench_targets}
  USES_TERMINAL)

add_custom_target(
  instruction-count
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/count-instructions.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS ${run_targets}
  USES_TERMINAL)

add_custom_target(
  microbench
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-benchmarks.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS ${bench_targets}
  USES_TERMINAL)
