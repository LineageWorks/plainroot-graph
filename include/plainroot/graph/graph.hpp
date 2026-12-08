/**
 * @file
 * @brief C++ helpers for graph transforms, geometry, and hit testing.
 *
 * The C++ helpers build scale and layout values and return results through
 * the same renderer-neutral geometry contracts as the C API.
 */

#pragma once

#include <plainroot/graph/graph.h>

#include <cstdint>
#include <limits>
#include <span>

namespace plainroot::graph {

using Result = ::plainroot_graph_result_v1;
using Point = ::plainroot_graph_point_v1;
using Sample = ::plainroot_graph_sample_v1;
using Layer = ::plainroot_graph_layer_v1;
using Geometry = ::plainroot_graph_geometry_v1;
using PolarSlice = ::plainroot_graph_polar_slice_v1;
using HitResult = ::plainroot_graph_hit_result_v1;

enum class ScaleType : std::uint32_t {
  linear = PLAINROOT_GRAPH_SCALE_LINEAR,
  log10 = PLAINROOT_GRAPH_SCALE_LOG10,
};

struct Scale final {
  ScaleType type = ScaleType::linear;
  double domain_min = 0.0;
  double domain_max = 1.0;
  double range_min = 0.0;
  double range_max = 1.0;

  ::plainroot_graph_scale_v1 native() const noexcept {
    return {sizeof(::plainroot_graph_scale_v1),
            static_cast<std::uint32_t>(type),
            domain_min,
            domain_max,
            range_min,
            range_max};
  }

  Result validate() const noexcept {
    const auto value = native();
    return ::plainroot_graph_scale_validate_v1(&value);
  }

  Result pan(double span_fraction) noexcept {
    auto scale = native();
    const auto result = ::plainroot_graph_scale_pan_v1(&scale, span_fraction);
    if (result == PLAINROOT_GRAPH_RESULT_OK) {
      domain_min = scale.domain_min;
      domain_max = scale.domain_max;
    }
    return result;
  }

  Result zoom(double anchor, double factor) noexcept {
    auto scale = native();
    const auto result = ::plainroot_graph_scale_zoom_v1(&scale, anchor, factor);
    if (result == PLAINROOT_GRAPH_RESULT_OK) {
      domain_min = scale.domain_min;
      domain_max = scale.domain_max;
    }
    return result;
  }

  Result fit_values(std::span<const double> values, double padding_fraction,
                    bool include_zero = false) noexcept {
    if (values.size() > std::numeric_limits<std::uint32_t>::max())
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    auto scale = native();
    const auto result = ::plainroot_graph_scale_fit_values_v1(
        &scale, values.data(), static_cast<std::uint32_t>(values.size()),
        padding_fraction, include_zero ? 1U : 0U);
    if (result == PLAINROOT_GRAPH_RESULT_OK) {
      domain_min = scale.domain_min;
      domain_max = scale.domain_max;
    }
    return result;
  }

  Result map(double value, double *mapped_value) const noexcept {
    const auto scale = native();
    return ::plainroot_graph_scale_map_v1(&scale, value, mapped_value);
  }

  Result invert(double mapped_value, double *value) const noexcept {
    const auto scale = native();
    return ::plainroot_graph_scale_invert_v1(&scale, mapped_value, value);
  }

  Result ticks(std::uint32_t max_ticks, std::span<double> output,
               std::uint32_t *required_count) const noexcept {
    if (output.size() > std::numeric_limits<std::uint32_t>::max())
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    const auto scale = native();
    return ::plainroot_graph_scale_ticks_v1(
        &scale, max_ticks, output.data(),
        static_cast<std::uint32_t>(output.size()), required_count);
  }
};

struct CartesianTransform final {
  Scale x;
  Scale y;

  ::plainroot_graph_cartesian_v1 native() const noexcept {
    return {sizeof(::plainroot_graph_cartesian_v1), x.native(), y.native()};
  }

