#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "scores.h"

typedef unsigned int GLenum;
typedef unsigned int GLuint;
typedef unsigned int GLbitfield;
typedef int GLint;
typedef int GLsizei;
typedef float GLfloat;

#ifdef __arm__
#define PANDORA_ABI __attribute__((pcs("aapcs")))
#else
#define PANDORA_ABI
#endif

/* The binary uses AAPCS base registers. Unprefixed calls use the native
 * hard-float ABI of Pinedra's libGL. */
#define GL_FORWARD(name, parameters, arguments) \
    extern void gl##name parameters; \
    PANDORA_ABI void sg_gl##name parameters { gl##name arguments; }

GL_FORWARD(BindTexture, (GLenum target, GLuint texture), (target, texture))
GL_FORWARD(BufferData,
           (GLenum target, ptrdiff_t size, const void *data, GLenum usage),
           (target, size, data, usage))
GL_FORWARD(BufferSubData,
           (GLenum target, ptrdiff_t offset, ptrdiff_t size, const void *data),
           (target, offset, size, data))
GL_FORWARD(Clear, (GLbitfield mask), (mask))
GL_FORWARD(ClearColor, (GLfloat r, GLfloat g, GLfloat b, GLfloat a), (r, g, b, a))
GL_FORWARD(Color4f, (GLfloat r, GLfloat g, GLfloat b, GLfloat a), (r, g, b, a))
GL_FORWARD(Finish, (void), ())
GL_FORWARD(Flush, (void), ())
GL_FORWARD(Fogf, (GLenum pname, GLfloat value), (pname, value))
GL_FORWARD(Fogfv, (GLenum pname, const GLfloat *value), (pname, value))
GL_FORWARD(GenBuffers, (GLsizei count, GLuint *buffers), (count, buffers))
GL_FORWARD(GenTextures, (GLsizei count, GLuint *textures), (count, textures))
GL_FORWARD(GetFloatv, (GLenum pname, GLfloat *value), (pname, value))
GL_FORWARD(Hint, (GLenum target, GLenum mode), (target, mode))
GL_FORWARD(Lightf, (GLenum light, GLenum pname, GLfloat value), (light, pname, value))
GL_FORWARD(Lightfv, (GLenum light, GLenum pname, const GLfloat *value), (light, pname, value))
GL_FORWARD(LineWidth, (GLfloat width), (width))
GL_FORWARD(LoadIdentity, (void), ())
GL_FORWARD(Materialf, (GLenum face, GLenum pname, GLfloat value), (face, pname, value))
GL_FORWARD(Materialfv, (GLenum face, GLenum pname, const GLfloat *value), (face, pname, value))
GL_FORWARD(MatrixMode, (GLenum mode), (mode))
GL_FORWARD(MultMatrixf, (const GLfloat *matrix), (matrix))
GL_FORWARD(NormalPointer, (GLenum type, GLsizei stride, const void *data), (type, stride, data))
GL_FORWARD(PopMatrix, (void), ())
GL_FORWARD(PushMatrix, (void), ())
GL_FORWARD(Rotatef, (GLfloat angle, GLfloat x, GLfloat y, GLfloat z), (angle, x, y, z))
GL_FORWARD(Scalef, (GLfloat x, GLfloat y, GLfloat z), (x, y, z))
GL_FORWARD(ShadeModel, (GLenum mode), (mode))
GL_FORWARD(TexImage2D,
           (GLenum target, GLint level, GLint internal_format, GLsizei width, GLsizei height,
            GLint border, GLenum format, GLenum type, const void *pixels),
           (target, level, internal_format, width, height, border, format, type, pixels))
GL_FORWARD(TexParameterf, (GLenum target, GLenum pname, GLfloat value), (target, pname, value))
GL_FORWARD(TexParameteri, (GLenum target, GLenum pname, GLint value), (target, pname, value))

