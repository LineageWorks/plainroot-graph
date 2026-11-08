#include <plainroot/graph/graph.h>

#include "layout_internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace {
using plainroot::graph::detail::finite_value;
using plainroot::graph::detail::Geometry;
using plainroot::graph::detail::kTau;

long double point_segment_distance(long double px, long double py,
                                   long double ax, long double ay,
                                   long double bx, long double by) noexcept {
  const long double dx = bx - ax;
  const long double dy = by - ay;
  const long double length_squared = dx * dx + dy * dy;
  if (length_squared == 0.0L)
    return std::hypotl(px - ax, py - ay);
  const long double t = std::clamp(
      ((px - ax) * dx + (py - ay) * dy) / length_squared, 0.0L, 1.0L);
  return std::hypotl(px - (ax + t * dx), py - (ay + t * dy));
}

bool point_in_polygon(long double x, long double y,
                      const Geometry &shape) noexcept {
  bool inside = false;
  for (std::uint32_t i = 0, j = shape.vertex_count - 1; i < shape.vertex_count;
       j = i++) {
    const long double xi = shape.points[i * 2];
    const long double yi = shape.points[i * 2 + 1];
    const long double xj = shape.points[j * 2];
    const long double yj = shape.points[j * 2 + 1];
    if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi)
      inside = !inside;
  }
  return inside;
}

long double polygon_distance(long double x, long double y,
                             const Geometry &shape) noexcept {
  if (point_in_polygon(x, y, shape))
    return 0.0L;
  long double distance = std::numeric_limits<long double>::infinity();
  for (std::uint32_t i = 0; i < shape.vertex_count; ++i) {
    const std::uint32_t next = (i + 1) % shape.vertex_count;
    distance =
        std::min(distance, point_segment_distance(x, y, shape.points[i * 2],
                                                  shape.points[i * 2 + 1],
                                                  shape.points[next * 2],
                                                  shape.points[next * 2 + 1]));
  }
  return distance;
}

long double sector_distance(long double x, long double y,
                            const Geometry &shape) noexcept {
  const long double cx = shape.points[0];
  const long double cy = shape.points[1];
  const long double dx = x - cx;
  const long double dy = y - cy;
  const long double radius = std::hypotl(dx, dy);
  const long double tau = kTau;
  const long double start = shape.start_angle;
  const long double sweep = shape.end_angle - shape.start_angle;
  long double angle = std::atan2(dy, dx);
  long double delta = std::fmod(angle - start, tau);
  if (delta < 0.0L)
    delta += tau;
  if (radius >= shape.inner_radius && radius <= shape.radius && delta <= sweep)
    return 0.0L;

  const auto arc_distance = [&](long double arc_radius) {
    long double clamped_delta = std::clamp(delta, 0.0L, sweep);
    // A point just before the start may be closer to the end ray if the arc
    // spans almost a full turn. For the normal bounded slice sweeps, this is
    // the direct angular projection.
    const long double projected_angle = start + clamped_delta;
    const long double arc_x = cx + arc_radius * std::cos(projected_angle);
    const long double arc_y = cy + arc_radius * std::sin(projected_angle);
    return std::hypotl(x - arc_x, y - arc_y);
  };
  long double result = arc_distance(shape.radius);
  if (shape.inner_radius > 0.0)
    result = std::min(result, arc_distance(shape.inner_radius));
  const long double start_x = cx + shape.inner_radius * std::cos(start);
  const long double start_y = cy + shape.inner_radius * std::sin(start);
  const long double start_outer_x = cx + shape.radius * std::cos(start);
  const long double start_outer_y = cy + shape.radius * std::sin(start);
  result =
      std::min(result, point_segment_distance(x, y, start_x, start_y,
                                              start_outer_x, start_outer_y));
  const long double end = shape.end_angle;
  const long double end_x = cx + shape.inner_radius * std::cos(end);
  const long double end_y = cy + shape.inner_radius * std::sin(end);
  const long double end_outer_x = cx + shape.radius * std::cos(end);
  const long double end_outer_y = cy + shape.radius * std::sin(end);
  result = std::min(result, point_segment_distance(x, y, end_x, end_y,
                                                   end_outer_x, end_outer_y));
  return result;
}

