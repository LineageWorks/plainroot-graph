#include <plainroot/graph/graph.h>

#include "layout_internal.hpp"

#include <cmath>
#include <cstdint>

namespace {
using plainroot::graph::detail::base_geometry;
using plainroot::graph::detail::finite_value;
using plainroot::graph::detail::Geometry;
using plainroot::graph::detail::kTau;
} // namespace

extern "C" {

plainroot_graph_result_v1 plainroot_graph_polar_layout_v1(
    uint64_t layer_id, const plainroot_graph_polar_slice_v1 *slices,
    uint32_t slice_count, double center_x, double center_y, double inner_radius,
    double outer_radius, double start_angle,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count) {
  if (required_count == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = 0;
  if (layer_id == 0 || slices == nullptr || slice_count == 0 ||
      slice_count > PLAINROOT_GRAPH_MAX_POLAR_SLICES_V1 ||
      !finite_value(center_x) || !finite_value(center_y) ||
      !finite_value(inner_radius) || !finite_value(outer_radius) ||
      !finite_value(start_angle) || inner_radius < 0.0 || outer_radius <= 0.0 ||
      inner_radius >= outer_radius || (capacity != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  long double total = 0.0L;
  for (std::uint32_t i = 0; i < slice_count; ++i) {
    if (!finite_value(slices[i].value) || slices[i].value < 0.0)
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    if (slices[i].value > 0.0) {
      total += slices[i].value;
    }
  }
  if (!(total > 0.0L) || !std::isfinite(total))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  const long double start =
      std::remainder(static_cast<long double>(start_angle), kTau);
  // Count and emit from the same rounded boundaries. A positive slice may
  // be smaller than one representable angle at its position in the circle.
  const auto visit = [&](auto emit) {
    long double accumulated = 0;
    double previous = static_cast<double>(start);
    for (std::uint32_t i = 0; i < slice_count; ++i) {
      const double value = slices[i].value;
      if (value == 0) continue;
      accumulated += value;
      const double end = static_cast<double>(start + kTau * (accumulated / total));
      if (end > previous) {
        emit(i, previous, end);
        previous = end;
      }
    }
  };
  visit([&](std::uint32_t, double, double) { ++*required_count; });
  if (capacity < *required_count || geometry == nullptr)
    return PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL;
  std::uint32_t index = 0;
  visit([&](std::uint32_t i, double begin, double end) {
    Geometry shape = base_geometry(PLAINROOT_GRAPH_GEOMETRY_POLAR_SECTOR,
                                   layer_id, slices[i].datum_id);
    shape.vertex_count = 1;
    shape.points[0] = center_x;
    shape.points[1] = center_y;
    shape.radius = outer_radius;
    shape.inner_radius = inner_radius;
    shape.start_angle = begin;
    shape.end_angle = end;
    geometry[index++] = shape;
  });
  return PLAINROOT_GRAPH_RESULT_OK;
}

} // extern "C"
