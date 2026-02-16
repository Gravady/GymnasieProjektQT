#mkdir build
#cmake -S . -B build
#cmake --build build --config Release

cmake_minimum_required(VERSION 3.15)
project(GymansieProjket)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QT_DIR "C:/Qt/6.9.2/msvc2022_64")
set(CMAKE_PREFIX_PATH ${QT_DIR})
set(Vulkan_INCLUDE_DIR "C:/VulkanSDK/1.4.335.0/include")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")
foreach(OUTPUTCONFIG ${CMAKE_CONFIGURATION_TYPES})
    string(TOUPPER ${OUTPUTCONFIG} OUTPUTCONFIG)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${OUTPUTCONFIG} "${CMAKE_SOURCE_DIR}/bin")
endforeach()

include(FetchContent)
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz)
FetchContent_MakeAvailable(json)

find_package(Qt6 REQUIRED COMPONENTS Charts Core Gui Widgets Xml Concurrent)
find_package(Threads REQUIRED)

file(GLOB_RECURSE SRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE HDR_FILES "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h" "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

list(FILTER SRC_FILES EXCLUDE REGEX "${CMAKE_CURRENT_SOURCE_DIR}/(build|out|cmake-build)/.*")
list(FILTER HDR_FILES EXCLUDE REGEX "${CMAKE_CURRENT_SOURCE_DIR}/(build|out|cmake-build)/.*")

set(QRC_FILES "${CMAKE_CURRENT_SOURCE_DIR}/Resources/resources.qrc")

add_executable(GymansieProjket 
    ${SRC_FILES} 
    ${HDR_FILES}
    ${QRC_FILES}
)

target_link_libraries(GymansieProjket PRIVATE
    Qt6::Core 
    Qt6::Gui 
    Qt6::Widgets 
    Qt6::Xml 
    Qt6::Concurrent
    Qt6::Charts
    Threads::Threads
    User32
    Winmm
    Dbghelp
    nlohmann_json::nlohmann_json
    xaudio2
    ole32
)

target_include_directories(GymansieProjket PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${Vulkan_INCLUDE_DIR}"
)

if(WIN32)
    add_custom_command(TARGET GymansieProjket POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E env "PATH=${QT_DIR}/bin" 
                "${QT_DIR}/bin/windeployqt.exe" 
                --no-compiler-runtime 
                --verbose 1
                "$<TARGET_FILE:GymansieProjket>"
        COMMENT "Deploying Qt dependencies to: ${CMAKE_SOURCE_DIR}/bin"
    )

    add_custom_command(TARGET GymansieProjket POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/audio"
                "${CMAKE_SOURCE_DIR}/bin/audio"
        COMMENT "Copying audio assets..."
    )
endif()

message("CMAKE FINISHED")