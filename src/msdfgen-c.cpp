#include "msdfgen-c.h"
#include <msdfgen.h>
#include <msdfgen-ext.h>
#include <cmath>
#include <climits>
#include <new>
#include <utility>

struct msdfgen_c_shape {
    msdfgen::Shape value;
};

struct msdfgen_c_font {
    msdfgen::FreetypeHandle *library;
    msdfgen::FontHandle *font;
    msdfgen_c_font() : library(NULL), font(NULL) {}
    ~msdfgen_c_font() {
        if (font) msdfgen::destroyFont(font);
        if (library) msdfgen::deinitializeFreetype(library);
    }
};

static bool finite_point(msdfgen_c_point p) {
    return std::isfinite(p.x) && std::isfinite(p.y);
}

static msdfgen::Point2 point(msdfgen_c_point p) {
    return msdfgen::Point2(p.x, p.y);
}

#define CATCH_ERRORS catch (const std::bad_alloc &) { return MSDFGEN_C_OUT_OF_MEMORY; } catch (...) { return MSDFGEN_C_ERROR; }

extern "C" {

msdfgen_c_status msdfgen_c_shape_create(msdfgen_c_shape **out) {
    if (!out) return MSDFGEN_C_INVALID_ARGUMENT;
    *out = NULL;
    try { *out = new msdfgen_c_shape; return MSDFGEN_C_OK; } CATCH_ERRORS
}

void msdfgen_c_shape_destroy(msdfgen_c_shape *shape) { delete shape; }

msdfgen_c_status msdfgen_c_shape_add_contour(msdfgen_c_shape *shape, size_t *index) {
    if (!shape || !index) return MSDFGEN_C_INVALID_ARGUMENT;
    try {
        *index = shape->value.contours.size();
        shape->value.addContour();
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_add_line(msdfgen_c_shape *shape, size_t c, msdfgen_c_point p0, msdfgen_c_point p1) {
    if (!shape || c >= shape->value.contours.size() || !finite_point(p0) || !finite_point(p1)) return MSDFGEN_C_INVALID_ARGUMENT;
    try { shape->value.contours[c].addEdge(msdfgen::EdgeHolder(point(p0), point(p1))); return MSDFGEN_C_OK; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_add_quadratic(msdfgen_c_shape *shape, size_t c, msdfgen_c_point p0, msdfgen_c_point p1, msdfgen_c_point p2) {
    if (!shape || c >= shape->value.contours.size() || !finite_point(p0) || !finite_point(p1) || !finite_point(p2)) return MSDFGEN_C_INVALID_ARGUMENT;
    try { shape->value.contours[c].addEdge(msdfgen::EdgeHolder(point(p0), point(p1), point(p2))); return MSDFGEN_C_OK; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_add_cubic(msdfgen_c_shape *shape, size_t c, msdfgen_c_point p0, msdfgen_c_point p1, msdfgen_c_point p2, msdfgen_c_point p3) {
    if (!shape || c >= shape->value.contours.size() || !finite_point(p0) || !finite_point(p1) || !finite_point(p2) || !finite_point(p3)) return MSDFGEN_C_INVALID_ARGUMENT;
    try { shape->value.contours[c].addEdge(msdfgen::EdgeHolder(point(p0), point(p1), point(p2), point(p3))); return MSDFGEN_C_OK; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_validate(const msdfgen_c_shape *shape) {
    if (!shape) return MSDFGEN_C_INVALID_ARGUMENT;
    try { return shape->value.edgeCount() && shape->value.validate() ? MSDFGEN_C_OK : MSDFGEN_C_INVALID_SHAPE; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_normalize(msdfgen_c_shape *shape) {
    msdfgen_c_status status = msdfgen_c_shape_validate(shape);
    if (status != MSDFGEN_C_OK) return status;
    try { shape->value.normalize(); return MSDFGEN_C_OK; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_color_edges(msdfgen_c_shape *shape, double angle, uint64_t seed) {
    if (!std::isfinite(angle) || angle <= 0) return MSDFGEN_C_INVALID_ARGUMENT;
    msdfgen_c_status status = msdfgen_c_shape_validate(shape);
    if (status != MSDFGEN_C_OK) return status;
    try { msdfgen::edgeColoringSimple(shape->value, angle, seed); return MSDFGEN_C_OK; } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_shape_get_bounds(const msdfgen_c_shape *shape, msdfgen_c_bounds *out) {
    if (!out) return MSDFGEN_C_INVALID_ARGUMENT;
    msdfgen_c_status status = msdfgen_c_shape_validate(shape);
    if (status != MSDFGEN_C_OK) return status;
    try {
        msdfgen::Shape::Bounds b = shape->value.getBounds();
        out->left = b.l; out->bottom = b.b; out->right = b.r; out->top = b.t;
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_font_open(const char *path, msdfgen_c_font **out) {
    if (!path || !out) return MSDFGEN_C_INVALID_ARGUMENT;
    *out = NULL;
    try {
        msdfgen_c_font *font = new msdfgen_c_font;
        try {
            font->library = msdfgen::initializeFreetype();
            if (font->library) font->font = msdfgen::loadFont(font->library, path);
        } catch (...) { delete font; throw; }
        if (!font->font) { delete font; return MSDFGEN_C_FONT_ERROR; }
        *out = font;
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}

void msdfgen_c_font_destroy(msdfgen_c_font *font) { delete font; }

msdfgen_c_status msdfgen_c_font_load_glyph(msdfgen_c_font *font, uint32_t codepoint, msdfgen_c_shape *shape, double *advance) {
    if (!font || !shape || codepoint > 0x10ffff || (codepoint >= 0xd800 && codepoint <= 0xdfff)) return MSDFGEN_C_INVALID_ARGUMENT;
    try {
        msdfgen::Shape value;
        double glyph_advance = 0;
        if (!msdfgen::loadGlyph(value, font->font, static_cast<msdfgen::unicode_t>(codepoint), msdfgen::FONT_SCALING_EM_NORMALIZED, &glyph_advance)) return MSDFGEN_C_FONT_ERROR;
        shape->value = std::move(value);
        if (advance) *advance = glyph_advance;
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}

msdfgen_c_status msdfgen_c_generate(const msdfgen_c_shape *shape, msdfgen_c_field_type type, int width, int height, const msdfgen_c_transform *t, float *pixels, size_t capacity) {
    if (!t || !pixels || width <= 0 || height <= 0 || type < MSDFGEN_C_SDF || type > MSDFGEN_C_MTSDF ||
        !std::isfinite(t->scale_x) || !std::isfinite(t->scale_y) || t->scale_x <= 0 || t->scale_y <= 0 ||
        !std::isfinite(t->translate_x) || !std::isfinite(t->translate_y) || !std::isfinite(t->range) || t->range <= 0)
        return MSDFGEN_C_INVALID_ARGUMENT;
    int channels = type == MSDFGEN_C_MSDF ? 3 : type == MSDFGEN_C_MTSDF ? 4 : 1;
    if (width > INT_MAX / channels || static_cast<size_t>(width) > SIZE_MAX / static_cast<size_t>(height) / channels) return MSDFGEN_C_INVALID_ARGUMENT;
    if (capacity < static_cast<size_t>(width)*height*channels) return MSDFGEN_C_BUFFER_TOO_SMALL;
    msdfgen_c_status status = msdfgen_c_shape_validate(shape);
    if (status != MSDFGEN_C_OK) return status;
    try {
        msdfgen::Projection projection(msdfgen::Vector2(t->scale_x, t->scale_y), msdfgen::Vector2(t->translate_x, t->translate_y));
        msdfgen::SDFTransformation transform(projection, msdfgen::Range(t->range));
        switch (type) {
        case MSDFGEN_C_SDF: msdfgen::generateSDF(msdfgen::BitmapSection<float, 1>(pixels, width, height), shape->value, transform); break;
        case MSDFGEN_C_PSDF: msdfgen::generatePSDF(msdfgen::BitmapSection<float, 1>(pixels, width, height), shape->value, transform); break;
        case MSDFGEN_C_MSDF: msdfgen::generateMSDF(msdfgen::BitmapSection<float, 3>(pixels, width, height), shape->value, transform); break;
        case MSDFGEN_C_MTSDF: msdfgen::generateMTSDF(msdfgen::BitmapSection<float, 4>(pixels, width, height), shape->value, transform); break;
        }
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}
}
