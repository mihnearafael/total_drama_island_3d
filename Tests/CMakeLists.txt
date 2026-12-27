# The test program: all the sources of the game plus the bot, which replaces the clock, the keyboard and the mouse.
# The list of sources comes from GameEngine.vcxproj, so a file that is missing there is noticed here.
# Build: cmake -S Tests -B Tests/Build && cmake --build Tests/Build      (-DSANITIZE=ON also checks the memory)
cmake_minimum_required(VERSION 3.15)
project(Bot LANGUAGES CXX)
option(SANITIZE "Check memory and undefined behaviour" OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(GAME ${CMAKE_SOURCE_DIR}/../GameEngine)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${GAME}/GameEngine.vcxproj)
file(STRINGS ${GAME}/GameEngine.vcxproj LINES REGEX "ClCompile Include=")
set(GAME_SOURCES)
foreach(LINE ${LINES})
    string(REGEX REPLACE ".*Include=\"([^\"]+)\".*" "\\1" FILE "${LINE}")
    string(REPLACE "\\" "/" FILE "${FILE}")
    list(APPEND GAME_SOURCES ${GAME}/${FILE})
endforeach()

find_package(OpenGL REQUIRED)
find_package(glfw3 3.3 REQUIRED)
find_package(GLEW REQUIRED)
find_package(Threads REQUIRED)

file(GLOB BOT_SOURCES CONFIGURE_DEPENDS bot/*.cpp)
add_executable(bot ${GAME_SOURCES} ${BOT_SOURCES})
set_target_properties(bot PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
set_source_files_properties(${GAME}/Source/main.cpp PROPERTIES COMPILE_DEFINITIONS "main=gameMain")
target_compile_definitions(bot PRIVATE IMGUI_ENABLE_TEST_ENGINE)
target_include_directories(bot PRIVATE ${GAME}/Dependencies/Include ${GAME}/Source)
target_compile_options(bot PRIVATE -g -Wall)
target_link_libraries(bot PRIVATE OpenGL::GL glfw GLEW::GLEW Threads::Threads)
foreach(NAME glfwSetWindowShouldClose glfwPollEvents glfwWaitEvents glfwGetTime glfwSwapBuffers glfwSwapInterval glfwGetCursorPos glDrawElements glClear _Z9drawScenev _ZNK6Window9isPressedEi
        _Z32ImGui_ImplOpenGL3_RenderDrawDataP10ImDrawData)
    target_link_options(bot PRIVATE -Wl,--wrap=${NAME})
endforeach()
# The program reads the shaders and the resources from its own folder
file(GLOB SHADERS CONFIGURE_DEPENDS ${GAME}/Source/Shaders/GLSL/*)
add_custom_target(resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${SHADERS} $<TARGET_FILE_DIR:bot>
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${GAME}/Resources $<TARGET_FILE_DIR:bot>/Resources)
if(SANITIZE)
    target_compile_options(bot PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -D_GLIBCXX_ASSERTIONS)
    target_link_options(bot PRIVATE -fsanitize=address,undefined)
endif()