extern void glBindBuffer(GLenum target, GLuint buffer);
extern void glBlendFunc(GLenum source, GLenum dest);
extern void glColorPointer(GLint size, GLenum type, GLsizei stride, const void *data);
extern void glDisable(GLenum cap);
extern void glDisableClientState(GLenum array);
extern void glDrawArrays(GLenum mode, GLint first, GLsizei count);
extern void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices);
extern void glEnable(GLenum cap);
extern unsigned char glIsEnabled(GLenum cap);
extern void glEnableClientState(GLenum array);
extern void glFrustumf(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top,
                       GLfloat near_z, GLfloat far_z);
extern void glGetBufferParameteriv(GLenum target, GLenum pname, GLint *value);
extern void *glMapBuffer(GLenum target, GLenum access);
extern void glPointParameterfv(GLenum pname, const GLfloat *value);
extern void glPointSize(GLfloat size);
extern void glGetIntegerv(GLenum pname, GLint *value);
extern void glOrthof(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top,
                     GLfloat near_z, GLfloat far_z);
extern void glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *data);
extern void glTexEnvi(GLenum target, GLenum pname, GLint value);
extern void glTranslatef(GLfloat x, GLfloat y, GLfloat z);
extern unsigned char glUnmapBuffer(GLenum target);
extern void glVertexPointer(GLint size, GLenum type, GLsizei stride, const void *data);
extern void glViewport(GLint x, GLint y, GLsizei width, GLsizei height);
extern void sg_platform_viewport(int *width, int *height);
extern void sg_draw_score_help(void);

enum {
    GL_ONE = 1,
    GL_DST_ALPHA = 0x0304,
    GL_ALPHA_BITS = 0x0d55,
    GL_TEXTURE_2D = 0x0de1,
    GL_POINTS = 0,
    GL_TRIANGLES = 4,
    GL_TRIANGLE_FAN = 6,
    GL_BLEND = 0x0be2,
    GL_UNSIGNED_BYTE = 0x1401,
    GL_UNSIGNED_SHORT = 0x1403,
    GL_FLOAT = 0x1406,
    GL_CURRENT_COLOR = 0x0b00,
    GL_MODELVIEW_MATRIX = 0x0ba6,
    GL_PROJECTION_MATRIX = 0x0ba7,
    GL_POINT_SIZE_MIN = 0x8126,
    GL_POINT_SIZE_MAX = 0x8127,
    GL_POINT_FADE_THRESHOLD_SIZE = 0x8128,
    GL_POINT_DISTANCE_ATTENUATION = 0x8129,
    GL_VERTEX_ARRAY = 0x8074,
    GL_COLOR_ARRAY = 0x8076,
    GL_TEXTURE_COORD_ARRAY = 0x8078,
    GL_POINT_SPRITE_OES = 0x8861,
    GL_COORD_REPLACE_OES = 0x8862,
    GL_BUFFER_SIZE = 0x8764,
    GL_READ_ONLY = 0x88b8,
    GL_ARRAY_BUFFER = 0x8892,
    GL_ELEMENT_ARRAY_BUFFER = 0x8893,
    GL_POINT_SIZE_ARRAY_OES = 0x8b9c,
    PANDORA_WIDTH = 800,
    PANDORA_HEIGHT = 480,
    GAME_HUD_TEXTURE_ARRAY_RETURN = 0x1ab2c,
    GAME_HUD_METER_TRANSLATE_RETURN = 0x1ac10,
    GAME_PRINT_POSITION_RETURN = 0xedf0,
    GAME_MENU_TEXTURE_DISABLE_RETURN = 0x21c18,
    MAX_SPRITES = 3840
};

struct ClientArray {
    const void *pointer;
    GLuint buffer;
    GLint size;
    GLenum type;
    GLsizei stride;
    bool enabled;
};

struct SpriteVertex {
    GLfloat position[3];
    GLfloat uv[2];
    unsigned char color[4];
};

