cmake_minimum_required(VERSION 3.16) 
project(TradeSimulatorCore LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF) 

set(CMAKE_AUTOGEN_VERBOSE 3) 

find_package(nlohmann_json 3.7.0 CONFIG REQUIRED) 
find_package(ixwebsocket CONFIG REQUIRED)        

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS 
    Core
    Gui 
    Widgets 
    Network
    Sql
    REQUIRED)

set(PROJECT_SOURCES
    src/main.cpp
    src/websocket_client.cpp
    src/order_book.cpp
    src/simulation_utils.cpp
    src/slippage_model.cpp
    src/market_impact_model.cpp
    src/mainwindow.cpp
    include/mainwindow.h
   
)

add_executable(TradeSimulatorApp ${PROJECT_SOURCES})

target_include_directories(TradeSimulatorApp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/include" 
    
    "${CMAKE_CURRENT_BINARY_DIR}"
    
    "${CMAKE_CURRENT_SOURCE_DIR}/src" 
)

target_link_libraries(TradeSimulatorApp PRIVATE
    nlohmann_json::nlohmann_json
    ixwebsocket::ixwebsocket
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network  
    Qt6::Sql
)

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_libraries(TradeSimulatorApp PRIVATE Bcrypt.lib ws2_32.lib)
endif()

if(MSVC)
    target_compile_options(TradeSimulatorApp PRIVATE /W4 /WX)
else()
    target_compile_options(TradeSimulatorApp PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

target_include_directories(TradeSimulatorApp PRIVATE 
    ${PROJECT_SOURCE_DIR}/include
)

message(STATUS "TradeSimulatorCore CMakeLists.txt: Configuration complete.")
message(STATUS "  nlohmann_json found: ${nlohmann_json_FOUND}, Version: ${nlohmann_json_VERSION}")
message(STATUS "  ixwebsocket found: ${ixwebsocket_FOUND}, Version: ${ixwebsocket_VERSION}")
message(STATUS "  Qt6 found: ${Qt6_FOUND}")