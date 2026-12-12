# msdfgen-c

A C99 API wrapper around [Chlumsky/msdfgen](https://github.com/Chlumsky/msdfgen) + a [msdfgen_c_generate_atlas()](#generating-a-glyph-atlas) function that simplifies atlas building. It generates signed distance fields from manually
constructed shapes or font glyphs. This project does not provide a CLI, just a C API.

<p align="center">
  <img src="radical212.png" alt="Radical 212 龍 'dragon' with msdfgen-c" width="300" height="300">
  <br>
  <sub>Radical 212 龍 'dragon' with msdfgen-c.</sub>
</p>

## Building

Requirements: CMake 3.15+, a C99 compiler, a C++11 compiler, and Git.
CMake fetches and builds msdfgen v1.13.1 and FreeType 2.13.3 from their
upstream Git repositories. No preinstalled FreeType is required.
Linux and Windows are supported; CI is configured to build and test both static
and shared libraries on each platform.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
cmake --install build --prefix /path/to/install
```

Set `BUILD_SHARED_LIBS=ON` for shared libraries. For offline builds, provide
`-DFETCHCONTENT_SOURCE_DIR_MSDFGEN=/path/to/msdfgen` and
`-DFETCHCONTENT_SOURCE_DIR_FREETYPE=/path/to/freetype` with source checkouts
matching the pinned versions.

An installed CMake consumer can use `find_package(msdfgen-c CONFIG REQUIRED)` and
link `msdfgen-c::msdfgen-c`. Static consumers also need a C++ runtime; using
CMake with C++ enabled allows CMake to select the appropriate linker.
The installation includes the upstream libraries and FreeType. For shared
builds, their shared libraries must also be available at runtime (for example,
on `PATH` on Windows).

## Usage

### Generating a glyph atlas

`msdfgen_c_generate_atlas` builds a square, in-memory atlas using the C API's
glyph loading, shape normalization, edge coloring, bounds, and generation
functions. It packs glyphs in height-sorted rows.

```c
#include <msdfgen-c.h>
#include <stdlib.h>

int make_atlas(msdfgen_c_font *font) {
    const uint32_t codepoints[] = { 'A', 'B', ' ' };
    msdfgen_c_codepoint_metadata metadata[3];
    size_t image_size;
    int image_side;
    float *image;
    msdfgen_c_status result;

    result = msdfgen_c_generate_atlas(
        font,
        codepoints,
        3,                 /* Number of codepoints */
        MSDFGEN_C_MSDF,    /* Three-channel distance field */
        32,                /* Pixels per em */
        4,                 /* Full distance range in pixels */
        2,                 /* Gap between glyphs in pixels */
        NULL,              /* Metadata is optional when querying */
        NULL,              /* Query the required image size */
        &image_size,       /* Required number of floats */
        &image_side);      /* Square image side in pixels */
    if (result != MSDFGEN_C_OK || image_size > SIZE_MAX / sizeof(float))
        return 0;
    image = malloc(image_size * sizeof(float));
    if (!image)
        return 0;
    result = msdfgen_c_generate_atlas(font, codepoints, 3, MSDFGEN_C_MSDF,
        32, 4, 2, metadata, image, &image_size, &image_side);
    if (result == MSDFGEN_C_OK) {
        /* Upload image and use metadata to render the glyphs. */
    }
    free(image);
    return result == MSDFGEN_C_OK;
}
```

Passing `NULL` for `out_image` queries the required number of floats and image
side length without generating pixels. `out_metadata` is optional for a query;
otherwise it must hold one entry per codepoint. On a generation call,
`*inout_image_size` is the capacity in floats. If it is too small, the function
returns `MSDFGEN_C_BUFFER_TOO_SMALL` and reports the required size and side.
Use the same inputs for both calls. Empty input produces a 1-by-1 zero image.
Missing glyphs and invalid codepoints return an error.

Metadata is in input order. `atlas_x` and `atlas_y` are the top-left pixel
coordinates of the rectangle, and `width` and `height` include its padding.
Divide the rectangle coordinates by `image_side` to obtain UVs.
`plane_bounds` is the padded rectangle in em units relative to the glyph origin,
with Y increasing upward; multiply it by the desired font size to position the
rendered quad. Map the rectangle's top-left UV to the quad's top-left corner.
`advance` is the horizontal cursor movement in em units. Whitespace has a
zero-sized rectangle and may have a nonzero advance.

<p align="center">
  <img src="atlas-sample.png" alt="Sample MSDF atlas of printable ASCII glyphs">
  <br>
  <sub>Sample atlas.</sub>
</p>

### Generating a single glyph

```c
#include <msdfgen-c.h>

int make_glyph(const char *path, float pixels[32*32*3]) {
    msdfgen_c_font *font = NULL;
    msdfgen_c_shape *shape = NULL;
    msdfgen_c_transform t = { 32, 32, 0.125, 0.125, 0.125 };
    msdfgen_c_status result;

    result = msdfgen_c_font_open(path, &font);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_create(&shape);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_font_load_glyph(font, 'A', shape, NULL);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_normalize(shape);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_shape_color_edges(shape, 3.0, 0);
    if (result == MSDFGEN_C_OK)
        result = msdfgen_c_generate(shape, MSDFGEN_C_MSDF, 32, 32, &t, pixels, 32*32*3);
    msdfgen_c_shape_destroy(shape);
    msdfgen_c_font_destroy(font);
    return result == MSDFGEN_C_OK;
}
```

Normalize shapes and color edges before generating MSDF or MTSDF. The transform
uses `pixel = scale * (shape_coordinate + translate)` and `range` is the full
distance range in shape units. Buffers contain tightly packed, interleaved
floats, with 1, 1, 3 or 4 channels for SDF, PSDF, MSDF or MTSDF respectively.
`pixel_capacity` is the number of floats, not bytes. Rows run from bottom to top,
with X increasing left to right. Values are linear, not sRGB.

## Issues

If you find any bug please submit it to the issues section clearly stating the steps to reproduce the issue.
Do not request any feature that is not related to the C API or that doesn't exist in the original project.

## Licenses

The wrapper is licensed under the MIT License; see `LICENSE`. msdfgen,
FreeType, and the ABeeZee test font retain their own licenses; see
`THIRD_PARTY_NOTICES.md`. License notices for the installed libraries are
installed under `share/licenses/msdfgen-c`.