static struct ClientArray positions = {.size = 4, .type = GL_FLOAT};
static struct ClientArray colors = {.size = 4, .type = GL_FLOAT};
static struct ClientArray tex_coords = {.size = 4, .type = GL_FLOAT};
static struct ClientArray point_sizes = {.size = 1, .type = GL_FLOAT};
static struct SpriteVertex quads[MAX_SPRITES * 4];
static uint16_t quad_indices[MAX_SPRITES * 6];
static bool indices_ready;
static GLuint array_buffer;
static GLuint element_buffer;
static bool point_sprites;
static bool replace_point_coords;
static GLfloat point_size = 1.0f;
static GLfloat point_min_size;
static GLfloat point_max_size = 800.0f;
static GLfloat point_fade_threshold = 1.0f;
static GLfloat point_attenuation[3] = {1.0f, 0.0f, 0.0f};
static GLsizei viewport_width = PANDORA_WIDTH;
static GLsizei viewport_height = PANDORA_HEIGHT;
static GLfloat viewport_scale = 1.0f;
static GLfloat projection_scale_x = 1.0f;
static GLfloat projection_scale_y = 1.0f;
static bool drawing_hud;

static void scale_bounds(GLfloat *first, GLfloat *last, GLfloat scale)
{
    const GLfloat center = (*first + *last) * 0.5f;
    const GLfloat half_span = (*last - *first) * scale * 0.5f;
    *first = center - half_span;
    *last = center + half_span;
}

PANDORA_ABI void sg_glBlendFunc(GLenum source, GLenum dest)
{
    /* The Pandora build requests an RGB565-style target with no alpha.
     * Its particle pass uses destination alpha to retain the background.
     * With PND_ALPHA_BITS=0 (run.sh), Pinedra driver 0.5.61 and later give
     * the window no alpha themselves and report GL_ALPHA_BITS 0. Older
     * drivers keep an alpha channel, so GL_DST_ALPHA becomes GL_ONE here. */
    static int window_alpha = -1;
    if (window_alpha < 0) {
        GLint bits = 8;
        glGetIntegerv(GL_ALPHA_BITS, &bits);
        window_alpha = bits > 0;
    }
    glBlendFunc(source, window_alpha && dest == GL_DST_ALPHA ? GL_ONE : dest);
}

PANDORA_ABI void sg_glFrustumf(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top,
                              GLfloat near_z, GLfloat far_z)
{
    drawing_hud = false;
    scale_bounds(&left, &right, projection_scale_x);
    scale_bounds(&bottom, &top, projection_scale_y);
    glFrustumf(left, right, bottom, top, near_z, far_z);
}

PANDORA_ABI void sg_glOrthof(GLfloat left, GLfloat right, GLfloat bottom, GLfloat top,
                            GLfloat near_z, GLfloat far_z)
{
    drawing_hud = false;
    scale_bounds(&left, &right, projection_scale_x);
    scale_bounds(&bottom, &top, projection_scale_y);
    glOrthof(left, right, bottom, top, near_z, far_z);
}

PANDORA_ABI void sg_glTranslatef(GLfloat x, GLfloat y, GLfloat z)
{
    if (drawing_hud) {
        /* The checked v2.0 executable places its HUD labels and meter in
         * fixed Pandora coordinates. Anchor those to the expanded edges. */
        const uintptr_t caller = (uintptr_t)__builtin_extract_return_addr(__builtin_return_address(0));
        const GLfloat inset = PANDORA_HEIGHT * (projection_scale_y - 1.0f) * 0.5f;
        if (caller == GAME_HUD_METER_TRANSLATE_RETURN || (caller == GAME_PRINT_POSITION_RETURN && y == 0.0f))
            y -= inset;
        else if (caller == GAME_PRINT_POSITION_RETURN && y == 445.0f)
            y += inset;
    }
    glTranslatef(x, y, z);
}