  Result validate() const noexcept {
    const auto value = native();
    return ::plainroot_graph_cartesian_validate_v1(&value);
  }

  Result map(Point data_point, Point *viewport_point) const noexcept {
    const auto value = native();
    return ::plainroot_graph_cartesian_map_v1(&value, &data_point,
                                              viewport_point);
  }

  Result invert(Point viewport_point, Point *data_point) const noexcept {
    const auto value = native();
    return ::plainroot_graph_cartesian_invert_v1(&value, &viewport_point,
                                                 data_point);
  }
};

inline Result layout_cartesian(const CartesianTransform &transform,
                               std::span<const Layer> layers,
                               std::span<Geometry> geometry,
                               std::uint32_t *required_count) noexcept {
  if (layers.size() > PLAINROOT_GRAPH_MAX_LAYERS_V1 ||
      geometry.size() > std::numeric_limits<std::uint32_t>::max())
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  const auto native_transform = transform.native();
  return ::plainroot_graph_cartesian_layout_v1(
      &native_transform, layers.data(),
      static_cast<std::uint32_t>(layers.size()), geometry.data(),
      static_cast<std::uint32_t>(geometry.size()), required_count);
}

inline Result cartesian_axes(const CartesianTransform &transform,
                             std::span<Geometry> geometry,
                             std::uint32_t *required_count) noexcept {
  if (geometry.size() > std::numeric_limits<std::uint32_t>::max())
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  const auto native_transform = transform.native();
  return ::plainroot_graph_cartesian_axes_v1(
      &native_transform, geometry.data(),
      static_cast<std::uint32_t>(geometry.size()), required_count);
}

inline Result cartesian_grid(const CartesianTransform &transform,
                             std::span<const double> x_ticks,
                             std::span<const double> y_ticks,
                             bool include_x_grid, bool include_y_grid,
                             std::span<Geometry> geometry,
                             std::uint32_t *required_count) noexcept {
  if (x_ticks.size() > PLAINROOT_GRAPH_MAX_TICKS_V1 ||
      y_ticks.size() > PLAINROOT_GRAPH_MAX_TICKS_V1 ||
      geometry.size() > std::numeric_limits<std::uint32_t>::max())
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  const auto native_transform = transform.native();
  return ::plainroot_graph_cartesian_grid_v1(
      &native_transform, x_ticks.data(),
      static_cast<std::uint32_t>(x_ticks.size()), y_ticks.data(),
      static_cast<std::uint32_t>(y_ticks.size()), include_x_grid ? 1U : 0U,
      include_y_grid ? 1U : 0U, geometry.data(),
      static_cast<std::uint32_t>(geometry.size()), required_count);
}

inline Result layout_polar(std::uint64_t layer_id,
                           std::span<const PolarSlice> slices, double center_x,
                           double center_y, double inner_radius,
                           double outer_radius, double start_angle,
                           std::span<Geometry> geometry,
                           std::uint32_t *required_count) noexcept {
  if (slices.size() > PLAINROOT_GRAPH_MAX_POLAR_SLICES_V1 ||
      geometry.size() > std::numeric_limits<std::uint32_t>::max())
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  return ::plainroot_graph_polar_layout_v1(
      layer_id, slices.data(), static_cast<std::uint32_t>(slices.size()),
      center_x, center_y, inner_radius, outer_radius, start_angle,
      geometry.data(), static_cast<std::uint32_t>(geometry.size()),
      required_count);
}

inline Result hit_test(std::span<const Geometry> geometry, double x, double y,
                       double tolerance, HitResult *hit) noexcept {
  if (geometry.size() > std::numeric_limits<std::uint32_t>::max())
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  return ::plainroot_graph_hit_test_v1(
      geometry.data(), static_cast<std::uint32_t>(geometry.size()), x, y,
      tolerance, hit);
}

} // namespace plainroot::graph
