#include <plainroot/graph/graph.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace {

using Result = plainroot_graph_result_v1;

bool finite_value(double value) noexcept { return std::isfinite(value); }

bool valid_scale(const plainroot_graph_scale_v1 *scale) noexcept {
  if (scale == nullptr || scale->struct_size < sizeof(*scale) ||
      !finite_value(scale->domain_min) || !finite_value(scale->domain_max) ||
      !finite_value(scale->range_min) || !finite_value(scale->range_max) ||
      scale->domain_min >= scale->domain_max ||
      scale->range_min == scale->range_max)
    return false;
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR)
    return true;
  return scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && scale->domain_min > 0.0;
}

long double fraction(double value, double start, double end) noexcept {
  return (static_cast<long double>(value) - static_cast<long double>(start)) /
         (static_cast<long double>(end) - static_cast<long double>(start));
}

bool store_double(long double value, double *output) noexcept {
  if (output == nullptr || !std::isfinite(value) ||
      std::abs(value) >
          static_cast<long double>(std::numeric_limits<double>::max()))
    return false;
  const double converted = static_cast<double>(value);
  if (!finite_value(converted))
    return false;
  *output = converted;
  return true;
}

bool map_value(const plainroot_graph_scale_v1 *scale, double value,
               double *mapped) noexcept {
  if (!valid_scale(scale) || !finite_value(value) || mapped == nullptr)
    return false;
  if (value == scale->domain_min) {
    *mapped = scale->range_min;
    return true;
  }
  if (value == scale->domain_max) {
    *mapped = scale->range_max;
    return true;
  }
  long double t = 0.0L;
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR) {
    t = fraction(value, scale->domain_min, scale->domain_max);
  } else {
    if (value <= 0.0)
      return false;
    const long double value_log = std::log(static_cast<long double>(value));
    const long double min_log =
        std::log(static_cast<long double>(scale->domain_min));
    const long double max_log =
        std::log(static_cast<long double>(scale->domain_max));
    t = (value_log - min_log) / (max_log - min_log);
  }
  const long double range_min = scale->range_min;
  const long double range_max = scale->range_max;
  return store_double(std::lerp(range_min, range_max, t), mapped);
}

bool invert_value(const plainroot_graph_scale_v1 *scale, double mapped,
                  double *value) noexcept {
  if (!valid_scale(scale) || !finite_value(mapped) || value == nullptr)
    return false;
  if (mapped == scale->range_min) {
    *value = scale->domain_min;
    return true;
  }
  if (mapped == scale->range_max) {
    *value = scale->domain_max;
    return true;
  }
  const long double t = fraction(mapped, scale->range_min, scale->range_max);
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR) {
    return store_double(std::lerp(static_cast<long double>(scale->domain_min),
                                  static_cast<long double>(scale->domain_max),
                                  t),
                        value);
  }
  const long double min_log =
      std::log(static_cast<long double>(scale->domain_min));
  const long double max_log =
      std::log(static_cast<long double>(scale->domain_max));
  return store_double(std::exp(std::lerp(min_log, max_log, t)), value);
}

bool generate_linear_ticks(
    const plainroot_graph_scale_v1 *scale, std::uint32_t max_ticks,
    std::array<double, PLAINROOT_GRAPH_MAX_TICKS_V1> *out,
    std::uint32_t *out_count) noexcept {
  const long double low = scale->domain_min;
  const long double high = scale->domain_max;
  const long double raw_step = (high - low) / (max_ticks - 1U);
  if (!(raw_step > 0.0L) || !std::isfinite(raw_step))
    return false;

  const long double exponent = std::floor(std::log10(raw_step));
  const long double magnitude = std::pow(10.0L, exponent);
  if (!(magnitude > 0.0L) || !std::isfinite(magnitude))
    return false;
  const long double ratio = raw_step / magnitude;
  const long double multiplier = ratio <= 1.0L   ? 1.0L
                                 : ratio <= 2.0L ? 2.0L
                                 : ratio <= 5.0L ? 5.0L
                                                 : 10.0L;
  const long double step = multiplier * magnitude;
  if (!(step > 0.0L) || !std::isfinite(step))
    return false;

  const long double first = std::ceil(low / step) * step;
  const long double tolerance = step * 1e-12L;
  std::uint32_t count = 0;
  for (std::uint32_t index = 0; index < max_ticks; ++index) {
    const long double tick = first + static_cast<long double>(index) * step;
    if (tick > high + tolerance)
      break;
    double converted = 0.0;
    if (!store_double(tick, &converted))
      return false;
    if (converted < scale->domain_min || converted > scale->domain_max)
      continue;
    if (count == 0 || converted > (*out)[count - 1])
      (*out)[count++] = converted;
  }
  // Very narrow domains may not contain a multiple of the chosen nice step.
  // The endpoints still provide useful, deterministic axis labels in that
  // case, and preserve the scale API's guarantee to produce ticks for every
  // valid domain.
  if (count == 0) {
    (*out)[0] = scale->domain_min;
    (*out)[1] = scale->domain_max;
    count = 2;
  }
  *out_count = count;
  return true;
}