static struct ClientArray *tracked_array(GLenum token)
{
    switch (token) {
    case GL_VERTEX_ARRAY: return &positions;
    case GL_COLOR_ARRAY: return &colors;
    case GL_TEXTURE_COORD_ARRAY: return &tex_coords;
    case GL_POINT_SIZE_ARRAY_OES: return &point_sizes;
    default: return NULL;
    }
}

static void set_array(struct ClientArray *array, GLint size, GLenum type,
                      GLsizei stride, const void *pointer)
{
    array->pointer = pointer;
    array->buffer = array_buffer;
    array->size = size;
    array->type = type;
    array->stride = stride;
}

PANDORA_ABI void sg_glBindBuffer(GLenum target, GLuint buffer)
{
    if (target == GL_ARRAY_BUFFER)
        array_buffer = buffer;
    if (target == GL_ELEMENT_ARRAY_BUFFER)
        element_buffer = buffer;
    glBindBuffer(target, buffer);
}

PANDORA_ABI void sg_glColorPointer(GLint size, GLenum type, GLsizei stride, const void *data)
{
    set_array(&colors, size, type, stride, data);
    glColorPointer(size, type, stride, data);
}

PANDORA_ABI void sg_glTexCoordPointer(GLint size, GLenum type, GLsizei stride, const void *data)
{
    set_array(&tex_coords, size, type, stride, data);
    glTexCoordPointer(size, type, stride, data);
}

PANDORA_ABI void sg_glVertexPointer(GLint size, GLenum type, GLsizei stride, const void *data)
{
    set_array(&positions, size, type, stride, data);
    glVertexPointer(size, type, stride, data);
}

PANDORA_ABI void sg_glPointSizePointerOES(GLenum type, GLsizei stride, const void *data)
{
    set_array(&point_sizes, 1, type, stride, data);
}

PANDORA_ABI void sg_glEnableClientState(GLenum token)
{
    if (token == GL_TEXTURE_COORD_ARRAY &&
        (uintptr_t)__builtin_extract_return_addr(__builtin_return_address(0)) == GAME_HUD_TEXTURE_ARRAY_RETURN)
        drawing_hud = true;
    struct ClientArray *array = tracked_array(token);
    if (array)
        array->enabled = true;
    if (token != GL_POINT_SIZE_ARRAY_OES)
        glEnableClientState(token);
}

PANDORA_ABI void sg_glDisableClientState(GLenum token)
{
    struct ClientArray *array = tracked_array(token);
    if (array)
        array->enabled = false;
    if (token != GL_POINT_SIZE_ARRAY_OES)
        glDisableClientState(token);
}

PANDORA_ABI void sg_glEnable(GLenum cap)
{
    if (cap == GL_POINT_SPRITE_OES)
        point_sprites = true;
    else
        glEnable(cap);
}

PANDORA_ABI void sg_glDisable(GLenum cap)
{
    if (cap == GL_TEXTURE_2D &&
        (uintptr_t)__builtin_extract_return_addr(__builtin_return_address(0)) == GAME_MENU_TEXTURE_DISABLE_RETURN)
        sg_draw_score_help();
    if (cap == GL_POINT_SPRITE_OES)
        point_sprites = false;
    else
        glDisable(cap);
}

/* Solid marks in the same 800x480 coordinates as the original menu font.
 * Its text pass has a texture and UVs enabled and uses additive blending. */
static void menu_shape(const GLfloat *vertices, int count, float x, float y)
{
    int blend = glIsEnabled(GL_BLEND);
    if (blend)
        glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glPushMatrix();
    glLoadIdentity();
    glTranslatef(x, y, -1.0f);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glVertexPointer(2, GL_FLOAT, 0, vertices);
    glDrawArrays(GL_TRIANGLE_FAN, 0, count);
    glBindBuffer(GL_ARRAY_BUFFER, positions.buffer);
    glVertexPointer(positions.size, positions.type, positions.stride, positions.pointer);
    glBindBuffer(GL_ARRAY_BUFFER, array_buffer);
    glPopMatrix();
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnable(GL_TEXTURE_2D);
    if (blend)
        glEnable(GL_BLEND);
}

