#include <plainroot/graph/graph.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <numbers>

int main() {
  using namespace plainroot::graph;
  const CartesianTransform transform{
      {ScaleType::linear, 0.0, 10.0, 0.0, 100.0},
      {ScaleType::linear, 0.0, 10.0, 100.0, 0.0},
  };
  std::array<Geometry, 2> axes{};
  std::uint32_t required = 0;
  if (cartesian_axes(transform, axes, &required) != PLAINROOT_GRAPH_RESULT_OK ||
      required != 2 || axes[0].type != PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE)
    return 1;
  const std::array x_ticks{0.0, 5.0, 10.0, 20.0};
  const std::array y_ticks{0.0, 5.0, 10.0};
  std::array<Geometry, 6> grid{};
  if (cartesian_grid(transform, x_ticks, y_ticks, true, true, grid,
                     &required) != PLAINROOT_GRAPH_RESULT_OK ||
      required != 6 || grid.front().type != PLAINROOT_GRAPH_GEOMETRY_GRID_LINE)
    return 2;

  const std::array samples{Sample{0.0, 0.0, 11, 1}, Sample{5.0, 5.0, 12, 1},
                           Sample{0.0, 0.0, 13, 0}, Sample{10.0, 10.0, 14, 1}};
  const std::array layers{
      Layer{sizeof(Layer), PLAINROOT_GRAPH_LAYER_LINE, 1, samples.data(),
            static_cast<std::uint32_t>(samples.size()), 0.0, 0.0, 0.0}};

  if (layout_cartesian(transform, layers, {}, &required) !=
          PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 1)
    return 3;
  std::array<Geometry, 1> geometry{};
  if (layout_cartesian(transform, layers, geometry, &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 1 ||
      geometry[0].type != PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT)
    return 4;

  HitResult hit{};
  hit.struct_size = sizeof(hit);
  if (hit_test(geometry, 25.0, 75.0, 0.0, &hit) != PLAINROOT_GRAPH_RESULT_OK ||
      hit.datum_id != 11 || hit.next_datum_id != 12)
    return 5;

  const std::array slices{PolarSlice{21, 2.0}, PolarSlice{22, 1.0}};
  std::array<Geometry, 2> sectors{};
  if (layout_polar(2, slices, 20.0, 20.0, 0.0, 10.0, -std::numbers::pi / 2.0,
                   sectors, &required) != PLAINROOT_GRAPH_RESULT_OK ||
      required != 2 || sectors[0].datum_id != 21 || sectors[1].datum_id != 22)
    return 6;
  return 0;
}