bool generate_log_ticks(const plainroot_graph_scale_v1 *scale,
                        std::uint32_t max_ticks,
                        std::array<double, PLAINROOT_GRAPH_MAX_TICKS_V1> *out,
                        std::uint32_t *out_count) noexcept {
  const long double log_low =
      std::log10(static_cast<long double>(scale->domain_min));
  const long double log_high =
      std::log10(static_cast<long double>(scale->domain_max));
  const auto first_power = static_cast<int>(std::ceil(log_low));
  const auto last_power = static_cast<int>(std::floor(log_high));
  std::uint32_t count = 0;
  if (first_power <= last_power) {
    const std::uint32_t power_count =
        static_cast<std::uint32_t>(last_power - first_power + 1);
    const std::uint32_t stride =
        std::max(1U, (power_count + max_ticks - 1U) / max_ticks);
    for (int power = first_power; power <= last_power && count < max_ticks;
         power += static_cast<int>(stride)) {
      double tick = 0.0;
      if (!store_double(std::pow(10.0L, static_cast<long double>(power)),
                        &tick))
        continue;
      if (tick >= scale->domain_min && tick <= scale->domain_max)
        (*out)[count++] = tick;
    }
  }
  if (count == 0) {
    (*out)[0] = scale->domain_min;
    (*out)[1] = scale->domain_max;
    count = 2;
  }
  *out_count = count;
  return true;
}

} // namespace

