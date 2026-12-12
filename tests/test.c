#include "msdfgen-c.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdlib.h>

static void check_close(double actual, double expected, double tolerance) {
    assert(isfinite(actual));
    assert(fabs(actual - expected) < tolerance);
}

static void check_glyph(msdfgen_c_font *font, msdfgen_c_shape *shape,
                        unsigned codepoint, double advance_expected,
                        const double expected_bounds[4],
                        const double expected_pixels[4][4],
                        const double expected_stroke[4][4]) {
    const msdfgen_c_transform transform = {24, 24, 0.15, 0.15, 0.2};
    const int channels[] = {1, 1, 3, 4};
    msdfgen_c_bounds bounds;
    float pixels[32*32*4];
    double advance;
    int type, channel;

    assert(msdfgen_c_font_load_glyph(font, codepoint, shape, &advance) == MSDFGEN_C_OK);
    check_close(advance, advance_expected, 0.00001);
    assert(msdfgen_c_shape_get_bounds(shape, &bounds) == MSDFGEN_C_OK);
    check_close(bounds.left, expected_bounds[0], 0.00001);
    check_close(bounds.bottom, expected_bounds[1], 0.00001);
    check_close(bounds.right, expected_bounds[2], 0.00001);
    check_close(bounds.top, expected_bounds[3], 0.00001);
    assert(msdfgen_c_shape_normalize(shape) == MSDFGEN_C_OK);
    assert(msdfgen_c_shape_color_edges(shape, 3.0, 0) == MSDFGEN_C_OK);
    for (type = MSDFGEN_C_SDF; type <= MSDFGEN_C_MTSDF; ++type) {
        assert(msdfgen_c_generate(shape, (msdfgen_c_field_type) type, 32, 32,
                                  &transform, pixels, 32*32*4) == MSDFGEN_C_OK);
        for (channel = 0; channel < channels[type]; ++channel) {
            check_close(pixels[(10*32+12)*channels[type]+channel], expected_pixels[type][channel], 0.0001);
            check_close(pixels[(7*32+6)*channels[type]+channel], expected_stroke[type][channel], 0.0001);
        }
    }
}

static void check_atlas(msdfgen_c_font *font) {
    const uint32_t codepoints[] = {'A', 'g', ' ', 'O'};
    msdfgen_c_codepoint_metadata metadata[4], query[4];
    msdfgen_c_shape *shape = NULL;
    size_t size, capacity, i, j;
    int side, query_side, type;
    float *image, *glyph;
    for (type = MSDFGEN_C_SDF; type <= MSDFGEN_C_MTSDF; ++type) {
        int channels = type == MSDFGEN_C_MSDF ? 3 : type == MSDFGEN_C_MTSDF ? 4 : 1;
        assert(msdfgen_c_generate_atlas(font, codepoints, 4, (msdfgen_c_field_type) type,
            32, 4, 2, query, NULL, &size, &query_side) == MSDFGEN_C_OK);
        assert(size == (size_t) query_side*query_side*channels);
        image = (float *) malloc(size*sizeof(float));
        assert(image);
        capacity = size-1;
        assert(msdfgen_c_generate_atlas(font, codepoints, 4, (msdfgen_c_field_type) type,
            32, 4, 2, metadata, image, &capacity, &side) == MSDFGEN_C_BUFFER_TOO_SMALL);
        assert(capacity == size && side == query_side);
        assert(msdfgen_c_generate_atlas(font, codepoints, 4, (msdfgen_c_field_type) type,
            32, 4, 2, metadata, image, &capacity, &side) == MSDFGEN_C_OK);
        for (i = 0; i < 4; ++i) {
            msdfgen_c_codepoint_metadata *m = &metadata[i];
            assert(m->codepoint == codepoints[i]);
            assert(m->atlas_x == query[i].atlas_x && m->atlas_y == query[i].atlas_y);
            assert(m->width == query[i].width && m->height == query[i].height);
            if (codepoints[i] == ' ') {
                assert(m->width == 0 && m->height == 0 && m->advance > 0);
                continue;
            }
            assert(m->width > 0 && m->height > 0);
            assert(m->atlas_x >= 0 && m->atlas_y >= 0);
            assert(m->atlas_x+m->width <= side && m->atlas_y+m->height <= side);
            check_close(m->plane_bounds.right-m->plane_bounds.left, m->width/32.0, 0.000001);
            check_close(m->plane_bounds.top-m->plane_bounds.bottom, m->height/32.0, 0.000001);
            for (j = 0; j < i; ++j) {
                msdfgen_c_codepoint_metadata *n = &metadata[j];
                if (!n->width) continue;
                assert(m->atlas_x+m->width+2 <= n->atlas_x || n->atlas_x+n->width+2 <= m->atlas_x ||
                    m->atlas_y+m->height+2 <= n->atlas_y || n->atlas_y+n->height+2 <= m->atlas_y);
            }
        }
        assert(msdfgen_c_shape_create(&shape) == MSDFGEN_C_OK);
        assert(msdfgen_c_font_load_glyph(font, 'A', shape, NULL) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_normalize(shape) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_color_edges(shape, 3.0, 0) == MSDFGEN_C_OK);
        {
            msdfgen_c_codepoint_metadata *m = &metadata[0];
            msdfgen_c_transform t = {32, 32, -m->plane_bounds.left, -m->plane_bounds.bottom, 0.125};
            size_t glyph_size = (size_t) m->width*m->height*channels;
            glyph = (float *) malloc(glyph_size*sizeof(float));
            assert(glyph);
            assert(msdfgen_c_generate(shape, (msdfgen_c_field_type) type, m->width, m->height,
                &t, glyph, glyph_size) == MSDFGEN_C_OK);
            for (i = 0; i < (size_t) m->height; ++i)
                for (j = 0; j < (size_t) m->width*channels; ++j)
                    check_close(image[((size_t) (m->atlas_y+i)*side+m->atlas_x)*channels+j],
                        glyph[((size_t) m->height-1-i)*m->width*channels+j], 0.000001);
            free(glyph);
        }
        msdfgen_c_shape_destroy(shape);
        free(image);
    }
    assert(msdfgen_c_generate_atlas(font, codepoints, 4, MSDFGEN_C_MSDF, 0, 4, 2,
        NULL, NULL, &size, &side) == MSDFGEN_C_INVALID_ARGUMENT);
    assert(msdfgen_c_generate_atlas(font, codepoints, 4, MSDFGEN_C_MSDF, 32, 0, 2,
        NULL, NULL, &size, &side) == MSDFGEN_C_INVALID_ARGUMENT);
    assert(msdfgen_c_generate_atlas(font, NULL, 0, MSDFGEN_C_MSDF, 32, 4, 2,
        NULL, NULL, &size, &side) == MSDFGEN_C_OK);
    assert(side == 1 && size == 3);
}

