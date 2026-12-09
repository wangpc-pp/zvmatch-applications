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

set_source_files_properties(
  src/bench/bench.c ${benchmark_cases}
  PROPERTIES COMPILE_OPTIONS "-fno-vectorize;-fno-slp-vectorize")

function(add_variant name march)
  add_executable(bench-${name} src/bench/bench.c
                 ${benchmark_cases} ${workload_kernels})
  target_include_directories(
    bench-${name}
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/common"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/bench")
  target_compile_options(
    bench-${name}
    PRIVATE
      -O2
      -march=${march}
      ${isa_options}
      -Wall
      -Wextra
      -Werror)
  target_link_options(
    bench-${name}
    PRIVATE
      -march=${march}
      ${isa_options})

  if(ZVMATCH_APPLICATIONS_STATIC_LINK)
    target_link_options(bench-${name} PRIVATE -static)
  endif()
  if(ARGN)
    target_compile_definitions(bench-${name} PRIVATE ${ARGN})
  endif()
  set(bench_targets ${bench_targets} bench-${name} PARENT_SCOPE)
endfunction()

if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
  add_variant(scalar armv8-a)
  add_variant(neon armv8-a ZVMATCH_NEON)
  add_variant(sve2 armv8.5-a+sve2 ZVMATCH_SVE2)
  target_compile_options(bench-scalar PRIVATE -fno-vectorize -fno-slp-vectorize)
else()
  add_variant(scalar rv64gc)
  add_variant(rvv rv64gcv)
  add_variant(zvmatch rv64gcv_zvmatch0p1)
  add_variant(zvmatch-vx rv64gcv_zvmatch0p1 ZVMATCH_VX_ONLY)
  add_variant(zvmatch-vs rv64gcv_zvmatch0p1 ZVMATCH_VS_ONLY)
endif()

add_custom_target(
  check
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
  DEPENDS ${bench_targets}
  USES_TERMINAL)

add_custom_target(
  microbench
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-benchmarks.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS ${bench_targets}
  USES_TERMINAL)
