# Create a static library for the HLE module
add_library(hle STATIC
    fragment.c
    frontend.c
    pipeline.c
    rasterizer.c
    pixel_engine.c
    hle.c
)

# Set include directories for other projects to use
target_include_directories(hle PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
