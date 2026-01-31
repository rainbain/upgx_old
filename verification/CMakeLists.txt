# Collect all source files in verification
set(VERIFICATION_SOURCES
    main.c
    utils/lodepng.c
    utils/matrix3.c
    utils/matrix4.c
    utils/matrix34.c
    utils/matrix23.c
    utils/vec3.c

    driver/upgx.c
    driver/emulator.c

    demo/demos.c
    demo/demo_util.c
    demo/d0_triangle/d0_triangle.c
    demo/d1_cubes/d1_cubes.c
    demo/d2_textures/d2_textures.c
)

# Create executable
add_executable(verification ${VERIFICATION_SOURCES})

# Include directories
target_include_directories(verification PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
)

# Link HLE library
target_link_libraries(verification PRIVATE hle)

# Set output directory to build/verification
set_target_properties(verification PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/verification
)
