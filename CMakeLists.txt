cmake_minimum_required(VERSION 3.16)
project(SigmaBypass)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set Windows-specific options
if(WIN32)
    set(CMAKE_WIN32_EXECUTABLE TRUE)
    add_definitions(-DUNICODE -D_UNICODE)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /std:c++17")
endif()

# No need to find Win32 system libs; link by name with MSVC

# Add executable
add_executable(SigmaBypass
    main.cpp
    password_dialog.cpp
    resource.rc
)

# Link libraries
target_link_libraries(SigmaBypass
    advapi32
    shell32
    wininet
    iphlpapi
    psapi
    crypt32
    bcrypt
    comctl32
    ws2_32
    d2d1
    dwrite
    comdlg32
    gdi32
    user32
    ole32
    oleaut32
    uuid
    shlwapi
    msimg32
)

# Set properties for Windows
if(WIN32)
    set_target_properties(SigmaBypass PROPERTIES
        WIN32_EXECUTABLE TRUE
        LINK_FLAGS "/SUBSYSTEM:WINDOWS"
    )
    target_include_directories(SigmaBypass PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
endif()

# Compiler-specific options
if(MSVC)
    target_compile_options(SigmaBypass PRIVATE /W4 /Zc:__cplusplus)
    target_compile_definitions(SigmaBypass PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Post-build: copy the built exe to output/<config>/SigmaBypass.exe (works for Debug/Release)
set(_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/output/$<IF:$<CONFIG:>,Release,$<CONFIG>>")
add_custom_command(TARGET SigmaBypass POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${_OUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:SigmaBypass>"
        "${_OUT_DIR}/SigmaBypass.exe"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/output"
    COMMAND ${CMAKE_COMMAND} -E copy
        "$<TARGET_FILE:SigmaBypass>"
        "${CMAKE_CURRENT_SOURCE_DIR}/output/SigmaBypass.exe"
)

# Always-run helper: ensures copy runs even if IDE builds ALL_BUILD first
add_custom_target(CopyLatest ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${_OUT_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:SigmaBypass>" "${_OUT_DIR}/SigmaBypass.exe"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_SOURCE_DIR}/output"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:SigmaBypass>" "${CMAKE_CURRENT_SOURCE_DIR}/output/SigmaBypass.exe"
    DEPENDS SigmaBypass
)