cmake_minimum_required(VERSION 3.10)
set (CMAKE_POSITION_INDEPENDENT_CODE ON)

project(psychic-enigma LANGUAGES C CXX)

file(GLOB PROJECT_SRCS src/*)
list(FILTER PROJECT_SRCS EXCLUDE REGEX "imgui.ini")
file(GLOB IMGUI_SRCS ../imgui/*.cpp ../imgui/*.h ../imgui/backends/imgui_impl_win32.* ../imgui/backends/imgui_impl_vulkan.*)
file(GLOB IMGUI_FILE_DLG_SRCS ../ImGuiFileDialog/ImGuiFileDialog*.h ../ImGuiFileDialog/ImGuiFileDialog*.cpp)
file(GLOB IMNODES_SRCS ../imnodes/imnodes.h ../imnodes/imnodes_internal.h ../imnodes/imnodes.cpp)
file(GLOB VOLK_SRCS ../volk/volk.c)
file(GLOB GLSL_SRCS shaders/glsl/*)
file(GLOB COMMON_SRCS common/*)
file(GLOB BUILD_SRCS build_glsl.py)

source_group("ImGui" FILES ${IMGUI_SRCS})
source_group("ImGuiFileDialog" FILES ${IMGUI_FILE_DLG_SRCS})
source_group("ImNodes" FILES ${IMNODES_SRCS})
source_group("Shaders/GLSL" FILES ${GLSL_SRCS})
source_group("Common" FILES ${COMMON_SRCS})
source_group("Build" FILES ${BUILD_SRCS})

add_executable(${PROJECT_NAME} ${PROJECT_SRCS} ${IMGUI_SRCS} ${IMGUI_FILE_DLG_SRCS} ${IMNODES_SRCS} ${VOLK_SRCS} ${GLSL_SRCS} ${COMMON_SRCS} ${BUILD_SRCS})

add_compile_definitions(_HAS_EXCEPTION=0 _CRT_SECURE_NO_WARNINGS VK_NO_PROTOTYPES IMGUI_IMPL_VULKAN_USE_VOLK WIN32_LEAN_AND_MEAN NOMINMAX)

if (CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
   target_compile_options(${PROJECT_NAME} PRIVATE "/EHs-" "/EHc-" "/GR-")
   add_compile_definitions(VK_USE_PLATFORM_WIN32_KHR)
elseif (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
   target_compile_options(${PROJECT_NAME} PRIVATE "-fno-exceptions" "-fno-rtti")
endif()

set_property(TARGET ${PROJECT_NAME} PROPERTY CXX_STANDARD 23)
set_property(TARGET ${PROJECT_NAME} PROPERTY C_STANDARD 17)

target_include_directories(${PROJECT_NAME} PRIVATE  ../imgui ../imgui/backends ../imnodes ../ImGuiFileDialog ../cglm/include ../cgltf ../stb src/ ../Vulkan-Headers/build/install/include ../volk ../vma/include .)

target_precompile_headers(${PROJECT_NAME} PRIVATE "$<$<COMPILE_LANGUAGE:CXX><vector>" <Windows.h> "$<$<COMPILE_LANGUAGE:CXX><utils.hpp>")
target_link_libraries(${PROJECT_NAME} PRIVATE winmm imm32 setupapi version)
set_source_files_properties(
	volk.c 
	PROPERTIES SKIP_PRECOMPILE_HEADERS ON
)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND python ${CMAKE_SOURCE_DIR}/build_glsl.py ${CMAKE_SOURCE_DIR} $<CONFIG> $<TARGET_FILE_DIR:${PROJECT_NAME}>)