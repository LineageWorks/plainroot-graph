#pragma once

#include <plainroot/graph/graph.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>

namespace plainroot::graph::detail {

using Geometry = ::plainroot_graph_geometry_v1;

inline constexpr long double kTau = 2.0L * std::numbers::pi_v<long double>;

inline bool finite_value(double value) noexcept { return std::isfinite(value); }

inline Geometry base_geometry(std::uint32_t type, std::uint64_t layer_id,
                              std::uint64_t datum_id,
                              std::uint64_t next_datum_id = 0) noexcept {
  Geometry result{};
  result.struct_size = sizeof(result);
  result.type = type;
  result.layer_id = layer_id;
  result.datum_id = datum_id;
  result.next_datum_id = next_datum_id;
  return result;
}

inline bool store_double(long double value, double *output) noexcept {
  if (output == nullptr || !std::isfinite(value) ||
      std::abs(value) >
          static_cast<long double>(std::numeric_limits<double>::max()))
    return false;
  *output = static_cast<double>(value);
  return finite_value(*output);
}

} // namespace plainroot::graph::detail
