cmake_minimum_required(VERSION 3.24)

project(vortex2d
    VERSION 0.1.0
    DESCRIPTION "Educational 2D incompressible Navier-Stokes solver with visualization"
    LANGUAGES C CXX)

option(VORTEX2D_BUILD_EXAMPLES "Build example programs" ON)
option(VORTEX2D_BUILD_TESTS "Build unit tests" ON)
option(VORTEX2D_BUILD_VIEWER "Build OpenGL viewer" OFF)
option(VORTEX2D_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

add_library(vortex2d_core
    src/app/SimulationApp.cpp
    src/core/BoundaryCondition.cpp
    src/core/Grid2D.cpp
    src/core/Obstacle.cpp
    src/core/ParticleSystem.cpp
    src/core/Solver.cpp
    src/core/VectorField2D.cpp
    src/numerics/Advection.cpp
    src/numerics/Derivatives.cpp
    src/numerics/Diffusion.cpp
    src/numerics/PoissonSolver.cpp
    src/numerics/PressureProjection.cpp
    src/rendering/Colormap.cpp)

target_compile_features(vortex2d_core PUBLIC cxx_std_20)
target_include_directories(vortex2d_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

if(MSVC)
    target_compile_options(vortex2d_core PRIVATE /W4)
    if(VORTEX2D_WARNINGS_AS_ERRORS)
        target_compile_options(vortex2d_core PRIVATE /WX)
    endif()
else()
    target_compile_options(vortex2d_core PRIVATE -Wall -Wextra -Wpedantic)
    if(VORTEX2D_WARNINGS_AS_ERRORS)
        target_compile_options(vortex2d_core PRIVATE -Werror)
    endif()
endif()

if(VORTEX2D_BUILD_EXAMPLES)
    function(vortex2d_add_example target source)
        add_executable(${target} ${source})
        target_link_libraries(${target} PRIVATE vortex2d_core)
        target_compile_features(${target} PRIVATE cxx_std_20)
    endfunction()

    vortex2d_add_example(vortex2d_poisson_benchmark examples/poisson_benchmark.cpp)
    vortex2d_add_example(vortex2d_flow_snapshot examples/flow_snapshot.cpp)
    vortex2d_add_example(vortex2d_scalar_field_image examples/scalar_field_image.cpp)
    vortex2d_add_example(vortex2d_lid_driven_cavity examples/lid_driven_cavity.cpp)
    vortex2d_add_example(vortex2d_cylinder_flow examples/cylinder_flow.cpp)
    vortex2d_add_example(vortex2d_airfoil_flow examples/airfoil_flow.cpp)
    vortex2d_add_example(vortex2d_smoke_interactive examples/smoke_interactive.cpp)
endif()

if(VORTEX2D_BUILD_VIEWER)
    include(FetchContent)
    find_package(OpenGL REQUIRED)
    find_package(Python COMPONENTS Interpreter REQUIRED)
    execute_process(COMMAND "${Python_EXECUTABLE}" -c "import jinja2"
        RESULT_VARIABLE jinja_status ERROR_QUIET)
    if(NOT jinja_status EQUAL 0)
        message(FATAL_ERROR "The GLAD generator requires Jinja2 for ${Python_EXECUTABLE}. "
            "Select a Python environment with Jinja2 using -DPython_EXECUTABLE=/path/to/python "
            "or build with -DVORTEX2D_BUILD_VIEWER=OFF.")
    endif()

    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glfw
        URL https://github.com/glfw/glfw/archive/refs/tags/3.4.tar.gz
        URL_HASH SHA256=c038d34200234d071fae9345bc455e4a8f2f544ab60150765d7704e08f3dac01
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(glfw)

    FetchContent_Declare(
        glad
        GIT_REPOSITORY https://github.com/Dav1dde/glad.git
        GIT_TAG 73db193f853e2ee079bf3ca8a64aa2eaf6459043) # v2.0.8
    FetchContent_MakeAvailable(glad)
    if(NOT COMMAND glad_add_library)
        set(GLAD_CMAKE_DIR "${glad_SOURCE_DIR}/cmake" CACHE STRING "" FORCE)
        set(GLAD_SOURCES_DIR "${glad_SOURCE_DIR}" CACHE STRING "" FORCE)
        include("${glad_SOURCE_DIR}/cmake/GladConfig.cmake")
    endif()
    if(NOT COMMAND glad_add_library)
        message(FATAL_ERROR "GLAD FetchContent succeeded but glad_add_library is unavailable. "
                            "Install GLAD or configure with -DVORTEX2D_BUILD_VIEWER=OFF.")
    endif()
    glad_add_library(glad_gl_core_33 REPRODUCIBLE API gl:core=3.3)

    FetchContent_Declare(
        imgui
        URL https://github.com/ocornut/imgui/archive/refs/tags/v1.90.9.tar.gz
        URL_HASH SHA256=04943919721e874ac75a2f45e6eb6c0224395034667bf508923388afda5a50bf
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
    FetchContent_MakeAvailable(imgui)
    add_library(imgui STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
    target_include_directories(imgui PUBLIC
        ${imgui_SOURCE_DIR}
        ${imgui_SOURCE_DIR}/backends)
    target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD2)
    target_link_libraries(imgui PUBLIC glfw glad_gl_core_33)

    FetchContent_Declare(
        stb
        GIT_REPOSITORY https://github.com/nothings/stb.git
        GIT_TAG 21866938dc8288aec83f31bb02e655a0d3847cd7)
    FetchContent_MakeAvailable(stb)

    add_executable(vortex2d_viewer
        examples/vortex2d_viewer.cpp
        src/app/UI.cpp
        src/rendering/ParticleRenderer.cpp
        src/rendering/Renderer.cpp
        src/rendering/ScalarFieldRenderer.cpp
        src/rendering/Shader.cpp
        src/rendering/StreamlineRenderer.cpp
        src/rendering/VectorFieldRenderer.cpp)
    target_compile_features(vortex2d_viewer PRIVATE cxx_std_20)
    target_link_libraries(vortex2d_viewer PRIVATE
        vortex2d_core
        OpenGL::GL
        imgui)
    target_include_directories(vortex2d_viewer PRIVATE ${stb_SOURCE_DIR})
    target_compile_definitions(vortex2d_viewer PRIVATE
        VORTEX2D_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/shaders")
endif()

if(VORTEX2D_BUILD_TESTS)
    include(CTest)
    include(FetchContent)

    find_package(Catch2 3 QUIET)
    if(NOT Catch2_FOUND)
        FetchContent_Declare(
            Catch2
            URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.5.4.tar.gz
            URL_HASH SHA256=b7754b711242c167d8f60b890695347f90a1ebc95949a045385114165d606dbb
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        FetchContent_MakeAvailable(Catch2)
    endif()

    add_executable(vortex2d_tests
        tests/test_boundary_conditions.cpp
        tests/test_colormap.cpp
        tests/test_derivatives.cpp
        tests/test_external_flow.cpp
        tests/test_particle_system.cpp
        tests/test_poisson.cpp
        tests/test_projection.cpp)
    target_link_libraries(vortex2d_tests PRIVATE vortex2d_core Catch2::Catch2WithMain)
    target_compile_features(vortex2d_tests PRIVATE cxx_std_20)

    add_test(NAME vortex2d_tests COMMAND vortex2d_tests)
    if(TARGET vortex2d_poisson_benchmark)
        add_test(NAME poisson_refinement COMMAND vortex2d_poisson_benchmark)
    endif()
endif()
