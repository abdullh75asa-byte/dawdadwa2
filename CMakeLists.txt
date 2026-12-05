cmake_minimum_required(VERSION 3.21)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
project(AryaExternal CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN _WIN32_WINNT=0x0601)

function(find_one out name)
  file(GLOB_RECURSE hits "${CMAKE_SOURCE_DIR}/${name}")
  list(FILTER hits EXCLUDE REGEX "/(vcpkg|build|third_party|\\.vs)/")
  list(LENGTH hits n)
  if(n EQUAL 0)
    message(FATAL_ERROR "MISSING SOURCE FILE: ${name}")
  endif()
  list(GET hits 0 first)
  get_filename_component(dir "${first}" DIRECTORY)
  set(${out} "${first}" PARENT_SCOPE)
  set(${out}_DIR "${dir}" PARENT_SCOPE)
  message(STATUS "found ${name} -> ${first}")
endfunction()

find_one(DLLMAIN  "dllmain.cpp")
find_one(OVERLAY  "overlay.cpp")
find_one(LUAF     "lua.cpp")
find_one(MENUF    "menu.cpp")
find_one(AUTHF    "auth.cpp")
find_one(CONFIGF  "config.cpp")

file(GLOB_RECURSE INJ "${CMAKE_SOURCE_DIR}/injector/main.cpp")
if(NOT INJ)
  if(EXISTS "${CMAKE_SOURCE_DIR}/main.cpp")
    set(INJ "${CMAKE_SOURCE_DIR}/main.cpp")
  else()
    message(FATAL_ERROR "MISSING SOURCE FILE: main.cpp (injector)")
  endif()
endif()
message(STATUS "found injector -> ${INJ}")

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp")
  message(FATAL_ERROR "third_party/imgui missing - run build.bat (step 3 downloads it)")
endif()
if(NOT EXISTS "${CMAKE_SOURCE_DIR}/third_party/minhook/src/hook.c")
  message(FATAL_ERROR "third_party/minhook missing - run build.bat")
endif()

# ---------- deps ----------
set(IMGUI ${CMAKE_SOURCE_DIR}/third_party/imgui)
add_library(imgui STATIC
    ${IMGUI}/imgui.cpp ${IMGUI}/imgui_draw.cpp
    ${IMGUI}/imgui_tables.cpp ${IMGUI}/imgui_widgets.cpp
    ${IMGUI}/backends/imgui_impl_dx11.cpp
    ${IMGUI}/backends/imgui_impl_win32.cpp)
target_include_directories(imgui PUBLIC ${IMGUI} ${IMGUI}/backends)

set(MH ${CMAKE_SOURCE_DIR}/third_party/minhook)
add_library(minhook STATIC
    ${MH}/src/buffer.c ${MH}/src/hook.c
    ${MH}/src/trampoline.c ${MH}/src/hde/hde64.c)
target_include_directories(minhook PUBLIC ${MH}/include ${MH}/src)

add_library(json INTERFACE)
target_include_directories(json INTERFACE ${CMAKE_SOURCE_DIR}/third_party/json)

# ---------- targets ----------
add_library(AryaOverlay SHARED ${DLLMAIN} ${OVERLAY} ${LUAF} ${MENUF} ${AUTHF} ${CONFIGF})
target_include_directories(AryaOverlay PRIVATE
    ${CMAKE_SOURCE_DIR} ${DLLMAIN_DIR} ${OVERLAY_DIR} ${LUAF_DIR} ${MENUF_DIR} ${AUTHF_DIR} ${CONFIGF_DIR})
target_link_libraries(AryaOverlay PRIVATE imgui minhook json d3d11 dxgi winhttp shlwapi psapi)
set_target_properties(AryaOverlay PROPERTIES OUTPUT_NAME "AryaOverlay" PREFIX "")

add_executable(AryaInjector ${INJ})
target_link_libraries(AryaInjector PRIVATE psapi)ش