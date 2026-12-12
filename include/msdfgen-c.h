#ifndef MSDFGEN_C_H
#define MSDFGEN_C_H

#include <stddef.h>
#include <stdint.h>

#if defined(_WIN32) && defined(MSDFGEN_C_BUILD_SHARED)
#define MSDFGEN_C_API __declspec(dllexport)
#elif defined(_WIN32) && defined(MSDFGEN_C_SHARED)
#define MSDFGEN_C_API __declspec(dllimport)
#else
#define MSDFGEN_C_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct msdfgen_c_shape msdfgen_c_shape;
typedef struct msdfgen_c_font msdfgen_c_font;

typedef enum msdfgen_c_status {
    MSDFGEN_C_OK = 0,
    MSDFGEN_C_INVALID_ARGUMENT,
    MSDFGEN_C_INVALID_SHAPE,
    MSDFGEN_C_BUFFER_TOO_SMALL,
    MSDFGEN_C_OUT_OF_MEMORY,
    MSDFGEN_C_FONT_ERROR,
    MSDFGEN_C_ERROR
} msdfgen_c_status;

typedef enum msdfgen_c_field_type {
    MSDFGEN_C_SDF,
    MSDFGEN_C_PSDF,
    MSDFGEN_C_MSDF,
    MSDFGEN_C_MTSDF
} msdfgen_c_field_type;

typedef struct msdfgen_c_point {
    double x, y;
} msdfgen_c_point;

typedef struct msdfgen_c_bounds {
    double left, bottom, right, top;
} msdfgen_c_bounds;

typedef struct msdfgen_c_transform {
    double scale_x, scale_y;
    double translate_x, translate_y;
    double range;
} msdfgen_c_transform;

typedef struct msdfgen_c_codepoint_metadata {
    uint32_t codepoint;
    /* Rectangle in atlas pixels, with a top-left origin. */
    int atlas_x, atlas_y, width, height;
    /* Padded glyph rectangle and horizontal advance in em units, Y up. */
    msdfgen_c_bounds plane_bounds;
    double advance;
} msdfgen_c_codepoint_metadata;

MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_create(msdfgen_c_shape **out);
MSDFGEN_C_API void msdfgen_c_shape_destroy(msdfgen_c_shape *shape);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_add_contour(msdfgen_c_shape *shape, size_t *index);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_add_line(msdfgen_c_shape *shape, size_t contour, msdfgen_c_point p0, msdfgen_c_point p1);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_add_quadratic(msdfgen_c_shape *shape, size_t contour, msdfgen_c_point p0, msdfgen_c_point p1, msdfgen_c_point p2);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_add_cubic(msdfgen_c_shape *shape, size_t contour, msdfgen_c_point p0, msdfgen_c_point p1, msdfgen_c_point p2, msdfgen_c_point p3);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_validate(const msdfgen_c_shape *shape);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_normalize(msdfgen_c_shape *shape);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_color_edges(msdfgen_c_shape *shape, double angle_radians, uint64_t seed);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_shape_get_bounds(const msdfgen_c_shape *shape, msdfgen_c_bounds *out);

MSDFGEN_C_API msdfgen_c_status msdfgen_c_font_open(const char *path, msdfgen_c_font **out);
MSDFGEN_C_API void msdfgen_c_font_destroy(msdfgen_c_font *font);
MSDFGEN_C_API msdfgen_c_status msdfgen_c_font_load_glyph(msdfgen_c_font *font, uint32_t codepoint, msdfgen_c_shape *shape, double *advance);

MSDFGEN_C_API msdfgen_c_status msdfgen_c_generate(const msdfgen_c_shape *shape,
    msdfgen_c_field_type type, int width, int height, const msdfgen_c_transform *transform,
    float *pixels, size_t pixel_capacity);

/* NULL out_image queries the float count and square side; metadata is optional.
   Otherwise inout_image_size is the float capacity and metadata is required
   for nonempty input. Atlas rows run top to bottom. */
MSDFGEN_C_API msdfgen_c_status msdfgen_c_generate_atlas(msdfgen_c_font *font,
    const uint32_t *codepoints, size_t codepoints_count, msdfgen_c_field_type type,
    double pixels_per_em, double pixel_range, int gap,
    msdfgen_c_codepoint_metadata *out_metadata, float *out_image,
    size_t *inout_image_size, int *out_image_side);

#ifdef __cplusplus
}
#endif
#endif
