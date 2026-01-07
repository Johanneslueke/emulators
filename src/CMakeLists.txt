add_library(gbz80 STATIC
    gbz80/Cartridge.cpp
    gbz80/Cartridge.hpp
    gbz80/MBC.cpp
    gbz80/MBC.hpp
    gbz80/Memory.cpp
    gbz80/Memory.hpp
    gbz80/Machine.cpp
    gbz80/Machine.hpp
    gbz80/VM.cpp
    gbz80/VM.hpp
    gbz80/GBPPU.cpp
    gbz80/GBPPU.hpp
    gbz80/GBAPU.cpp
    gbz80/GBAPU.hpp
    gbz80/GBTimer.cpp
    gbz80/GBTimer.hpp
    gbz80/GBJoypad.cpp
    gbz80/GBJoypad.hpp
    gbz80/GBSerial.cpp
    gbz80/GBSerial.hpp
    gbz80/RTC.cpp
    gbz80/RTC.hpp
    gbz80/DebugServer.cpp
    gbz80/DebugServer.hpp
    gbz80/Instruction.hpp
    gbz80/InstructionFactory.cpp
    gbz80/VideoDriver.cpp
    gbz80/VideoDriver.hpp
    gbz80/InputDriver.cpp
    gbz80/InputDriver.hpp
    gbz80/NetworkManager.cpp
    gbz80/NetworkManager.hpp
    gbz80/AudioDriver.cpp
    gbz80/AudioDriver.hpp
    gbz80/instructions/ArithmeticInstructions.cpp
    gbz80/instructions/ControlFlowInstructions.cpp
    gbz80/instructions/LoadInstructions.cpp
    gbz80/instructions/CBInstructions.cpp
)

target_include_directories(gbz80 PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/gbz80
)

# Find and link libjpeg for MJPEG compression
find_package(JPEG REQUIRED)
target_link_libraries(gbz80 PUBLIC JPEG::JPEG)

# Compiler warnings
if(MSVC)
    target_compile_options(gbz80 PRIVATE /W4)
else()
    target_compile_options(gbz80 PRIVATE -Wall -Wextra)
endif()

# Main executable
add_executable(gbemu main.cpp)

target_link_libraries(gbemu PRIVATE gbz80)

if(MSVC)
    target_compile_options(gbemu PRIVATE /W4)
else()
    target_compile_options(gbemu PRIVATE -Wall -Wextra)
endif()

# Installation
install(TARGETS gbemu
    RUNTIME DESTINATION bin
)
