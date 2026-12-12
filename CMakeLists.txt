cmake_minimum_required(VERSION 3.21)
project(vmar_equdif VERSION 0.5.0 LANGUAGES C)

include(CTest)
include(CMakePackageConfigHelpers)
option(VMAR_EQUDIF_BUILD_SHARED "Build shared EQUDIF library" ON)
set(VMAR_EQUDIF_SOURCES src/expression.c src/problem.c src/solver.c src/state_space.c src/ffi.c)

add_library(vmar_equdif STATIC ${VMAR_EQUDIF_SOURCES})
target_include_directories(vmar_equdif PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
set_target_properties(vmar_equdif PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES C_EXTENSIONS NO)
if(UNIX)
    target_link_libraries(vmar_equdif PUBLIC m)
endif()

if(VMAR_EQUDIF_BUILD_SHARED)
    add_library(vmar_equdif_shared SHARED ${VMAR_EQUDIF_SOURCES})
    target_include_directories(vmar_equdif_shared PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)
    set_target_properties(vmar_equdif_shared PROPERTIES
        C_STANDARD 23 C_STANDARD_REQUIRED YES C_EXTENSIONS NO
        OUTPUT_NAME vmar_equdif VERSION "${PROJECT_VERSION}" SOVERSION 0)
    if(UNIX)
        target_link_libraries(vmar_equdif_shared PUBLIC m)
    endif()
endif()

add_executable(test_equdif tests/test_equdif.c)
target_link_libraries(test_equdif PRIVATE vmar_equdif)
set_target_properties(test_equdif PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_test(NAME equdif_f2_contracts COMMAND test_equdif)

add_executable(test_ffi tests/test_ffi.c)
target_link_libraries(test_ffi PRIVATE vmar_equdif)
set_target_properties(test_ffi PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_test(NAME equdif_f3_ffi COMMAND test_ffi)

add_executable(test_applied tests/test_applied.c)
target_link_libraries(test_applied PRIVATE vmar_equdif)
set_target_properties(test_applied PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_test(NAME equdif_f4_applied COMMAND test_applied)

add_executable(test_state_space tests/test_state_space.c)
target_link_libraries(test_state_space PRIVATE vmar_equdif)
set_target_properties(test_state_space PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_test(NAME equdif_f5_state_space COMMAND test_state_space)

if(VMAR_EQUDIF_BUILD_SHARED)
    add_executable(test_equdif_shared tests/test_equdif.c)
    target_link_libraries(test_equdif_shared PRIVATE vmar_equdif_shared)
    set_target_properties(test_equdif_shared PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
    add_test(NAME equdif_f2_shared COMMAND test_equdif_shared)
    add_executable(test_ffi_shared tests/test_ffi.c)
    target_link_libraries(test_ffi_shared PRIVATE vmar_equdif_shared)
    set_target_properties(test_ffi_shared PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
    add_test(NAME equdif_f3_ffi_shared COMMAND test_ffi_shared)
    add_executable(test_applied_shared tests/test_applied.c)
    target_link_libraries(test_applied_shared PRIVATE vmar_equdif_shared)
    set_target_properties(test_applied_shared PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
    add_test(NAME equdif_f4_applied_shared COMMAND test_applied_shared)
    add_executable(test_state_space_shared tests/test_state_space.c)
    target_link_libraries(test_state_space_shared PRIVATE vmar_equdif_shared)
    set_target_properties(test_state_space_shared PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
    add_test(NAME equdif_f5_state_space_shared COMMAND test_state_space_shared)
endif()

add_executable(emit_eq_f2 tests/emit_eq_f2.c)
target_link_libraries(emit_eq_f2 PRIVATE vmar_equdif)
set_target_properties(emit_eq_f2 PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_test(NAME equdif_f2_bank COMMAND emit_eq_f2
    "${CMAKE_CURRENT_SOURCE_DIR}/cases/EQ_F1_BANCO.csv"
    "${CMAKE_CURRENT_BINARY_DIR}/eq_f2_states_c.csv"
    "${CMAKE_CURRENT_BINARY_DIR}/eq_f2_cases_c.csv")

add_executable(example_eq_f2 examples/c/01_order_n.c)
target_link_libraries(example_eq_f2 PRIVATE vmar_equdif)
set_target_properties(example_eq_f2 PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_executable(example_eq_f3_ffi examples/c/02_ffi_smoke.c)
target_link_libraries(example_eq_f3_ffi PRIVATE vmar_equdif)
set_target_properties(example_eq_f3_ffi PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_executable(example_eq_f4_applied examples/c/03_applied_oscillator.c)
target_link_libraries(example_eq_f4_applied PRIVATE vmar_equdif)
set_target_properties(example_eq_f4_applied PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_executable(example_eq_f5_state_space examples/c/04_state_space.c)
target_link_libraries(example_eq_f5_state_space PRIVATE vmar_equdif)
set_target_properties(example_eq_f5_state_space PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)
add_executable(emit_eq_f5 tests/emit_eq_f5.c)
target_link_libraries(emit_eq_f5 PRIVATE vmar_equdif)
set_target_properties(emit_eq_f5 PROPERTIES C_STANDARD 23 C_STANDARD_REQUIRED YES)

install(TARGETS vmar_equdif EXPORT vmar_equdifTargets ARCHIVE DESTINATION lib)
if(VMAR_EQUDIF_BUILD_SHARED)
    install(TARGETS vmar_equdif_shared EXPORT vmar_equdifTargets LIBRARY DESTINATION lib RUNTIME DESTINATION bin)
endif()
install(FILES include/vmar_equdif/equdif.h include/vmar_equdif/ffi.h DESTINATION include/vmar_equdif)
install(EXPORT vmar_equdifTargets FILE vmar_equdifTargets.cmake
    NAMESPACE vmar_equdif:: DESTINATION lib/cmake/vmar_equdif)
configure_package_config_file(cmake/vmar_equdifConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/vmar_equdifConfig.cmake"
    INSTALL_DESTINATION lib/cmake/vmar_equdif)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/vmar_equdifConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}" COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/vmar_equdifConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/vmar_equdifConfigVersion.cmake"
    DESTINATION lib/cmake/vmar_equdif)
