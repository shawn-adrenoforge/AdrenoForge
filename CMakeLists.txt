cmake_minimum_required(VERSION 3.22)
project(AdrenoForge VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ADRENOFORGE_ENABLE_VULKAN "Enable real Vulkan 1.3/1.4 Adreno 740 hardware backend" OFF)
option(ADRENOFORGE_ENABLE_LUAU "Embed official Luau VM with ARM64 Native Codegen" OFF)
option(ADRENOFORGE_ANDROID_TARGET "Build zero-copy Android ARM64 JNI library (libadrenoforge_jni.so)" OFF)

# === 1. Official Jolt Physics v5.2.0 (ARM64 NEON / x86_64 SIMD Rigid-Body Engine, MIT) ===
set(OVERRIDE_CXX_FLAGS OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(CPP_EXCEPTIONS_ENABLED ON CACHE BOOL "" FORCE)
set(CPP_RTTI_ENABLED ON CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(USE_ASSERTS OFF CACHE BOOL "" FORCE)
set(FLOATING_POINT_EXCEPTIONS_ENABLED OFF CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(ENABLE_OBJECT_STREAM OFF CACHE BOOL "" FORCE)
set(GENERATE_DEBUG_SYMBOLS OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(USE_AVX OFF CACHE BOOL "" FORCE)
set(USE_AVX2 OFF CACHE BOOL "" FORCE)
set(USE_F16C OFF CACHE BOOL "" FORCE)
set(USE_FMADD OFF CACHE BOOL "" FORCE)
set(USE_LZCNT OFF CACHE BOOL "" FORCE)
set(USE_TZCNT OFF CACHE BOOL "" FORCE)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party/jolt/Build ${CMAKE_BINARY_DIR}/jolt_build EXCLUDE_FROM_ALL)

# === 2. Official meshoptimizer v0.22 (Vertex Cache / Overdraw / Fetch Optimization, MIT) ===
file(GLOB MESHOPT_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/third_party/meshoptimizer/src/*.cpp")
add_library(adreno_meshopt STATIC ${MESHOPT_SOURCES})
target_include_directories(adreno_meshopt PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/meshoptimizer/src")

# === 3. Official ozz-animation (ARM64 NEON SIMD Skeletal Blending & IK, MIT) ===
file(GLOB OZZ_BASE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/containers/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/encode/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/io/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/maths/*.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/base/memory/*.cc"
)
file(GLOB OZZ_RUNTIME_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/runtime/*.cc"
)
set(OZZ_OFFLINE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/raw_skeleton.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/raw_animation.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/raw_animation_utils.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/skeleton_builder.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/animation_builder.cc"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src/animation/offline/animation_optimizer.cc"
)
add_library(adreno_ozz STATIC ${OZZ_BASE_SOURCES} ${OZZ_RUNTIME_SOURCES} ${OZZ_OFFLINE_SOURCES})
target_include_directories(adreno_ozz PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/include")
target_include_directories(adreno_ozz PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/ozz-animation/src")

# === 4. Official Recast & Detour v1.6.0 (3D NavMesh Generation & Pathfinding, Zlib) ===
file(GLOB RECAST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/recastnavigation/Recast/Source/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/recastnavigation/Detour/Source/*.cpp"
)
add_library(adreno_recast STATIC ${RECAST_SOURCES})
target_include_directories(adreno_recast PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/recastnavigation/Recast/Include"
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/recastnavigation/Detour/Include"
)

set(CORE_SOURCES
    runtime/src/adreno_vk_backend.cpp
    runtime/src/juice_api.cpp
    runtime/src/cartridge.cpp
    runtime/src/live_link.cpp
    runtime/src/linux_gamepad.cpp
    runtime/src/luau_vm.cpp
    runtime/src/jolt_physics.cpp
    runtime/src/glb_loader.cpp
    runtime/src/navmesh_3d.cpp
)

if(NOT ADRENOFORGE_ANDROID_TARGET)
    list(APPEND CORE_SOURCES runtime/src/adreno_vk_hw.cpp)
endif()

add_library(adrenoforge_core STATIC ${CORE_SOURCES})

target_include_directories(adrenoforge_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/runtime/include
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/cgltf
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/entt
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/vma
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/miniaudio
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb
)

target_link_libraries(adrenoforge_core PUBLIC Jolt adreno_meshopt adreno_ozz adreno_recast)
target_compile_definitions(adrenoforge_core PUBLIC
    ADRENOFORGE_HAS_JOLT=1
    ADRENOFORGE_HAS_ENTT=1
    ADRENOFORGE_HAS_MESHOPT=1
    ADRENOFORGE_HAS_OZZ=1
    ADRENOFORGE_HAS_RECAST=1
    ADRENOFORGE_HAS_MINIAUDIO=1
    ADRENOFORGE_HAS_VMA=1
    ADRENOFORGE_HAS_STB=1
)

target_compile_options(adrenoforge_core PRIVATE
    -Wall -Wextra -Wno-missing-field-initializers
)

if(ADRENOFORGE_ENABLE_VULKAN)
    # === 5. Official Dear ImGui v1.91.8 (Live Vulkan 1.3 On-Device Debug Overlay, MIT) ===
    add_library(adreno_imgui STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_draw.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_tables.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/imgui_widgets.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_vulkan.cpp"
    )
    target_include_directories(adreno_imgui PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui"
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui/backends"
    )
    if(ADRENOFORGE_ANDROID_TARGET)
        target_link_libraries(adreno_imgui PUBLIC vulkan)
        target_link_libraries(adrenoforge_core PUBLIC adreno_imgui vulkan android log aaudio)
    else()
        find_package(Vulkan REQUIRED)
        target_link_libraries(adreno_imgui PUBLIC Vulkan::Vulkan)
        target_link_libraries(adrenoforge_core PUBLIC adreno_imgui Vulkan::Vulkan)
    endif()
    target_compile_definitions(adrenoforge_core PUBLIC ADRENOFORGE_HAS_VULKAN=1 ADRENOFORGE_HAS_IMGUI=1)
endif()

if(ADRENOFORGE_ENABLE_LUAU)
    set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
    set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(LUAU_BUILD_WEB OFF CACHE BOOL "" FORCE)
    set(LUAU_EXTERN_C OFF CACHE BOOL "" FORCE)
    add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/third_party/luau ${CMAKE_BINARY_DIR}/luau_build EXCLUDE_FROM_ALL)
    target_link_libraries(adrenoforge_core PUBLIC Luau.Compiler Luau.VM Luau.CodeGen)
    target_compile_definitions(adrenoforge_core PUBLIC ADRENOFORGE_HAS_LUAU=1)
endif()

if(ADRENOFORGE_ANDROID_TARGET)
    target_compile_definitions(adrenoforge_core PUBLIC ADRENOFORGE_ANDROID=1)
    add_library(adrenoforge_jni SHARED runtime/src/adreno_android_vk.cpp)
    target_link_libraries(adrenoforge_jni PRIVATE adrenoforge_core vulkan android log aaudio)
else()
    add_executable(adrenoforge_runtime runtime/src/main.cpp)
    target_link_libraries(adrenoforge_runtime PRIVATE adrenoforge_core)
endif()