void sg_score_pointer(float center_x, float top)
{
    static const GLfloat triangle[] = {-8, 0, 0, 9, 8, 0};
    menu_shape(triangle, 3, center_x, top);
}

void sg_button_disc(float center_x, float center_y)
{
    static const GLfloat disc[] = {
        17,0,  16,-6.5f,  12,-12,   6.5f,-16,  0,-17, -6.5f,-16, -12,-12, -16,-6.5f,
       -17,0, -16, 6.5f, -12, 12,  -6.5f, 16,  0, 17,  6.5f, 16,  12, 12,  16, 6.5f
    };
    glColor4f(0.19f, 0.24f, 0.31f, 1.0f);
    menu_shape(disc, 16, center_x, center_y);
}

PANDORA_ABI void sg_glTexEnvi(GLenum target, GLenum pname, GLint value)
{
    if (target == GL_POINT_SPRITE_OES && pname == GL_COORD_REPLACE_OES)
        replace_point_coords = value != 0;
    else
        glTexEnvi(target, pname, value);
}

PANDORA_ABI void sg_glPointSize(GLfloat size)
{
    if (size > 0.0f)
        point_size = size;
    glPointSize(size);
}

PANDORA_ABI void sg_glPointParameterfv(GLenum pname, const GLfloat *value)
{
    switch (pname) {
    case GL_POINT_SIZE_MIN: point_min_size = *value; break;
    case GL_POINT_SIZE_MAX: point_max_size = *value; break;
    case GL_POINT_FADE_THRESHOLD_SIZE: point_fade_threshold = *value; break;
    case GL_POINT_DISTANCE_ATTENUATION:
        memcpy(point_attenuation, value, sizeof(point_attenuation));
        break;
    }
    glPointParameterfv(pname, value);
}

PANDORA_ABI void sg_glViewport(GLint x, GLint y, GLsizei width, GLsizei height)
{
    int drawable_width, drawable_height;
    sg_platform_viewport(&drawable_width, &drawable_height);
    const GLfloat x_scale = (GLfloat)drawable_width / PANDORA_WIDTH;
    const GLfloat y_scale = (GLfloat)drawable_height / PANDORA_HEIGHT;
    viewport_scale = fminf(x_scale, y_scale);
    projection_scale_x = x_scale / viewport_scale;
    projection_scale_y = y_scale / viewport_scale;
    viewport_width = (GLsizei)lroundf(width * x_scale);
    viewport_height = (GLsizei)lroundf(height * y_scale);
    glViewport((GLint)lroundf(x * x_scale), (GLint)lroundf(y * y_scale),
               viewport_width, viewport_height);
}

static const unsigned char *array_item(const struct ClientArray *array, GLint i,
                                        size_t packed_size)
{
    size_t stride = array->stride ? (size_t)array->stride : packed_size;
    return (const unsigned char *)array->pointer + (size_t)i * stride;
}

static void transform(GLfloat out[4], const GLfloat matrix[16], const GLfloat in[4])
{
    for (int i = 0; i < 4; ++i)
        out[i] = matrix[i] * in[0] + matrix[4 + i] * in[1] +
                 matrix[8 + i] * in[2] + matrix[12 + i] * in[3];
}

static void restore_sprite_arrays(void)
{
    glBindBuffer(GL_ARRAY_BUFFER, positions.buffer);
    glVertexPointer(positions.size, positions.type, positions.stride, positions.pointer);
    glBindBuffer(GL_ARRAY_BUFFER, colors.buffer);
    glColorPointer(colors.size, colors.type, colors.stride, colors.pointer);
    if (!colors.enabled)
        glDisableClientState(GL_COLOR_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, tex_coords.buffer);
    glTexCoordPointer(tex_coords.size, tex_coords.type, tex_coords.stride, tex_coords.pointer);
    if (!tex_coords.enabled)
        glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glBindBuffer(GL_ARRAY_BUFFER, array_buffer);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, element_buffer);
}

