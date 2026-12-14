message(STATUS "Configuring Trifecta Driver for Windows")

set_target_properties(DriverTrifecta PROPERTIES
    OUTPUT_NAME "DriverTrifecta"
)

# Add Windows-specific sources
target_sources(DriverTrifecta PRIVATE
    windows/FS_Trifecta_Interfaces.c
    windows/FS_Trifecta_Interfaces_Serial.c
    windows/FS_Trifecta_Interfaces_Networked.c
    # Desktop Windows has no user-space general-purpose I2C master, and its BLE is WinRT
    # behind a COM apartment rather than something callable from here. Both stubs keep the
    # symbols defined so callers get a clean "unsupported" instead of an unresolved reference.
    common/FS_Trifecta_Interfaces_Unsupported_I2C.c
    common/FS_Trifecta_Interfaces_Unsupported_BLE.c
)

# Windows-specific definitions
target_compile_definitions(DriverTrifecta PRIVATE
    PLATFORM_WINDOWS
    FS_DRIVER_EXPORTS
)

# Windows-specific libraries
target_link_libraries(DriverTrifecta PRIVATE ws2_32)

# Optional: force C++ linker if needed
if(CMAKE_CXX_COMPILER)
    set_target_properties(DriverTrifecta PROPERTIES LINKER_LANGUAGE CXX)
endif()

# Install rules (Windows)
install(TARGETS DriverTrifecta
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
    INCLUDES DESTINATION include
)
