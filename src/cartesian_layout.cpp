#include <plainroot/graph/graph.h>

#include "layout_internal.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace {

using plainroot::graph::detail::base_geometry;
using plainroot::graph::detail::finite_value;
using plainroot::graph::detail::Geometry;
using plainroot::graph::detail::store_double;
using Sample = plainroot_graph_sample_v1;
using Layer = plainroot_graph_layer_v1;
using Point = plainroot_graph_point_v1;

bool map_point(const plainroot_graph_cartesian_v1 *transform,
               const Sample &sample, Point *point) noexcept {
  const Point input{sample.x, sample.y};
  return plainroot_graph_cartesian_map_v1(transform, &input, point) ==
         PLAINROOT_GRAPH_RESULT_OK;
}

bool valid_layer(const Layer *layer) noexcept {
  if (layer == nullptr || layer->struct_size < sizeof(*layer) ||
      layer->layer_id == 0 ||
      layer->sample_count > PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1 ||
      (layer->sample_count != 0 && layer->samples == nullptr))
    return false;
  switch (layer->type) {
  case PLAINROOT_GRAPH_LAYER_LINE:
    break;
  case PLAINROOT_GRAPH_LAYER_AREA:
    if (!finite_value(layer->baseline))
      return false;
    break;
  case PLAINROOT_GRAPH_LAYER_SCATTER:
    if (!finite_value(layer->point_radius) || layer->point_radius <= 0.0)
      return false;
    break;
  case PLAINROOT_GRAPH_LAYER_BAR:
    if (!finite_value(layer->baseline) || !finite_value(layer->bar_width) ||
        layer->bar_width <= 0.0)
      return false;
    break;
  default:
    return false;
  }
  for (std::uint32_t i = 0; i < layer->sample_count; ++i) {
    const Sample &sample = layer->samples[i];
    if (sample.valid > 1)
      return false;
    if (sample.valid != 0 &&
        (!finite_value(sample.x) || !finite_value(sample.y)))
      return false;
  }
  return true;
}

bool valid_layers(const Layer *layers, std::uint32_t layer_count) noexcept {
  if (layer_count > PLAINROOT_GRAPH_MAX_LAYERS_V1 ||
      (layer_count != 0 && layers == nullptr))
    return false;
  std::uint64_t total_samples = 0;
  for (std::uint32_t i = 0; i < layer_count; ++i) {
    if (!valid_layer(&layers[i]))
      return false;
    total_samples += layers[i].sample_count;
    if (total_samples > PLAINROOT_GRAPH_MAX_TOTAL_SAMPLES_V1)
      return false;
    for (std::uint32_t j = 0; j < i; ++j) {
      if (layers[i].layer_id == layers[j].layer_id)
        return false;
    }
  }
  return true;
}