static const char *draw_sprites(GLint first, GLsizei count)
{
    if (first < 0 || count < 0 || count > MAX_SPRITES || first > INT_MAX - count)
        return "draw range";
    if (viewport_width <= 0 || viewport_height <= 0)
        return "viewport size";
    if (!positions.enabled || positions.size != 3 || positions.type != GL_FLOAT ||
        (!positions.pointer && !positions.buffer))
        return "position array";
    if (colors.enabled && (colors.size != 4 || colors.type != GL_UNSIGNED_BYTE ||
        !colors.pointer || colors.buffer))
        return "color array";
    if (point_sizes.enabled &&
        (!point_sizes.pointer || point_sizes.buffer || point_sizes.type != GL_FLOAT))
        return "point size array";

    GLfloat model[16] = {0};
    GLfloat projection[16] = {0};
    glGetFloatv(GL_MODELVIEW_MATRIX, model);
    glGetFloatv(GL_PROJECTION_MATRIX, projection);
    if (projection[0] == 0.0f || projection[5] == 0.0f)
        return "projection matrix";

    /* Convert camera-right and camera-up displacements back to object space
     * so that the game's modelview, fog and lighting still apply. */
    GLfloat right[3] = {
        model[5] * model[10] - model[9] * model[6],
        model[9] * model[2] - model[1] * model[10],
        model[1] * model[6] - model[5] * model[2]
    };
    GLfloat up[3] = {
        model[6] * model[8] - model[10] * model[4],
        model[10] * model[0] - model[2] * model[8],
        model[2] * model[4] - model[6] * model[0]
    };
    GLfloat determinant = model[0] * right[0] + model[4] * right[1] + model[8] * right[2];
    if (fabsf(determinant) <= 1.0e-8f)
        return "modelview matrix";
    GLfloat horizontal = 1.0f / (determinant * projection[0] * viewport_width);
    GLfloat vertical = 1.0f / (determinant * projection[5] * viewport_height);
    const GLfloat corner[4][2] = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};
    unsigned char uniform_color[4];
    if (!colors.enabled) {
        GLfloat rgba[4] = {1.0f, 1.0f, 1.0f, 1.0f};
        glGetFloatv(GL_CURRENT_COLOR, rgba);
        for (int i = 0; i < 4; ++i)
            uniform_color[i] = (unsigned char)lroundf(255.0f * fmaxf(0.0f, fminf(1.0f, rgba[i])));
    }

    const size_t packed_position_size = 3 * sizeof(GLfloat);
    struct ClientArray source_positions = positions;
    if (positions.buffer && count) {
        /* The scrolling background stars use a position VBO. Pinedra
         * keeps a CPU-visible copy for its fixed-function transforms. */
        GLint buffer_size = 0;
        uintptr_t offset = (uintptr_t)positions.pointer;
        size_t stride = positions.stride ? (size_t)positions.stride : packed_position_size;
        glBindBuffer(GL_ARRAY_BUFFER, positions.buffer);
        glGetBufferParameteriv(GL_ARRAY_BUFFER, GL_BUFFER_SIZE, &buffer_size);
        if (buffer_size <= 0 || offset > (uintptr_t)buffer_size ||
            (size_t)buffer_size - offset < packed_position_size ||
            (size_t)(first + count - 1) > ((size_t)buffer_size - offset - packed_position_size) / stride) {
            glBindBuffer(GL_ARRAY_BUFFER, array_buffer);
            return "position buffer range";
        }
        const unsigned char *data = glMapBuffer(GL_ARRAY_BUFFER, GL_READ_ONLY);
        if (!data) {
            glBindBuffer(GL_ARRAY_BUFFER, array_buffer);
            return "position buffer mapping";
        }
        source_positions.pointer = data + offset;
    }

    GLsizei used = 0;
    for (GLint i = first; i < first + count; ++i) {
        GLfloat pos[4], eye[4], clip[4];
        memcpy(pos, array_item(&source_positions, i, packed_position_size), packed_position_size);
        pos[3] = 1.0f;
        transform(eye, model, pos);
        transform(clip, projection, eye);
        if (clip[3] <= 0.0f || fabsf(clip[0]) > clip[3] ||
            fabsf(clip[1]) > clip[3] || fabsf(clip[2]) > clip[3])
            continue;

        GLfloat size = point_size;
        if (point_sizes.enabled)
            memcpy(&size, array_item(&point_sizes, i, sizeof(GLfloat)), sizeof(GLfloat));
        if (!(size > 0.0f))
            continue;
        GLfloat distance_squared = eye[0] * eye[0] + eye[1] * eye[1] + eye[2] * eye[2];
        GLfloat attenuation = point_attenuation[0] + point_attenuation[2] * distance_squared;
        if (point_attenuation[1] != 0.0f)
            attenuation += point_attenuation[1] * sqrtf(distance_squared);
        size = attenuation > 0.0f ? size / sqrtf(attenuation) : point_max_size;
        size = fminf(point_max_size, fmaxf(point_min_size, size));
        const unsigned char *color = colors.enabled ? array_item(&colors, i, 4) : uniform_color;
        unsigned char alpha = color[3];
        if (size < point_fade_threshold) {
            GLfloat factor = size / point_fade_threshold;
            alpha = (unsigned char)lroundf(alpha * factor * factor);
            size = point_fade_threshold;
        }

        GLfloat half_width = size * viewport_scale * clip[3] * horizontal;
        GLfloat half_height = size * viewport_scale * clip[3] * vertical;
        for (int v = 0; v < 4; ++v) {
            struct SpriteVertex *vertex = &quads[used++];
            GLfloat dx = corner[v][0] ? half_width : -half_width;
            GLfloat dy = corner[v][1] ? -half_height : half_height;
            for (int axis = 0; axis < 3; ++axis)
                vertex->position[axis] = pos[axis] + dx * right[axis] + dy * up[axis];
            memcpy(vertex->uv, corner[v], sizeof(vertex->uv));
            memcpy(vertex->color, color, sizeof(vertex->color));
            vertex->color[3] = alpha;
        }
    }

    if (positions.buffer && count) {
        glUnmapBuffer(GL_ARRAY_BUFFER);
        glBindBuffer(GL_ARRAY_BUFFER, array_buffer);
    }
    if (used) {
        if (!indices_ready) {
            const uint16_t winding[6] = {0, 1, 2, 0, 2, 3};
            for (int quad = 0; quad < MAX_SPRITES; ++quad) {
                for (int i = 0; i < 6; ++i)
                    quad_indices[quad * 6 + i] = (uint16_t)(quad * 4 + winding[i]);
            }
            indices_ready = true;
        }
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        glVertexPointer(3, GL_FLOAT, sizeof(quads[0]), quads[0].position);
        glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(quads[0]), quads[0].color);
        glTexCoordPointer(2, GL_FLOAT, sizeof(quads[0]), quads[0].uv);
        glEnableClientState(GL_COLOR_ARRAY);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glDrawElements(GL_TRIANGLES, used / 4 * 6, GL_UNSIGNED_SHORT, quad_indices);
        restore_sprite_arrays();
    }
    return NULL;
}

PANDORA_ABI void sg_glDrawArrays(GLenum mode, GLint first, GLsizei count)
{
    if (mode == GL_POINTS && point_sprites && replace_point_coords) {
        const char *reason = draw_sprites(first, count);
        if (!reason)
            return;
        static bool reported;
        if (!reported) {
            fprintf(stderr, "Super Geometry Dust: unsupported point sprite %s (first %d, count %d)"
                            ", drawing plain points\n", reason, first, count);
            reported = true;
        }
    }
    glDrawArrays(mode, first, count);
}
