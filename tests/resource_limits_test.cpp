#include <plainroot/graph/graph.hpp>

#include <array>
#include <cstdio>
#include <span>
#include <vector>

namespace {

using plainroot::graph::CartesianTransform;
using plainroot::graph::Geometry;
using plainroot::graph::Layer;
using plainroot::graph::Sample;
using plainroot::graph::Scale;
using plainroot::graph::ScaleType;

bool expect(bool condition, const char *message) {
  if (condition)
    return true;
  std::fprintf(stderr, "graph resource limits: %s\n", message);
  return false;
}

Layer line_layer(std::uint64_t id, const Sample *samples,
                 std::uint32_t sample_count) {
  return {sizeof(plainroot_graph_layer_v1),
          PLAINROOT_GRAPH_LAYER_LINE,
          id,
          samples,
          sample_count,
          0.0,
          0.0,
          0.0};
}

} // namespace

int main() {
  const CartesianTransform transform{
      Scale{ScaleType::linear, 0.0, 65535.0, 0.0, 65535.0},
      Scale{ScaleType::linear, -1.0, 1.0, 100.0, 0.0},
  };
  if (!expect(transform.validate() == PLAINROOT_GRAPH_RESULT_OK,
              "test transform is valid"))
    return 1;

  std::vector<Sample> gaps(PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1 + 1U,
                           Sample{0.0, 0.0, 0, 0});
  Layer oversized_layer =
      line_layer(1, gaps.data(), PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1 + 1U);
  std::uint32_t required = 99;
  if (!expect(plainroot::graph::layout_cartesian(
                  transform, std::span<const Layer>(&oversized_layer, 1), {},
                  &required) == PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT &&
                  required == 0,
              "rejects a layer above the sample limit"))
    return 2;

  std::array<Layer, PLAINROOT_GRAPH_MAX_LAYERS_V1 + 1U> too_many_layers{};
  for (std::size_t index = 0; index < too_many_layers.size(); ++index)
    too_many_layers[index] = line_layer(index + 1U, nullptr, 0);
  required = 0;
  if (!expect(plainroot::graph::layout_cartesian(transform, too_many_layers, {},
                                                 &required) ==
                  PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT,
              "rejects a layout above the layer limit"))
    return 3;

  std::array<Layer, PLAINROOT_GRAPH_MAX_LAYERS_V1> maximum_layers{};
  for (std::size_t index = 0; index < maximum_layers.size(); ++index)
    maximum_layers[index] = line_layer(index + 1U, nullptr, 0);
  if (!expect(plainroot::graph::layout_cartesian(transform, maximum_layers, {},
                                                 &required) ==
                      PLAINROOT_GRAPH_RESULT_OK &&
                  required == 0,
              "accepts the maximum layer count"))
    return 4;

  gaps.resize(PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1);
  std::array<Layer, 2> maximum_total_layers{{
      line_layer(1, gaps.data(), PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1),
      line_layer(2, gaps.data(), PLAINROOT_GRAPH_MAX_SAMPLES_PER_LAYER_V1),
  }};
  if (!expect(plainroot::graph::layout_cartesian(
                  transform, maximum_total_layers, {}, &required) ==
                      PLAINROOT_GRAPH_RESULT_OK &&
                  required == 0,
              "accepts the exact aggregate sample limit"))
    return 5;

  constexpr std::uint32_t kSamplesPerOverLimitLayer =
      PLAINROOT_GRAPH_MAX_TOTAL_SAMPLES_V1 / 3U + 1U;
  std::array<Layer, 3> oversized_total_layers{{
      line_layer(1, gaps.data(), kSamplesPerOverLimitLayer),
      line_layer(2, gaps.data(), kSamplesPerOverLimitLayer),
      line_layer(3, gaps.data(), kSamplesPerOverLimitLayer),
  }};
  required = 99;
  if (!expect(plainroot::graph::layout_cartesian(
                  transform, oversized_total_layers, {}, &required) ==
                      PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT &&
                  required == 0,
              "rejects a layout above the aggregate sample limit"))
    return 6;

  std::vector<Geometry> oversized_geometry(PLAINROOT_GRAPH_MAX_GEOMETRY_V1 +
                                           1U);
  plainroot::graph::HitResult hit{};
  hit.struct_size = sizeof(hit);
  if (!expect(
          plainroot::graph::hit_test(oversized_geometry, 0.0, 0.0, 0.0, &hit) ==
              PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT,
          "rejects hit-test input above the geometry limit"))
    return 7;

  return 0;
}
