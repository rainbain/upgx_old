# upGX Feature Specification
This document serves to document the list of features in upGX that must be implemented.

## Overview
upGX is low power low form factor GPU as part of a SoC.
It is designed for Flutter UI rendering and late 90s light 3D graphics.

 - ICE40UP5K FPGA
 - Fixed Function Pipeline
 - 60 MHz
 - 50 Mp/s
 - 100K Tri/s
 - 320p 16 bit framebuffer, 640p not recommended for 3D.

## Pipeline Overview
Frontend -> Rasterizer -> Fragment -> Pixel Engine

### Frontend
Roles:
 1. Loads Command Buffers
 2. Loads Vertices
 3. Vertex Formats
 4. Transforms Vertices
 5. Clips Vertices
 6. Prepares Rasterizar.

Core Features:
 - Perspective/Ortho Matrix
 - 1x 3x4 Transformation Matrix
 - 2x 2x3 UV Matrix
 - 4x Directional Lights (Diffuse or Ambient)
 - Viewporting
 - Color chanel 2 can be used as Normals.
 - Indirect Vertex Loading or Command List
 - 16 bit exponent aligned precision. Sparse Normalization 
 - Frontface, backface culling

Vertex Formats:
 - One vertex format, and buffer descriptor, changeable via command list
 - 1x POS (16 bit mantissa), 2x UV (16 bit mantissa), 2x COL (8 bit, fixed point)
 - Signed/Unsigned I32, I16, I8. F32. XY, XYZ, RGB, RGBA (use I32), RGB565, RGBA4444

Misc:
 - Vertex formats have explicit fall back values when not filled in. POS (0,0,0), UV: (0,0), COL: (0,0,0,1) NORM: (0,0,1)

Notes On Reasoning:
 - I32 allowed, as its just RGBA32 in disguise, and makes translation from languages like dart fast.
 - 2x texcoord transforms allowed for dual scrolling textures for some CSS effects.
 - Indirect Vertex Loading and Indirect Command Buffers use the same block + microcode. This takes the load off the CPU needing to repack entire command buffers when one thing changes.
 - Internal formats use the 16 bit format, in alignment with the FPGAs 8x 16 bit MUL, 32 bit accumulate blocks. Good for low power ASIC too.
 - Fallbacks allow disabling channels and not having to change entire pipeline state.

### Rasterizer
Turn pixels into baycentric coords.
 - 4bit sub pixel percision
 - BBOX Reject
 - (x + 0.5, y + 0.5) in screen space.
 - Triangles may be submitted in clockwise or counter-clockwise order.
 - Top-Left Fill Rule
 - Inside if:
  (E0 > 0 OR (E0 == 0 AND Edge0Inclusive)) AND
  (E1 > 0 OR (E1 == 0 AND Edge1Inclusive)) AND
  (E2 > 0 OR (E2 == 0 AND Edge2Inclusive))
  - Triangles with zero area (area == 0) produce no fragments.

### Fragment
Roles:
 1. Interpolate vertex attributes.
 2. Lookup Textures
 3. Up to 4 color combination passes.
 4. Emit Pixel Colors

Features:
 1. Up to 8 passes
 2. Up to 2x texture lookups
 3. Perspective correction
 4. Alpha clip (with threshold from constants register)
 5. Early Z precheck optional
 6. Optional Basic interpolated Z fog

Texture Formats:
 1. 32 byte tiled textures or simulated 4 KB tiles.
 2. IA4, IA8, I4, I8, RGB565, RGBA4444
 3. Nearest or Bilinear
 4. Good clamp, or repeat.

Notes on Reasoning:
 1. 4KB texture mode is simply an address adjustment. Used so that framebuffers can be used as textures without conversion. Also the reason for the YUV16 texture format.

### Pixel Engine
Roles:
 1. Put Fragments Into Framebuffer
 2. Depth Test
 3. Alpha Blending

Features:
 1. RGB565                                  #
 2. Optional Z16 Depth Test                 #
 3. Optional Basic mix alpha combinator     #
 4. 8x 2KB tiles.                           #
 5. Dithering                               #
 6. dst = src * alpha + dst * (1-alpha)     #
 7. Z-test ops: <, <=, >, >=                #

## Misc
This section includes implementation specific background.
 1. The system has 128KB of dual embedded BRAM, of the GPU has its own port.
    It is recommend to store textures in this BRAM.
 2. The external QSPI SRAM runs at ~60 MB/s, its recommend to store framebuffers here.
 3. The GPU texture engine can directly access QSPI SRAM, but is not recommended unless for screen sized textures.