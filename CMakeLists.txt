cmake_minimum_required(VERSION 3.21)
project(HSA-UQ VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

option(HSA_UQ_BUILD_TESTS "Build the GoogleTest verification suite" ON)
option(HSA_UQ_BUILD_GUI "Build the Qt 6 desktop application" ON)
option(HSA_UQ_ENABLE_IPO "Enable interprocedural optimization in supported configurations" OFF)

include(CheckIPOSupported)
check_ipo_supported(RESULT HSA_IPO_SUPPORTED OUTPUT HSA_IPO_SUPPORT_MESSAGE)
if(HSA_UQ_ENABLE_IPO AND HSA_IPO_SUPPORTED)
    set(CMAKE_INTERPROCEDURAL_OPTIMIZATION ON)
elseif(HSA_UQ_ENABLE_IPO)
    message(WARNING "IPO requested but not supported: ${HSA_IPO_SUPPORT_MESSAGE}")
endif()

if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

set(HSA_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/include)
set(HSA_SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# Core computational engine. Domain layer has no Qt and no GUI dependency.
# ---------------------------------------------------------------------------
add_library(hsa_core STATIC
    src/domain/configuration.cpp
    src/domain/damage.cpp
    src/domain/extrapolation.cpp
    src/domain/fea.cpp
    src/domain/mesh_study.cpp
    src/domain/pipeline.cpp
    src/domain/rainflow.cpp
    src/domain/robustness.cpp
    src/domain/sn_curve.cpp
    src/domain/stress_history.cpp
    src/domain/thickness.cpp
    src/domain/verification.cpp
    src/domain/version.cpp
    src/application/assessment_service.cpp
    src/application/demo_runner.cpp
    src/application/repositories.cpp
    src/infrastructure/audit.cpp
    src/infrastructure/configuration_json.cpp
    src/infrastructure/csv_io.cpp
    src/infrastructure/fea_execution_service.cpp
    src/infrastructure/serialization.cpp
    src/infrastructure/sha256.cpp
    src/reporting/demo_report.cpp
    src/reporting/report.cpp
)
target_include_directories(hsa_core PUBLIC ${HSA_INCLUDE_DIR})
target_compile_definitions(hsa_core PUBLIC HSA_UQ_VERSION="${PROJECT_VERSION}" HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_compile_definitions(hsa_core PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
# Stricter warnings on the computational engine (domain layer, no Qt noise).
target_compile_options(hsa_core PRIVATE
    -Wshadow -Wnon-virtual-dtor -Wconversion -Wsign-conversion
)

# ---------------------------------------------------------------------------
# Command-line application
# ---------------------------------------------------------------------------
add_executable(hsa-uq-cli src/cli/main.cpp)
target_link_libraries(hsa-uq-cli PRIVATE hsa_core)
if(WIN32)
    target_compile_definitions(hsa-uq-cli PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ---------------------------------------------------------------------------
# Desktop application (Qt 6 Widgets)
# ---------------------------------------------------------------------------
if(HSA_UQ_BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Svg Test OpenGL OpenGLWidgets Concurrent)
    find_package(OpenGL REQUIRED)
    qt_standard_project_setup()

    set(HSA_GUI_SOURCES
        src/gui/main.cpp
        src/gui/main_window.cpp
        src/gui/pages.cpp
        src/gui/mesh_viewer.cpp
        src/gui/widgets.cpp
        src/gui/project_model.cpp
        src/gui/plot_widget.cpp
        src/gui/theme.cpp
        src/gui/theme/ThemeTokens.cpp
        src/gui/theme/LightTheme.cpp
        src/gui/theme/DarkTheme.cpp
        src/gui/theme/ComponentStyles.cpp
        src/gui/theme/ThemeManager.cpp
        src/gui/theme/ContrastValidator.cpp
        src/gui/theme/UiAcceptance.cpp
    )

    qt_add_executable(hsa-uq-desktop WIN32 ${HSA_GUI_SOURCES})
    qt_add_resources(hsa-uq-desktop "hsa_resources"
        PREFIX "/"
        FILES
            resources/web/plotly.min.js
            resources/web/PLOTLY_LICENSE.txt
            resources/icons/hsa-uq.svg
            resources/icons/ui/chevron-down-light.svg
            resources/icons/ui/chevron-up-light.svg
            resources/icons/ui/chevron-down-dark.svg
            resources/icons/ui/chevron-up-dark.svg
            resources/icons/ui/chevron-down-disabled.svg
            resources/icons/ui/chevron-up-disabled.svg
            resources/icons/ui/chevron-down-disabled-dark.svg
            resources/icons/ui/chevron-up-disabled-dark.svg
            resources/icons/ui/check.svg
            resources/icons/ui/radio-dot.svg
            resources/icons/ui/menu-check-light.svg
            resources/icons/ui/menu-check-dark.svg
            resources/branding/app-icon.svg
            resources/branding/symbol.svg
            resources/branding/logo.svg
            resources/branding/logo-light.svg
            resources/branding/logo-dark.svg
            resources/branding/splash.svg
            resources/translations/hsa_fr.qm
            resources/demo/demo_stress_history.csv
    )
    find_program(HSA_LRELEASE_EXECUTABLE
        NAMES lrelease lrelease-qt6
        HINTS "D:/msys/ucrt64/bin" "C:/msys64/ucrt64/bin"
    )
    if(HSA_LRELEASE_EXECUTABLE)
        add_custom_target(hsa-translations
            COMMAND ${CMAKE_COMMAND} -E make_directory
                    ${CMAKE_CURRENT_SOURCE_DIR}/resources/translations
            COMMAND ${HSA_LRELEASE_EXECUTABLE}
                    ${CMAKE_CURRENT_SOURCE_DIR}/translations/hsa_fr.ts
                    -qm ${CMAKE_CURRENT_SOURCE_DIR}/resources/translations/hsa_fr.qm
            DEPENDS translations/hsa_fr.ts
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Compiling HSA-UQ French translation"
            VERBATIM
        )
        add_dependencies(hsa-uq-desktop hsa-translations)
    endif()
    target_link_libraries(hsa-uq-desktop PRIVATE hsa_core Qt6::Widgets Qt6::Svg Qt6::OpenGLWidgets Qt6::Concurrent OpenGL::GL)
    target_include_directories(hsa-uq-desktop PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-uq-desktop PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-uq-desktop PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    install(TARGETS hsa-uq-desktop RUNTIME DESTINATION .)
endif()

# ---------------------------------------------------------------------------
# Verification tests
# ---------------------------------------------------------------------------
if(HSA_UQ_BUILD_TESTS)
    include(CTest)
    find_package(GTest REQUIRED)
    add_executable(hsa-uq-tests
        tests/unit/test_demo.cpp
        tests/unit/test_domain.cpp
        tests/unit/test_infrastructure.cpp
        tests/unit/test_verification_runner.cpp
    )
    target_link_libraries(hsa-uq-tests PRIVATE hsa_core GTest::gtest_main)
    target_include_directories(hsa-uq-tests PRIVATE ${HSA_INCLUDE_DIR})
    target_compile_definitions(hsa-uq-tests PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        HSA_UQ_TEST_OUTPUT_DIR="${CMAKE_BINARY_DIR}/test-output")
    if(WIN32)
        target_compile_definitions(hsa-uq-tests PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-uq-unit-tests COMMAND hsa-uq-tests)
    if(HSA_UQ_BUILD_GUI)
        add_test(NAME hsa-uq-ui-acceptance COMMAND hsa-uq-desktop --ui-self-test)
    endif()
endif()

install(TARGETS hsa-uq-cli RUNTIME DESTINATION bin)
install(DIRECTORY ${HSA_INCLUDE_DIR}/ DESTINATION include)
install(DIRECTORY schemas DESTINATION share/hsa-uq OPTIONAL)
install(DIRECTORY examples DESTINATION share/hsa-uq OPTIONAL)
install(DIRECTORY datasets DESTINATION share/hsa-uq OPTIONAL)
install(DIRECTORY resources DESTINATION share/hsa-uq OPTIONAL)
# QA targets (release validation campaign)
option(HSA_UQ_BUILD_QA "Build QA stress/fuzz runners" ON)
if(HSA_UQ_BUILD_QA)
    add_executable(hsa-qa-runner qa/qa_runner.cpp)
    target_link_libraries(hsa-qa-runner PRIVATE hsa_core)
    target_include_directories(hsa-qa-runner PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-qa-runner PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        HSA_UQ_BUILD_DIR="${CMAKE_BINARY_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-qa-runner PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-qa-smoke COMMAND hsa-qa-runner --smoke)
    add_test(NAME hsa-qa-full COMMAND hsa-qa-runner --full)

    # Numerical QA: combinatorial configuration testing
    add_executable(hsa-qa-combinatorial qa/numerical/combinatorial_config_test.cpp)
    target_link_libraries(hsa-qa-combinatorial PRIVATE hsa_core GTest::gtest_main)
    target_include_directories(hsa-qa-combinatorial PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-qa-combinatorial PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-qa-combinatorial PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-qa-combinatorial COMMAND hsa-qa-combinatorial)

    # Numerical QA: fault injection
    add_executable(hsa-qa-fault qa/fault_injection/fault_injection_test.cpp)
    target_link_libraries(hsa-qa-fault PRIVATE hsa_core GTest::gtest_main)
    target_include_directories(hsa-qa-fault PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-qa-fault PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-qa-fault PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-qa-fault COMMAND hsa-qa-fault)

    # Performance QA: pipeline stress across dataset sizes
    add_executable(hsa-qa-performance qa/performance/performance_stress_test.cpp)
    target_link_libraries(hsa-qa-performance PRIVATE hsa_core GTest::gtest_main)
    target_include_directories(hsa-qa-performance PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-qa-performance PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-qa-performance PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-qa-performance COMMAND hsa-qa-performance)

    # Soak QA: 1000 consecutive + extended soak
    add_executable(hsa-qa-soak qa/soak/soak_test.cpp)
    target_link_libraries(hsa-qa-soak PRIVATE hsa_core GTest::gtest_main)
    target_include_directories(hsa-qa-soak PRIVATE ${HSA_INCLUDE_DIR} ${HSA_SRC_DIR})
    target_compile_definitions(hsa-qa-soak PRIVATE
        HSA_UQ_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    if(WIN32)
        target_compile_definitions(hsa-qa-soak PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    endif()
    add_test(NAME hsa-qa-soak COMMAND hsa-qa-soak)
endif()
