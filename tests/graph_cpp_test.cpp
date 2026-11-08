#include <plainroot/graph/graph.hpp>

#include <array>
#include <cmath>
#include <cstdint>

namespace {

bool near(double left, double right) { return std::abs(left - right) < 1e-10; }

} // namespace

int main() {
  using plainroot::graph::CartesianTransform;
  using plainroot::graph::Point;
  using plainroot::graph::Scale;
  using plainroot::graph::ScaleType;

  const CartesianTransform transform{
      Scale{ScaleType::linear, -10.0, 10.0, 0.0, 640.0},
      Scale{ScaleType::linear, -5.0, 5.0, 480.0, 0.0},
  };
  if (transform.validate() != PLAINROOT_GRAPH_RESULT_OK)
    return 1;

  Point viewport{};
  if (transform.map({2.5, -2.5}, &viewport) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(viewport.x, 400.0) || !near(viewport.y, 360.0))
    return 2;
  Point data{};
  if (transform.invert(viewport, &data) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(data.x, 2.5) || !near(data.y, -2.5))
    return 3;

  const Scale scale{ScaleType::linear, 0.0, 10.0, 0.0, 100.0};
  std::array<double, 6> ticks{};
  std::uint32_t required = 0;
  if (scale.ticks(6, ticks, &required) != PLAINROOT_GRAPH_RESULT_OK ||
      required != ticks.size() || ticks.front() != 0.0 || ticks.back() != 10.0)
    return 4;

  Scale navigable{ScaleType::linear, 0.0, 10.0, 0.0, 100.0};
  if (navigable.pan(0.5) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(navigable.domain_min, 5.0) || !near(navigable.domain_max, 15.0) ||
      navigable.zoom(10.0, 2.0) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(navigable.domain_min, 7.5) || !near(navigable.domain_max, 12.5))
    return 5;

  const Scale logarithmic{ScaleType::log10, 1.0, 1000.0, 0.0, 3.0};
  if (logarithmic.map(100.0, &viewport.x) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(viewport.x, 2.0))
    return 6;

  Scale fitted{ScaleType::linear, 0.0, 1.0, 0.0, 100.0};
  const std::array<double, 3> values{-3.0, 7.0, NAN};
  if (fitted.fit_values(values, 0.1) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(fitted.domain_min, -4.0) || !near(fitted.domain_max, 8.0))
    return 7;
  return 0;
}
