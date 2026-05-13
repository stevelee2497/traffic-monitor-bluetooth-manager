cmake_minimum_required(VERSION 3.20)
project(BluetoothMonitor LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Build a shared library (DLL on Windows)
add_library(BluetoothMonitor SHARED
    src/dllmain.cpp
    src/BluetoothManager.h
    src/BluetoothManager.cpp
    src/BluetoothDeviceItem.h
    src/BluetoothDeviceItem.cpp
    src/BluetoothPlugin.h
    src/BluetoothPlugin.cpp
)

# Include the TrafficMonitor plugin interface header
target_include_directories(BluetoothMonitor PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# Link required Windows libraries
target_link_libraries(BluetoothMonitor PRIVATE
    bthprops
    setupapi
    cfgmgr32
)

# Export TMPluginGetInstance from the DLL
# Using __declspec(dllexport) in code, but also ensure no name mangling
target_compile_definitions(BluetoothMonitor PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
)

# Set output name without "lib" prefix
set_target_properties(BluetoothMonitor PROPERTIES
    PREFIX ""
    OUTPUT_NAME "BluetoothMonitor"
)

# Generate a .def file to ensure clean exports (no C++ mangling)
# The export is already handled via __declspec(dllexport) + extern "C"
