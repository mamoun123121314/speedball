find_package(Git REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)
set(hazel_source "${PROJECT_SOURCE_DIR}/extern/Hazel")
execute_process(COMMAND "${GIT_EXECUTABLE}" -C "${hazel_source}" rev-parse HEAD
    OUTPUT_VARIABLE hazel_revision OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE hazel_status)
if(NOT hazel_status EQUAL 0 OR NOT hazel_revision STREQUAL "1feb70572fa87fa1c4ba784a2cfeada5b4a500db")
    message(FATAL_ERROR "Checkout Hazel 1feb70572fa87fa1c4ba784a2cfeada5b4a500db at extern/Hazel")
endif()
set(hazel_src "${PROJECT_BINARY_DIR}/hazel-src")
file(COPY "${hazel_source}/Hazel/src/" DESTINATION "${hazel_src}")
set(hazel_platform "${hazel_src}/Hazel/Core/PlatformDetection.h")
file(READ "${hazel_platform}" platform_detection)
string(REPLACE "\t\t#error \"MacOS is not supported!\"\n" "" platform_detection "${platform_detection}")
string(REPLACE "\t#error \"Linux is not supported!\"\n" "" platform_detection "${platform_detection}")
file(WRITE "${hazel_platform}" "${platform_detection}")

add_library(hazel_runtime STATIC
    "${hazel_src}/Hazel/Core/Layer.cpp"
    "${hazel_src}/Hazel/Renderer/OrthographicCamera.cpp")
target_include_directories(hazel_runtime SYSTEM PUBLIC "${hazel_src}")
target_link_libraries(hazel_runtime PUBLIC glm::glm-header-only spdlog::spdlog)
