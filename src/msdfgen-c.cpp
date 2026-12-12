#include "msdfgen-c.h"
#include <msdfgen.h>
#include <msdfgen-ext.h>
#include <cmath>
#include <climits>
#include <new>
#include <utility>
#include <algorithm>
#include <vector>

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

struct atlas_entry {
    msdfgen_c_shape shape;
    msdfgen_c_codepoint_metadata metadata;
};

static bool pack_atlas(std::vector<atlas_entry> &entries, const std::vector<size_t> &order, int side, int gap) {
    int x = 0, y = 0, row_height = 0;
    for (size_t i = 0; i < order.size(); ++i) {
        msdfgen_c_codepoint_metadata &m = entries[order[i]].metadata;
        if (m.width > side || m.height > side) return false;
        if (x && static_cast<long long>(x)+gap+m.width > side) {
            if (static_cast<long long>(y)+row_height+gap > side) return false;
            y += row_height+gap;
            x = 0;
            row_height = 0;
        }
        if (static_cast<long long>(y)+m.height > side) return false;
        if (x) x += gap;
        m.atlas_x = x;
        m.atlas_y = y;
        x += m.width;
        row_height = std::max(row_height, m.height);
    }
    return true;
}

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

msdfgen_c_status msdfgen_c_generate_atlas(msdfgen_c_font *font, const uint32_t *codepoints, size_t count,
    msdfgen_c_field_type type, double pixels_per_em, double pixel_range, int gap,
    msdfgen_c_codepoint_metadata *out_metadata, float *out_image, size_t *inout_image_size, int *out_image_side) {
    if (!font || (!codepoints && count) || !inout_image_size || !out_image_side ||
        (out_image && count && !out_metadata) || type < MSDFGEN_C_SDF || type > MSDFGEN_C_MTSDF ||
        !std::isfinite(pixels_per_em) || pixels_per_em <= 0 ||
        !std::isfinite(pixel_range) || pixel_range <= 0 || gap < 0 ||
        !std::isfinite(pixel_range/pixels_per_em) || pixel_range/pixels_per_em <= 0)
        return MSDFGEN_C_INVALID_ARGUMENT;
    try {
        std::vector<atlas_entry> entries(count);
        std::vector<size_t> order;
        double padding = std::ceil(pixel_range/2.0);
        int minimum = 1;
        for (size_t i = 0; i < count; ++i) {
            atlas_entry &entry = entries[i];
            msdfgen_c_codepoint_metadata &m = entry.metadata;
            m = msdfgen_c_codepoint_metadata();
            m.codepoint = codepoints[i];
            msdfgen_c_status status = msdfgen_c_font_load_glyph(font, m.codepoint, &entry.shape, &m.advance);
            if (status != MSDFGEN_C_OK) return status;
            if (!entry.shape.value.edgeCount()) continue;
            status = msdfgen_c_shape_normalize(&entry.shape);
            if (status != MSDFGEN_C_OK) return status;
            status = msdfgen_c_shape_color_edges(&entry.shape, 3.0, 0);
            if (status != MSDFGEN_C_OK) return status;
            msdfgen_c_bounds bounds;
            status = msdfgen_c_shape_get_bounds(&entry.shape, &bounds);
            if (status != MSDFGEN_C_OK) return status;
            double width = std::ceil((bounds.right-bounds.left)*pixels_per_em+2*padding);
            double height = std::ceil((bounds.top-bounds.bottom)*pixels_per_em+2*padding);
            if (!std::isfinite(width) || !std::isfinite(height) || width < 1 || height < 1 ||
                width > INT_MAX || height > INT_MAX) return MSDFGEN_C_INVALID_ARGUMENT;
            m.width = static_cast<int>(width);
            m.height = static_cast<int>(height);
            m.plane_bounds.left = bounds.left-padding/pixels_per_em;
            m.plane_bounds.bottom = bounds.bottom-padding/pixels_per_em;
            m.plane_bounds.right = m.plane_bounds.left+width/pixels_per_em;
            m.plane_bounds.top = m.plane_bounds.bottom+height/pixels_per_em;
            if (!std::isfinite(m.plane_bounds.left) || !std::isfinite(m.plane_bounds.bottom) ||
                !std::isfinite(m.plane_bounds.right) || !std::isfinite(m.plane_bounds.top))
                return MSDFGEN_C_INVALID_ARGUMENT;
            minimum = std::max(minimum, std::max(m.width, m.height));
            order.push_back(i);
        }
        std::stable_sort(order.begin(), order.end(), [&entries](size_t a, size_t b) {
            return entries[a].metadata.height > entries[b].metadata.height;
        });
        int high = minimum;
        while (!pack_atlas(entries, order, high, gap)) {
            if (high == INT_MAX) return MSDFGEN_C_INVALID_ARGUMENT;
            high = high > INT_MAX/2 ? INT_MAX : high*2;
        }
        int low = minimum;
        while (low < high) {
            int mid = low+(high-low)/2;
            if (pack_atlas(entries, order, mid, gap)) high = mid;
            else low = mid+1;
        }
        pack_atlas(entries, order, low, gap);
        int channels = type == MSDFGEN_C_MSDF ? 3 : type == MSDFGEN_C_MTSDF ? 4 : 1;
        if (low > INT_MAX/channels || static_cast<size_t>(low) > SIZE_MAX/static_cast<size_t>(low)/channels)
            return MSDFGEN_C_INVALID_ARGUMENT;
        size_t required = static_cast<size_t>(low)*low*channels;
        if (required > SIZE_MAX/sizeof(float)) return MSDFGEN_C_INVALID_ARGUMENT;
        size_t capacity = out_image ? *inout_image_size : 0;
        *inout_image_size = required;
        *out_image_side = low;
        if (out_image && capacity < required) return MSDFGEN_C_BUFFER_TOO_SMALL;
        if (out_image) {
            std::fill(out_image, out_image+required, 0.f);
            for (size_t i = 0; i < order.size(); ++i) {
                atlas_entry &entry = entries[order[i]];
                const msdfgen_c_codepoint_metadata &m = entry.metadata;
                size_t row_size = static_cast<size_t>(m.width)*channels;
                std::vector<float> pixels(row_size*m.height);
                msdfgen_c_transform transform = {pixels_per_em, pixels_per_em,
                    -m.plane_bounds.left, -m.plane_bounds.bottom, pixel_range/pixels_per_em};
                msdfgen_c_status status = msdfgen_c_generate(&entry.shape, type, m.width, m.height,
                    &transform, pixels.data(), pixels.size());
                if (status != MSDFGEN_C_OK) return status;
                for (int y = 0; y < m.height; ++y)
                    std::copy(pixels.data()+static_cast<size_t>(m.height-1-y)*row_size,
                        pixels.data()+static_cast<size_t>(m.height-y)*row_size,
                        out_image+(static_cast<size_t>(m.atlas_y+y)*low+m.atlas_x)*channels);
            }
        }
        if (out_metadata)
            for (size_t i = 0; i < count; ++i) out_metadata[i] = entries[i].metadata;
        return MSDFGEN_C_OK;
    } CATCH_ERRORS
}
}
