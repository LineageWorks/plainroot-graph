/**
 * @file
 * @brief Axis transforms, ticks, cartesian and polar geometry, and graph hit testing.
 *
 * Supply axis transforms, layer data, and caller-owned output buffers.
 * Geometry uses the viewport coordinates defined by the axes and can be used
 * for hit testing. The caller decides styling and converts geometry into
 * drawing commands.
 */

#ifndef PLAINROOT_GRAPH_GRAPH_H
#define PLAINROOT_GRAPH_GRAPH_H

#include <stdint.h>

#if defined _WIN32 || defined __CYGWIN__
#ifdef PLAINROOT_GRAPH_BUILD
#define PLAINROOT_GRAPH_API __declspec(dllexport)
#else
#define PLAINROOT_GRAPH_API __declspec(dllimport)
#endif
#elif defined __GNUC__
#define PLAINROOT_GRAPH_API __attribute__((visibility("default")))
#else
#define PLAINROOT_GRAPH_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define PLAINROOT_GRAPH_ABI_VERSION 1u
#define PLAINROOT_GRAPH_MAX_TICKS_V1 256u
#define PLAINROOT_GRAPH_MAX_LAYERS_V1 64u
#define PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1 65536u
#define PLAINROOT_GRAPH_MAX_TOTAL_SAMPLES_V1 131072u
#define PLAINROOT_GRAPH_MAX_GEOMETRY_V1 262144u
#define PLAINROOT_GRAPH_MAX_POLAR_SLICES_V1 4096u

typedef enum plainroot_graph_result_v1 {
  PLAINROOT_GRAPH_RESULT_OK = 0,
  PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT = 1,
  PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL = 2,
  PLAINROOT_GRAPH_RESULT_NOT_FOUND = 3,
} plainroot_graph_result_v1;

typedef enum plainroot_graph_scale_type_v1 {
  PLAINROOT_GRAPH_SCALE_LINEAR = 1,
  PLAINROOT_GRAPH_SCALE_LOG10 = 2,
} plainroot_graph_scale_type_v1;

/** Maps values from an increasing domain into a finite, non-degenerate range.
 * Reversed ranges are supported, which is useful for top-left-origin screen
 * coordinates where larger y values appear higher on screen. LOG10 requires
 * a strictly positive domain. Values outside the domain are extrapolated. */
typedef struct plainroot_graph_scale_v1 {
  uint32_t struct_size;
  uint32_t type;
  double domain_min;
  double domain_max;
  double range_min;
  double range_max;
} plainroot_graph_scale_v1;

typedef struct plainroot_graph_point_v1 {
  double x;
  double y;
} plainroot_graph_point_v1;

/** Each axis maps a data domain into the caller's logical viewport range. */
typedef struct plainroot_graph_cartesian_v1 {
  uint32_t struct_size;
  plainroot_graph_scale_v1 x;
  plainroot_graph_scale_v1 y;
} plainroot_graph_cartesian_v1;

typedef enum plainroot_graph_layer_type_v1 {
  PLAINROOT_GRAPH_LAYER_LINE = 1,
  PLAINROOT_GRAPH_LAYER_AREA = 2,
  PLAINROOT_GRAPH_LAYER_SCATTER = 3,
  PLAINROOT_GRAPH_LAYER_BAR = 4,
} plainroot_graph_layer_type_v1;

/** A sample is borrowed only for the duration of layout_cartesian_v1(). A
 * sample with valid == 0 is an explicit gap; its x/y fields are ignored and
 * break line and area continuity. Stable datum IDs are returned by hit tests.
 */
typedef struct plainroot_graph_sample_v1 {
  double x;
  double y;
  uint64_t datum_id;
  uint32_t valid;
} plainroot_graph_sample_v1;

/** A layer borrows its sample array for one layout call. AREA and BAR layers
 * fill toward baseline; BAR width is in x-domain units. SCATTER point_radius is
 * in logical viewport units. Color and accessibility presentation remain the
 * host's responsibility. AREA and BAR baselines must be positive on a LOG10
 * y scale. */
typedef struct plainroot_graph_layer_v1 {
  uint32_t struct_size;
  uint32_t type;
  uint64_t layer_id;
  const plainroot_graph_sample_v1 *samples;
  uint32_t sample_count;
  double baseline;
  double bar_width;
  double point_radius;
} plainroot_graph_layer_v1;

typedef enum plainroot_graph_geometry_type_v1 {
  PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT = 1,
  PLAINROOT_GRAPH_GEOMETRY_AREA_QUAD = 2,
  PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE = 3,
  PLAINROOT_GRAPH_GEOMETRY_SCATTER_POINT = 4,
  PLAINROOT_GRAPH_GEOMETRY_BAR_RECT = 5,
  PLAINROOT_GRAPH_GEOMETRY_POLAR_SECTOR = 6,
  PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE = 7,
  PLAINROOT_GRAPH_GEOMETRY_GRID_LINE = 8,
} plainroot_graph_geometry_type_v1;

/** Renderer-neutral output. `points` stores up to four x/y pairs. Rectangles
 * use points[0] as the minimum corner and points[1] as the maximum corner;
 * sectors use points[0] as center, radius as outer radius, and inner_radius
 * plus start/end angles in radians. Angles increase clockwise in screen space.
 */