int main(int argc, char **argv) {
    msdfgen_c_shape *shape = NULL;
    msdfgen_c_font *font = NULL;
    msdfgen_c_point a = {0, 0}, b = {1, 0}, c = {1, 1}, d = {0, 1};
    msdfgen_c_transform transform = {24, 24, 0.15, 0.15, 0.2};
    msdfgen_c_bounds bounds;
    float pixels[32*32*4];
    size_t contour;
    int type, i;

    for (i = 0; i < 10; ++i) {
        assert(msdfgen_c_shape_create(&shape) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_validate(shape) == MSDFGEN_C_INVALID_SHAPE);
        assert(msdfgen_c_shape_add_contour(shape, &contour) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_add_line(shape, contour, a, b) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_add_quadratic(shape, contour, b, b, c) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_add_cubic(shape, contour, c, c, d, d) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_add_line(shape, contour, d, a) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_validate(shape) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_get_bounds(shape, &bounds) == MSDFGEN_C_OK);
        assert(bounds.left == 0 && bounds.right == 1);
        assert(msdfgen_c_shape_normalize(shape) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_color_edges(shape, 3.0, 0) == MSDFGEN_C_OK);
        assert(msdfgen_c_generate(shape, MSDFGEN_C_MSDF, 32, 32, &transform, pixels, 1) == MSDFGEN_C_BUFFER_TOO_SMALL);
        for (type = MSDFGEN_C_SDF; type <= MSDFGEN_C_MTSDF; ++type) {
            assert(msdfgen_c_generate(shape, (msdfgen_c_field_type) type, 32, 32, &transform, pixels, 32*32*4) == MSDFGEN_C_OK);
            assert(isfinite(pixels[0]));
        }
        msdfgen_c_shape_destroy(shape);
    }
    assert(msdfgen_c_font_open("nonexistent-font.ttf", &font) == MSDFGEN_C_FONT_ERROR);
    {
        const double a_bounds[4] = {0.01, -0.01, 0.658, 0.7};
        const double o_bounds[4] = {0.05, -0.012, 0.711, 0.712};
        const double a_pixels[4][4] = {
            {0.4125}, {0.4125}, {0.107088, 0.4125, 0.4125},
            {0.107088, 0.4125, 0.4125, 0.4125}
        };
        const double o_pixels[4][4] = {
            {-0.544112}, {-0.544112}, {-0.544112, -0.544112, 1.995673},
            {-0.544112, -0.544112, 1.995673, -0.544112}
        };
        const double a_stroke[4][4] = {
            {0.673676}, {0.673676}, {0.754893, 0.673676, 0.673676},
            {0.754893, 0.673676, 0.673676, 0.673676}
        };
        const double o_stroke[4][4] = {
            {0.627363}, {0.627363}, {0.627363, 0.852152, 0.627363},
            {0.627363, 0.852152, 0.627363, 0.627363}
        };
        assert(argc == 2);
        assert(msdfgen_c_font_open(argv[1], &font) == MSDFGEN_C_OK);
        assert(msdfgen_c_shape_create(&shape) == MSDFGEN_C_OK);
        check_glyph(font, shape, 'A', 0.668, a_bounds, a_pixels, a_stroke);
        check_glyph(font, shape, 'O', 0.761, o_bounds, o_pixels, o_stroke);
        check_atlas(font);
        msdfgen_c_shape_destroy(shape);
        msdfgen_c_font_destroy(font);
    }
    return 0;
}
