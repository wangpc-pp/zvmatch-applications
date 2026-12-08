cmake_minimum_required(VERSION 3.20)

project(zvmatch_applications LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(ZVMATCH_APPLICATIONS_STATIC_LINK
       "Link the RISC-V test executables statically" ON)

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
  target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
  target_compile_options(
    ${target}
    PRIVATE
      -O2
      -march=${march}
      -menable-experimental-extensions
      -Wall
      -Wextra
      -Werror)
  target_link_options(
    ${target}
    PRIVATE
      -march=${march}
      -menable-experimental-extensions)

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
endfunction()

add_application_variant(scalar rv64gc)
add_application_variant(rvv rv64gcv)
add_application_variant(zvmatch rv64gcv_zvmatch0p1)
add_application_variant(zvmatch-vx rv64gcv_zvmatch0p1)
add_application_variant(zvmatch-vs rv64gcv_zvmatch0p1)
target_compile_definitions(run-zvmatch-vx PRIVATE ZVMATCH_VX_ONLY)
target_compile_definitions(bench-zvmatch-vx PRIVATE ZVMATCH_VX_ONLY)
target_compile_definitions(run-zvmatch-vs PRIVATE ZVMATCH_VS_ONLY)
target_compile_definitions(bench-zvmatch-vs PRIVATE ZVMATCH_VS_ONLY)

add_custom_target(
  run
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-qemu.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS run-scalar run-rvv run-zvmatch run-zvmatch-vx run-zvmatch-vs
  USES_TERMINAL)

add_custom_target(
  instruction-count
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/count-instructions.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS run-scalar run-rvv run-zvmatch run-zvmatch-vx run-zvmatch-vs
  USES_TERMINAL)

add_custom_target(
  microbench
  COMMAND
    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/run-benchmarks.sh"
    "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS bench-scalar bench-rvv bench-zvmatch bench-zvmatch-vx bench-zvmatch-vs
  USES_TERMINAL)