extern "C" {

uint32_t plainroot_graph_abi_version(void) {
  return PLAINROOT_GRAPH_ABI_VERSION;
}

plainroot_graph_result_v1
plainroot_graph_scale_validate_v1(const plainroot_graph_scale_v1 *scale) {
  return valid_scale(scale) ? PLAINROOT_GRAPH_RESULT_OK
                            : PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
}

plainroot_graph_result_v1
plainroot_graph_scale_map_v1(const plainroot_graph_scale_v1 *scale,
                             double value, double *mapped_value) {
  return map_value(scale, value, mapped_value)
             ? PLAINROOT_GRAPH_RESULT_OK
             : PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
}

plainroot_graph_result_v1
plainroot_graph_scale_invert_v1(const plainroot_graph_scale_v1 *scale,
                                double mapped_value, double *value) {
  return invert_value(scale, mapped_value, value)
             ? PLAINROOT_GRAPH_RESULT_OK
             : PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
}

plainroot_graph_result_v1
plainroot_graph_scale_pan_v1(plainroot_graph_scale_v1 *scale,
                             double span_fraction) {
  if (!valid_scale(scale) || !finite_value(span_fraction))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  long double domain_min = scale->domain_min;
  long double domain_max = scale->domain_max;
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR) {
    const long double shift = (domain_max - domain_min) * span_fraction;
    domain_min += shift;
    domain_max += shift;
  } else {
    const long double min_log = std::log(domain_min);
    const long double max_log = std::log(domain_max);
    const long double shift = (max_log - min_log) * span_fraction;
    domain_min = std::exp(min_log + shift);
    domain_max = std::exp(max_log + shift);
  }
  double new_min = 0.0;
  double new_max = 0.0;
  if (!store_double(domain_min, &new_min) ||
      !store_double(domain_max, &new_max) || new_min >= new_max ||
      (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && new_min <= 0.0))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  scale->domain_min = new_min;
  scale->domain_max = new_max;
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1
plainroot_graph_scale_zoom_v1(plainroot_graph_scale_v1 *scale, double anchor,
                              double factor) {
  if (!valid_scale(scale) || !finite_value(anchor) || !finite_value(factor) ||
      factor <= 0.0 ||
      (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && anchor <= 0.0))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  long double domain_min = scale->domain_min;
  long double domain_max = scale->domain_max;
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR) {
    domain_min =
        static_cast<long double>(anchor) + (domain_min - anchor) / factor;
    domain_max =
        static_cast<long double>(anchor) + (domain_max - anchor) / factor;
  } else {
    const long double log_anchor = std::log(static_cast<long double>(anchor));
    domain_min =
        std::exp(log_anchor + (std::log(domain_min) - log_anchor) / factor);
    domain_max =
        std::exp(log_anchor + (std::log(domain_max) - log_anchor) / factor);
  }
  double new_min = 0.0;
  double new_max = 0.0;
  if (!store_double(domain_min, &new_min) ||
      !store_double(domain_max, &new_max) || new_min >= new_max ||
      (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && new_min <= 0.0))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  scale->domain_min = new_min;
  scale->domain_max = new_max;
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1 plainroot_graph_scale_fit_values_v1(
    plainroot_graph_scale_v1 *scale, const double *values,
    std::uint32_t value_count, double padding_fraction,
    std::uint32_t include_zero) {
  if (scale == nullptr || scale->struct_size < sizeof(*scale) ||
      (scale->type != PLAINROOT_GRAPH_SCALE_LINEAR &&
       scale->type != PLAINROOT_GRAPH_SCALE_LOG10) ||
      !finite_value(scale->range_min) || !finite_value(scale->range_max) ||
      scale->range_min == scale->range_max || values == nullptr ||
      value_count == 0 || value_count > PLAINROOT_GRAPH_MAX_TOTAL_SAMPLES_V1 ||
      !finite_value(padding_fraction) || padding_fraction < 0.0 ||
      padding_fraction > 1.0 || include_zero > 1 ||
      (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && include_zero != 0))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  double observed_min = 0.0;
  double observed_max = 0.0;
  bool found_value = false;
  for (std::uint32_t index = 0; index < value_count; ++index) {
    const double value = values[index];
    if (!finite_value(value) ||
        (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && value <= 0.0))
      continue;
    if (!found_value) {
      observed_min = value;
      observed_max = value;
      found_value = true;
    } else {
      observed_min = std::min(observed_min, value);
      observed_max = std::max(observed_max, value);
    }
  }
  if (!found_value)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  if (include_zero != 0) {
    observed_min = std::min(observed_min, 0.0);
    observed_max = std::max(observed_max, 0.0);
  }

  double domain_min = observed_min;
  double domain_max = observed_max;
  if (scale->type == PLAINROOT_GRAPH_SCALE_LINEAR) {
    long double low = observed_min;
    long double high = observed_max;
    if (observed_min == observed_max) {
      const long double extent = std::max(
          std::abs(static_cast<long double>(observed_min)) * 0.05L, 1.0L);
      low -= extent;
      high += extent;
    } else {
      const long double span = high - low;
      if (std::isfinite(span)) {
        const long double padding =
            span * static_cast<long double>(padding_fraction);
        low -= padding;
        high += padding;
      } else if (padding_fraction > 0.0) {
        low = -static_cast<long double>(std::numeric_limits<double>::max());
        high = static_cast<long double>(std::numeric_limits<double>::max());
      }
    }
    const long double max_double =
        static_cast<long double>(std::numeric_limits<double>::max());
    low = std::max(low, -max_double);
    high = std::min(high, max_double);
    if (!store_double(low, &domain_min) || !store_double(high, &domain_max))
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    domain_min = std::min(domain_min, observed_min);
    domain_max = std::max(domain_max, observed_max);
    if (domain_min == domain_max) {
      if (domain_min > -std::numeric_limits<double>::max())
        domain_min = std::nextafter(domain_min,
                                    -std::numeric_limits<double>::infinity());
      if (domain_max < std::numeric_limits<double>::max())
        domain_max =
            std::nextafter(domain_max, std::numeric_limits<double>::infinity());
    }
  } else {
    const long double log_min =
        std::log(static_cast<long double>(observed_min));
    const long double log_max =
        std::log(static_cast<long double>(observed_max));
    long double low = log_min;
    long double high = log_max;
    if (observed_min == observed_max) {
      const long double extent = std::log(1.1L);
      low -= extent;
      high += extent;
    } else {
      const long double padding =
          (high - low) * static_cast<long double>(padding_fraction);
      low -= padding;
      high += padding;
    }
    double min_positive_value = std::numeric_limits<double>::denorm_min();
    if (min_positive_value <= 0.0)
      min_positive_value = std::numeric_limits<double>::min();
    const long double min_positive =
        static_cast<long double>(min_positive_value);
    const long double max_positive =
        static_cast<long double>(std::numeric_limits<double>::max());
    const long double low_value =
        std::clamp(std::exp(low), min_positive, max_positive);
    const long double high_value =
        std::clamp(std::exp(high), min_positive, max_positive);
    if (!store_double(low_value, &domain_min) ||
        !store_double(high_value, &domain_max))
      return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    domain_min = std::min(domain_min, observed_min);
    domain_max = std::max(domain_max, observed_max);
    if (domain_min == domain_max) {
      const double lower = std::nextafter(domain_min, 0.0);
      const double upper =
          std::nextafter(domain_max, std::numeric_limits<double>::infinity());
      if (lower > 0.0)
        domain_min = lower;
      else if (finite_value(upper))
        domain_max = upper;
      else
        return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
    }
  }

  if (!finite_value(domain_min) || !finite_value(domain_max) ||
      domain_min >= domain_max ||
      (scale->type == PLAINROOT_GRAPH_SCALE_LOG10 && domain_min <= 0.0))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  scale->domain_min = domain_min;
  scale->domain_max = domain_max;
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1
plainroot_graph_scale_ticks_v1(const plainroot_graph_scale_v1 *scale,
                               uint32_t max_ticks, double *ticks,
                               uint32_t capacity, uint32_t *required_count) {
  if (required_count == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = 0;
  if (!valid_scale(scale) || max_ticks < 2 ||
      max_ticks > PLAINROOT_GRAPH_MAX_TICKS_V1 ||
      (capacity > 0 && ticks == nullptr))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;

  std::array<double, PLAINROOT_GRAPH_MAX_TICKS_V1> generated{};
  std::uint32_t count = 0;
  const bool generated_ok =
      scale->type == PLAINROOT_GRAPH_SCALE_LINEAR
          ? generate_linear_ticks(scale, max_ticks, &generated, &count)
          : generate_log_ticks(scale, max_ticks, &generated, &count);
  if (!generated_ok)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *required_count = count;
  if (capacity < count || ticks == nullptr)
    return PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL;
  std::copy_n(generated.begin(), count, ticks);
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1 plainroot_graph_cartesian_validate_v1(
    const plainroot_graph_cartesian_v1 *transform) {
  if (transform == nullptr || transform->struct_size < sizeof(*transform) ||
      !valid_scale(&transform->x) || !valid_scale(&transform->y))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1
plainroot_graph_cartesian_map_v1(const plainroot_graph_cartesian_v1 *transform,
                                 const plainroot_graph_point_v1 *data_point,
                                 plainroot_graph_point_v1 *viewport_point) {
  if (plainroot_graph_cartesian_validate_v1(transform) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      data_point == nullptr || viewport_point == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  plainroot_graph_point_v1 result{};
  if (!map_value(&transform->x, data_point->x, &result.x) ||
      !map_value(&transform->y, data_point->y, &result.y))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *viewport_point = result;
  return PLAINROOT_GRAPH_RESULT_OK;
}

plainroot_graph_result_v1 plainroot_graph_cartesian_invert_v1(
    const plainroot_graph_cartesian_v1 *transform,
    const plainroot_graph_point_v1 *viewport_point,
    plainroot_graph_point_v1 *data_point) {
  if (plainroot_graph_cartesian_validate_v1(transform) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      viewport_point == nullptr || data_point == nullptr)
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  plainroot_graph_point_v1 result{};
  if (!invert_value(&transform->x, viewport_point->x, &result.x) ||
      !invert_value(&transform->y, viewport_point->y, &result.y))
    return PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT;
  *data_point = result;
  return PLAINROOT_GRAPH_RESULT_OK;
}

} // extern "C"