template <typename Emit>
bool visit_layer_geometry(const plainroot_graph_cartesian_v1 *transform,
                          const Layer &layer, Emit &&emit) noexcept {
  const bool uses_baseline = layer.type == PLAINROOT_GRAPH_LAYER_AREA ||
                             layer.type == PLAINROOT_GRAPH_LAYER_BAR;
  if (uses_baseline && transform->y.type == PLAINROOT_GRAPH_SCALE_LOG10 &&
      layer.baseline <= 0.0)
    return false;

  bool have_previous = false;
  Sample previous{};
  Point previous_view{};
  for (std::uint32_t i = 0; i < layer.sample_count; ++i) {
    const Sample &sample = layer.samples[i];
    if (sample.valid == 0) {
      have_previous = false;
      continue;
    }

    Point view{};
    if (!map_point(transform, sample, &view)) {
      // Nonpositive log-domain values and values that cannot be represented in
      // the selected viewport are discontinuities, just like explicit gaps.
      have_previous = false;
      continue;
    }

    switch (layer.type) {
    case PLAINROOT_GRAPH_LAYER_LINE:
      if (have_previous) {
        Geometry shape =
            base_geometry(PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT, layer.layer_id,
                          previous.datum_id, sample.datum_id);
        shape.vertex_count = 2;
        shape.points[0] = previous_view.x;
        shape.points[1] = previous_view.y;
        shape.points[2] = view.x;
        shape.points[3] = view.y;
        if (!emit(shape))
          return false;
      }
      break;

    case PLAINROOT_GRAPH_LAYER_AREA:
      if (have_previous) {
        Point previous_base{};
        Point current_base{};
        const Point previous_data{previous.x, layer.baseline};
        const Point current_data{sample.x, layer.baseline};
        if (plainroot_graph_cartesian_map_v1(transform, &previous_data,
                                             &previous_base) ==
                PLAINROOT_GRAPH_RESULT_OK &&
            plainroot_graph_cartesian_map_v1(transform, &current_data,
                                             &current_base) ==
                PLAINROOT_GRAPH_RESULT_OK) {
          const bool crosses_baseline =
              (previous.y < layer.baseline && sample.y > layer.baseline) ||
              (previous.y > layer.baseline && sample.y < layer.baseline);
          if (crosses_baseline) {
            const long double t =
                (static_cast<long double>(layer.baseline) - previous.y) /
                (static_cast<long double>(sample.y) - previous.y);
            double cross_x = 0.0;
            if (store_double(std::lerp(static_cast<long double>(previous.x),
                                       static_cast<long double>(sample.x), t),
                             &cross_x)) {
              Point crossing{};
              const Point crossing_data{cross_x, layer.baseline};
              if (plainroot_graph_cartesian_map_v1(transform, &crossing_data,
                                                   &crossing) ==
                  PLAINROOT_GRAPH_RESULT_OK) {
                Geometry first = base_geometry(
                    PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE, layer.layer_id,
                    previous.datum_id, sample.datum_id);
                first.vertex_count = 3;
                first.points[0] = previous_view.x;
                first.points[1] = previous_view.y;
                first.points[2] = crossing.x;
                first.points[3] = crossing.y;
                first.points[4] = previous_base.x;
                first.points[5] = previous_base.y;
                if (!emit(first))
                  return false;

                Geometry second = base_geometry(
                    PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE, layer.layer_id,
                    previous.datum_id, sample.datum_id);
                second.vertex_count = 3;
                second.points[0] = crossing.x;
                second.points[1] = crossing.y;
                second.points[2] = view.x;
                second.points[3] = view.y;
                second.points[4] = current_base.x;
                second.points[5] = current_base.y;
                if (!emit(second))
                  return false;
                break;
              }
            }
          }

          Geometry first =
              base_geometry(PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE,
                            layer.layer_id, previous.datum_id, sample.datum_id);
          first.vertex_count = 3;
          first.points[0] = previous_view.x;
          first.points[1] = previous_view.y;
          first.points[2] = view.x;
          first.points[3] = view.y;
          first.points[4] = current_base.x;
          first.points[5] = current_base.y;
          if (!emit(first))
            return false;

          Geometry second =
              base_geometry(PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE,
                            layer.layer_id, previous.datum_id, sample.datum_id);
          second.vertex_count = 3;
          second.points[0] = previous_view.x;
          second.points[1] = previous_view.y;
          second.points[2] = current_base.x;
          second.points[3] = current_base.y;
          second.points[4] = previous_base.x;
          second.points[5] = previous_base.y;
          if (!emit(second))
            return false;
        }
      }
      break;

    case PLAINROOT_GRAPH_LAYER_SCATTER: {
      Geometry shape = base_geometry(PLAINROOT_GRAPH_GEOMETRY_SCATTER_POINT,
                                     layer.layer_id, sample.datum_id);
      shape.vertex_count = 1;
      shape.points[0] = view.x;
      shape.points[1] = view.y;
      shape.radius = layer.point_radius;
      if (!emit(shape))
        return false;
      break;
    }

    case PLAINROOT_GRAPH_LAYER_BAR: {
      double left_data = 0.0;
      double right_data = 0.0;
      if (!store_double(static_cast<long double>(sample.x) -
                            static_cast<long double>(layer.bar_width) / 2.0L,
                        &left_data) ||
          !store_double(static_cast<long double>(sample.x) +
                            static_cast<long double>(layer.bar_width) / 2.0L,
                        &right_data))
        break;
      const Point left_input{left_data, layer.baseline};
      const Point right_input{right_data, sample.y};
      Point left{};
      Point right{};
      if (plainroot_graph_cartesian_map_v1(transform, &left_input, &left) !=
              PLAINROOT_GRAPH_RESULT_OK ||
          plainroot_graph_cartesian_map_v1(transform, &right_input, &right) !=
              PLAINROOT_GRAPH_RESULT_OK)
        break;
      Geometry shape = base_geometry(PLAINROOT_GRAPH_GEOMETRY_BAR_RECT,
                                     layer.layer_id, sample.datum_id);
      shape.vertex_count = 2;
      shape.points[0] = std::min(left.x, right.x);
      shape.points[1] = std::min(left.y, right.y);
      shape.points[2] = std::max(left.x, right.x);
      shape.points[3] = std::max(left.y, right.y);
      if (!emit(shape))
        return false;
      break;
    }
    }

    if (layer.type == PLAINROOT_GRAPH_LAYER_LINE ||
        layer.type == PLAINROOT_GRAPH_LAYER_AREA) {
      previous = sample;
      previous_view = view;
      have_previous = true;
    }
  }
  return true;
}