typedef struct plainroot_graph_geometry_v1 {
  uint32_t struct_size;
  uint32_t type;
  uint32_t vertex_count;
  uint32_t reserved;
  uint64_t layer_id;
  uint64_t datum_id;
  uint64_t next_datum_id;
  double points[8];
  double radius;
  double inner_radius;
  double start_angle;
  double end_angle;
} plainroot_graph_geometry_v1;

typedef struct plainroot_graph_polar_slice_v1 {
  uint64_t datum_id;
  double value;
} plainroot_graph_polar_slice_v1;

typedef struct plainroot_graph_hit_result_v1 {
  uint32_t struct_size;
  uint32_t geometry_index;
  uint64_t layer_id;
  uint64_t datum_id;
  uint64_t next_datum_id;
  double distance;
} plainroot_graph_hit_result_v1;

PLAINROOT_GRAPH_API uint32_t plainroot_graph_abi_version(void);

PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_scale_validate_v1(const plainroot_graph_scale_v1 *scale);

PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_scale_map_v1(
    const plainroot_graph_scale_v1 *scale, double value, double *mapped_value);

PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_scale_invert_v1(
    const plainroot_graph_scale_v1 *scale, double mapped_value, double *value);

/** Pan by a fraction of the current domain span. For linear scales this is a
 * fraction of the numeric span; for log10 scales it is a fraction of the
 * logarithmic span. Positive values move the domain toward larger values. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_scale_pan_v1(
    plainroot_graph_scale_v1 *scale, double span_fraction);

/** Zoom about a data-space anchor. Factors greater than 1 zoom in; factors in
 * (0, 1) zoom out. The scale is unchanged when validation fails. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_scale_zoom_v1(
    plainroot_graph_scale_v1 *scale, double anchor, double factor);

/** Fits a scale's domain to finite values, optionally including zero for linear
 * scales. Non-finite and nonpositive log values are skipped. Padding is a
 * fraction of the observed span (log span for LOG10), in [0, 1]; a constant
 * series receives a small non-degenerate domain. The scale changes only on
 * success. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_scale_fit_values_v1(plainroot_graph_scale_v1 *scale,
                                    const double *values, uint32_t value_count,
                                    double padding_fraction,
                                    uint32_t include_zero);

/** Generates no more than max_ticks domain values. Linear axes use 1, 2, or 5
 * times a power-of-ten interval. Log10 axes use powers of ten; if none fall in
 * the domain, the domain endpoints are returned. When capacity is too small,
 * required_count is set and the output buffer remains untouched. A null buffer
 * with zero capacity can be used to query the required size. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_scale_ticks_v1(
    const plainroot_graph_scale_v1 *scale, uint32_t max_ticks, double *ticks,
    uint32_t capacity, uint32_t *required_count);

PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_cartesian_validate_v1(
    const plainroot_graph_cartesian_v1 *transform);

PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_cartesian_map_v1(const plainroot_graph_cartesian_v1 *transform,
                                 const plainroot_graph_point_v1 *data_point,
                                 plainroot_graph_point_v1 *viewport_point);

PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_cartesian_invert_v1(
    const plainroot_graph_cartesian_v1 *transform,
    const plainroot_graph_point_v1 *viewport_point,
    plainroot_graph_point_v1 *data_point);

/** Returns two axis lines. Each axis crosses zero when zero is in its domain;
 * otherwise it is placed at that axis's minimum domain boundary. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_cartesian_axes_v1(const plainroot_graph_cartesian_v1 *transform,
                                  plainroot_graph_geometry_v1 *geometry,
                                  uint32_t capacity, uint32_t *required_count);

/** Creates grid lines from host-supplied tick values. `include_x_grid` creates
 * vertical lines for x ticks and `include_y_grid` creates horizontal lines
 * for y ticks. Out-of-domain ticks are ignored. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_cartesian_grid_v1(
    const plainroot_graph_cartesian_v1 *transform, const double *x_ticks,
    uint32_t x_tick_count, const double *y_ticks, uint32_t y_tick_count,
    uint32_t include_x_grid, uint32_t include_y_grid,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count);

/** Computes line segments, area quads/triangles, scatter points, and bar
 * rectangles. Samples with invalid values or outside a logarithmic scale act
 * as gaps. All input is borrowed; no input is retained. On insufficient output
 * capacity, required_count is set and the geometry buffer is untouched. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1
plainroot_graph_cartesian_layout_v1(
    const plainroot_graph_cartesian_v1 *transform,
    const plainroot_graph_layer_v1 *layers, uint32_t layer_count,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count);

/** Lays out positive-valued slices into deterministic annular sectors. Zero
 * slices and slices narrower than the representable angular interval are omitted; negative or non-finite values are invalid. The output
 * represents a full circle beginning at start_angle. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_polar_layout_v1(
    uint64_t layer_id, const plainroot_graph_polar_slice_v1 *slices,
    uint32_t slice_count, double center_x, double center_y, double inner_radius,
    double outer_radius, double start_angle,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count);

/** Searches in reverse draw order so later overlapping geometry wins ties.
 * Lines and points use tolerance in viewport units; filled shapes hit within
 * their interior. Set hit->struct_size before the call. The result is untouched
 * when nothing is hit. */
PLAINROOT_GRAPH_API plainroot_graph_result_v1 plainroot_graph_hit_test_v1(
    const plainroot_graph_geometry_v1 *geometry, uint32_t geometry_count,
    double x, double y, double tolerance, plainroot_graph_hit_result_v1 *hit);

#ifdef __cplusplus
}
#endif

#endif
