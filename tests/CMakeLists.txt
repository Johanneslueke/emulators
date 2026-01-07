# Test executable
add_executable(gbemu_tests
    gbz80/test_cartridge.cpp
    gbz80/test_mbc.cpp
    catch2/catch_amalgamated.cpp
)

target_link_libraries(gbemu_tests PRIVATE gbz80)

target_include_directories(gbemu_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src
)

# Compiler warnings
if(MSVC)
    target_compile_options(gbemu_tests PRIVATE /W4)
else()
    target_compile_options(gbemu_tests PRIVATE -Wall -Wextra)
endif()

# Register tests
enable_testing()
add_test(NAME CartridgeAndMBCTests COMMAND gbemu_tests)

# Installation
install(TARGETS gbemu_tests
    RUNTIME DESTINATION bin
)