template <typename Emit>
bool visit_cartesian_geometry(const plainroot_graph_cartesian_v1 *transform,
                              const Layer *layers, std::uint32_t layer_count,
                              Emit &&emit) noexcept {
  for (std::uint32_t layer_index = 0; layer_index < layer_count;
       ++layer_index) {
    if (!visit_layer_geometry(transform, layers[layer_index], emit))
      return false;
  }
  return true;
}

} // namespace

extern "C" {

plainroot_graph_result_v1
plainroot_graph_cartesian_axes_v1(const plainroot_graph_cartesian_v1 *transform,
                                  plainroot_graph_geometry_v1 *geometry,
                                  uint32_t capacity, uint32_t *required_count) {
  if (required_count == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = 0;
  if (plainroot_graph_cartesian_validate_v1(transform) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      (capacity != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  const double x_axis_value =
      transform->y.type == PLAINROOT_GRAPH_SCALE_LINEAR &&
              transform->y.domain_min <= 0.0 && transform->y.domain_max >= 0.0
          ? 0.0
          : transform->y.domain_min;
  const double y_axis_value =
      transform->x.type == PLAINROOT_GRAPH_SCALE_LINEAR &&
              transform->x.domain_min <= 0.0 && transform->x.domain_max >= 0.0
          ? 0.0
          : transform->x.domain_min;
  const Point x_axis_start{transform->x.domain_min, x_axis_value};
  const Point x_axis_end{transform->x.domain_max, x_axis_value};
  const Point y_axis_start{y_axis_value, transform->y.domain_min};
  const Point y_axis_end{y_axis_value, transform->y.domain_max};
  Point x_start_view{};
  Point x_end_view{};
  Point y_start_view{};
  Point y_end_view{};
  if (plainroot_graph_cartesian_map_v1(transform, &x_axis_start,
                                       &x_start_view) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      plainroot_graph_cartesian_map_v1(transform, &x_axis_end, &x_end_view) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      plainroot_graph_cartesian_map_v1(transform, &y_axis_start,
                                       &y_start_view) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      plainroot_graph_cartesian_map_v1(transform, &y_axis_end, &y_end_view) !=
          PLAINROOT_GRAPH_RESULT_OK)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  Geometry axes[2] = {
      base_geometry(PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE, 0, 1),
      base_geometry(PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE, 0, 2),
  };
  axes[0].vertex_count = 2;
  axes[0].points[0] = x_start_view.x;
  axes[0].points[1] = x_start_view.y;
  axes[0].points[2] = x_end_view.x;
  axes[0].points[3] = x_end_view.y;
  axes[1].vertex_count = 2;
  axes[1].points[0] = y_start_view.x;
  axes[1].points[1] = y_start_view.y;
  axes[1].points[2] = y_end_view.x;
  axes[1].points[3] = y_end_view.y;
  *required_count = 2;
  if (capacity < 2 || geometry == nullptr)
    return PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL;
  geometry[0] = axes[0];
  geometry[1] = axes[1];
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1 plainroot_graph_cartesian_grid_v1(
    const plainroot_graph_cartesian_v1 *transform, const double *x_ticks,
    uint32_t x_tick_count, const double *y_ticks, uint32_t y_tick_count,
    uint32_t include_x_grid, uint32_t include_y_grid,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count) {
  if (required_count == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = 0;
  if (plainroot_graph_cartesian_validate_v1(transform) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      include_x_grid > 1 || include_y_grid > 1 ||
      x_tick_count > PLAINROOT_GRAPH_MAX_TICKS_V1 ||
      y_tick_count > PLAINROOT_GRAPH_MAX_TICKS_V1 ||
      (include_x_grid != 0 && x_tick_count != 0 && x_ticks == nullptr) ||
      (include_y_grid != 0 && y_tick_count != 0 && y_ticks == nullptr) ||
      (capacity != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  std::array<Geometry, PLAINROOT_GRAPH_MAX_TICKS_V1 * 2> generated{};
  std::uint32_t count = 0;
  if (include_x_grid != 0) {
    for (std::uint32_t i = 0; i < x_tick_count; ++i) {
      if (!finite_value(x_ticks[i]))
        return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
      if (x_ticks[i] < transform->x.domain_min ||
          x_ticks[i] > transform->x.domain_max)
        continue;
      double mapped_x = 0.0;
      if (plainroot_graph_scale_map_v1(&transform->x, x_ticks[i], &mapped_x) !=
          PLAINROOT_GRAPH_RESULT_OK)
        continue;
      Geometry line =
          base_geometry(PLAINROOT_GRAPH_GEOMETRY_GRID_LINE, 0, i, 1);
      line.vertex_count = 2;
      line.points[0] = mapped_x;
      line.points[1] = transform->y.range_min;
      line.points[2] = mapped_x;
      line.points[3] = transform->y.range_max;
      generated[count++] = line;
    }
  }
  if (include_y_grid != 0) {
    for (std::uint32_t i = 0; i < y_tick_count; ++i) {
      if (!finite_value(y_ticks[i]))
        return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
      if (y_ticks[i] < transform->y.domain_min ||
          y_ticks[i] > transform->y.domain_max)
        continue;
      double mapped_y = 0.0;
      if (plainroot_graph_scale_map_v1(&transform->y, y_ticks[i], &mapped_y) !=
          PLAINROOT_GRAPH_RESULT_OK)
        continue;
      Geometry line =
          base_geometry(PLAINROOT_GRAPH_GEOMETRY_GRID_LINE, 0, i, 2);
      line.vertex_count = 2;
      line.points[0] = transform->x.range_min;
      line.points[1] = mapped_y;
      line.points[2] = transform->x.range_max;
      line.points[3] = mapped_y;
      generated[count++] = line;
    }
  }
  *required_count = count;
  if (capacity < count || (count != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL;
  if (count != 0)
    std::copy_n(generated.begin(), count, geometry);
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1 plainroot_graph_cartesian_layout_v1(
    const plainroot_graph_cartesian_v1 *transform,
    const plainroot_graph_layer_v1 *layers, uint32_t layer_count,
    plainroot_graph_geometry_v1 *geometry, uint32_t capacity,
    uint32_t *required_count) {
  if (required_count == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = 0;
  if (plainroot_graph_cartesian_validate_v1(transform) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !valid_layers(layers, layer_count) ||
      (capacity != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  for (std::uint32_t i = 0; i < layer_count; ++i) {
    const bool uses_baseline = layers[i].type == PLAINROOT_GRAPH_LAYER_AREA ||
                               layers[i].type == PLAINROOT_GRAPH_LAYER_BAR;
    if (uses_baseline && transform->y.type == PLAINROOT_GRAPH_SCALE_LOG10 &&
        layers[i].baseline <= 0.0)
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  }

  std::uint32_t count = 0;
  const auto count_geometry = [&](const Geometry &) {
    if (count == PLAINROOT_GRAPH_MAX_GEOMETRY_V1)
      return false;
    ++count;
    return true;
  };
  if (!visit_cartesian_geometry(transform, layers, layer_count, count_geometry))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = count;
  if (capacity < count || (count != 0 && geometry == nullptr))
    return PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL;

  std::uint32_t output_index = 0;
  const auto write_geometry = [&](const Geometry &shape) {
    if (output_index >= capacity)
      return false;
    geometry[output_index++] = shape;
    return true;
  };
  if (!visit_cartesian_geometry(transform, layers, layer_count, write_geometry))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  return PLAINROOT_GRAPH_RESULT_OK;
}

} // extern "C"