bool valid_geometry(const Geometry &shape) noexcept {
  if (shape.struct_size < sizeof(shape))
    return false;
  switch (shape.type) {
  case PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT:
  case PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE:
  case PLAINROOT_GRAPH_GEOMETRY_GRID_LINE:
    return shape.vertex_count == 2 && finite_value(shape.points[0]) &&
           finite_value(shape.points[1]) && finite_value(shape.points[2]) &&
           finite_value(shape.points[3]);
  case PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE:
    if (shape.vertex_count != 3)
      return false;
    break;
  case PLAINROOT_GRAPH_GEOMETRY_AREA_QUAD:
    if (shape.vertex_count != 4)
      return false;
    break;
  case PLAINROOT_GRAPH_GEOMETRY_SCATTER_POINT:
    return shape.vertex_count == 1 && finite_value(shape.points[0]) &&
           finite_value(shape.points[1]) && finite_value(shape.radius) &&
           shape.radius > 0.0;
  case PLAINROOT_GRAPH_GEOMETRY_BAR_RECT:
    return shape.vertex_count == 2 && finite_value(shape.points[0]) &&
           finite_value(shape.points[1]) && finite_value(shape.points[2]) &&
           finite_value(shape.points[3]) &&
           shape.points[0] <= shape.points[2] &&
           shape.points[1] <= shape.points[3];
  case PLAINROOT_GRAPH_GEOMETRY_POLAR_SECTOR:
    return shape.vertex_count == 1 && finite_value(shape.points[0]) &&
           finite_value(shape.points[1]) && finite_value(shape.radius) &&
           finite_value(shape.inner_radius) && shape.radius > 0.0 &&
           shape.inner_radius >= 0.0 && shape.inner_radius < shape.radius &&
           finite_value(shape.start_angle) && finite_value(shape.end_angle) &&
           shape.end_angle > shape.start_angle &&
           shape.end_angle - shape.start_angle <=
               static_cast<double>(kTau + 1e-12L);
  default:
    return false;
  }
  for (std::uint32_t i = 0; i < shape.vertex_count * 2; ++i) {
    if (!finite_value(shape.points[i]))
      return false;
  }
  return true;
}

long double geometry_distance(double x, double y,
                              const Geometry &shape) noexcept {
  const long double px = x;
  const long double py = y;
  switch (shape.type) {
  case PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT:
  case PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE:
  case PLAINROOT_GRAPH_GEOMETRY_GRID_LINE:
    return point_segment_distance(px, py, shape.points[0], shape.points[1],
                                  shape.points[2], shape.points[3]);
  case PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE:
  case PLAINROOT_GRAPH_GEOMETRY_AREA_QUAD:
    return polygon_distance(px, py, shape);
  case PLAINROOT_GRAPH_GEOMETRY_SCATTER_POINT:
    return std::max(0.0L,
                    std::hypotl(px - shape.points[0], py - shape.points[1]) -
                        shape.radius);
  case PLAINROOT_GRAPH_GEOMETRY_BAR_RECT: {
    const long double dx =
        std::max({static_cast<long double>(shape.points[0]) - px, 0.0L,
                  px - static_cast<long double>(shape.points[2])});
    const long double dy =
        std::max({static_cast<long double>(shape.points[1]) - py, 0.0L,
                  py - static_cast<long double>(shape.points[3])});
    return std::hypotl(dx, dy);
  }
  case PLAINROOT_GRAPH_GEOMETRY_POLAR_SECTOR:
    return sector_distance(px, py, shape);
  default:
    return std::numeric_limits<long double>::infinity();
  }
}

} // namespace

extern "C" {

plainroot_graph_result_v1 plainroot_graph_hit_test_v1(
    const plainroot_graph_geometry_v1 *geometry, uint32_t geometry_count,
    double x, double y, double tolerance, plainroot_graph_hit_result_v1 *hit) {
  if (hit == nullptr || hit->struct_size < sizeof(*hit) || !finite_value(x) ||
      !finite_value(y) || !finite_value(tolerance) || tolerance < 0.0 ||
      geometry_count > PLAINROOT_GRAPH_MAX_GEOMETRY_V1 ||
      (geometry_count != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  bool found = false;
  long double best_distance = tolerance;
  plainroot_graph_hit_result_v1 best{};
  for (std::uint32_t reverse_index = geometry_count; reverse_index > 0;
       --reverse_index) {
    const std::uint32_t index = reverse_index - 1;
    const Geometry &shape = geometry[index];
    if (!valid_geometry(shape))
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    const long double distance = geometry_distance(x, y, shape);
    if (distance <= tolerance && (!found || distance < best_distance)) {
      found = true;
      best_distance = distance;
      best.struct_size = sizeof(best);
      best.geometry_index = index;
      best.layer_id = shape.layer_id;
      best.datum_id = shape.datum_id;
      best.next_datum_id = shape.next_datum_id;
      best.distance = static_cast<double>(distance);
    }
  }
  if (!found)
    return PLAINROOT_GRAPH_RESULT_NOT_FOUND;
  *hit = best;
  return PLAINROOT_GRAPH_RESULT_OK;
}

} // extern "C"
