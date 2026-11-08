#include <plainroot/graph/graph.h>

#include <float.h>
#include <math.h>
#include <stddef.h>

static int near(double left, double right) {
  return fabs(left - right) < 1e-10;
}

int main(void) {
  if (plainroot_graph_abi_version() != PLAINROOT_GRAPH_ABI_VERSION)
    return 1;

  plainroot_graph_scale_v1 scale = {sizeof(plainroot_graph_scale_v1),
                                    PLAINROOT_GRAPH_SCALE_LINEAR,
                                    -10.0,
                                    10.0,
                                    0.0,
                                    640.0};
  if (plainroot_graph_scale_validate_v1(&scale) != PLAINROOT_GRAPH_RESULT_OK)
    return 2;
  double mapped = -1.0;
  if (plainroot_graph_scale_map_v1(&scale, 0.0, &mapped) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(mapped, 320.0))
    return 3;
  double value = -1.0;
  if (plainroot_graph_scale_invert_v1(&scale, mapped, &value) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(value, 0.0))
    return 4;

  plainroot_graph_scale_v1 invalid_scale = scale;
  invalid_scale.struct_size = 0;
  if (plainroot_graph_scale_validate_v1(&invalid_scale) !=
      PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT)
    return 5;
  invalid_scale = scale;
  invalid_scale.range_max = invalid_scale.range_min;
  if (plainroot_graph_scale_validate_v1(&invalid_scale) !=
      PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT)
    return 6;

  double untouched[2] = {-17.0, -19.0};
  uint32_t required = 0;
  if (plainroot_graph_scale_ticks_v1(&scale, 6, untouched, 2, &required) !=
          PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 5 || untouched[0] != -17.0 || untouched[1] != -19.0)
    return 7;

  required = 0;
  if (plainroot_graph_scale_ticks_v1(&scale, 6, NULL, 0, &required) !=
          PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 5)
    return 8;

  plainroot_graph_cartesian_v1 cartesian = {
      sizeof(plainroot_graph_cartesian_v1),
      {sizeof(plainroot_graph_scale_v1), PLAINROOT_GRAPH_SCALE_LINEAR, -10.0,
       10.0, 0.0, 640.0},
      {sizeof(plainroot_graph_scale_v1), PLAINROOT_GRAPH_SCALE_LINEAR, -5.0,
       5.0, 480.0, 0.0},
  };
  plainroot_graph_point_v1 data = {2.5, -2.5};
  plainroot_graph_point_v1 screen = {0.0, 0.0};
  if (plainroot_graph_cartesian_map_v1(&cartesian, &data, &screen) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(screen.x, 400.0) || !near(screen.y, 360.0))
    return 9;

  plainroot_graph_point_v1 round_trip = {0.0, 0.0};
  if (plainroot_graph_cartesian_invert_v1(&cartesian, &screen, &round_trip) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(round_trip.x, data.x) || !near(round_trip.y, data.y))
    return 10;

  scale.type = PLAINROOT_GRAPH_SCALE_LOG10;
  scale.domain_min = 1.0;
  scale.domain_max = 1000.0;
  scale.range_min = 0.0;
  scale.range_max = 3.0;
  if (plainroot_graph_scale_map_v1(&scale, 10.0, &mapped) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(mapped, 1.0))
    return 11;

  if (plainroot_graph_scale_invert_v1(&scale, mapped, &value) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(value, 10.0))
    return 12;

  double log_ticks[4] = {0};
  scale.domain_min = 1.0;
  scale.domain_max = 1000.0;
  scale.range_min = 3.0;
  scale.range_max = 0.0;
  if (plainroot_graph_scale_ticks_v1(&scale, 4, log_ticks, 4, &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 4 || log_ticks[0] != 1.0 || log_ticks[1] != 10.0 ||
      log_ticks[2] != 100.0 || log_ticks[3] != 1000.0)
    return 13;

  const double invalid_log_value = -1.0;
  mapped = 42.0;
  if (plainroot_graph_scale_map_v1(&scale, invalid_log_value, &mapped) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      mapped != 42.0)
    return 14;

  scale.domain_min = 0.11;
  scale.domain_max = 0.19;
  double narrow_ticks[2] = {0};
  if (plainroot_graph_scale_ticks_v1(&scale, 2, narrow_ticks, 2, &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 2 || !near(narrow_ticks[0], 0.11) ||
      !near(narrow_ticks[1], 0.19))
    return 15;

  if (plainroot_graph_scale_ticks_v1(&scale, 1, narrow_ticks, 2, &required) !=
      PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT)
    return 16;

  plainroot_graph_scale_v1 pan_scale = {sizeof(plainroot_graph_scale_v1),
                                        PLAINROOT_GRAPH_SCALE_LINEAR,
                                        0.0,
                                        10.0,
                                        0.0,
                                        100.0};
  if (plainroot_graph_scale_pan_v1(&pan_scale, 0.5) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(pan_scale.domain_min, 5.0) || !near(pan_scale.domain_max, 15.0))
    return 17;
  if (plainroot_graph_scale_zoom_v1(&pan_scale, 10.0, 2.0) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(pan_scale.domain_min, 7.5) || !near(pan_scale.domain_max, 12.5))
    return 18;
  const double unchanged_min = pan_scale.domain_min;
  const double unchanged_max = pan_scale.domain_max;
  if (plainroot_graph_scale_zoom_v1(&pan_scale, 10.0, 0.0) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      pan_scale.domain_min != unchanged_min ||
      pan_scale.domain_max != unchanged_max)
    return 19;

  pan_scale.type = PLAINROOT_GRAPH_SCALE_LOG10;
  pan_scale.domain_min = 1.0;
  pan_scale.domain_max = 100.0;
  if (plainroot_graph_scale_pan_v1(&pan_scale, 0.5) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(pan_scale.domain_min, 10.0) || !near(pan_scale.domain_max, 1000.0))
    return 20;
  if (plainroot_graph_scale_zoom_v1(&pan_scale, 100.0, 2.0) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(pan_scale.domain_min, 31.6227766016838) ||
      !near(pan_scale.domain_max, 316.227766016838))
    return 21;

  const double fit_values[] = {-2.0, 4.0, NAN};
  plainroot_graph_scale_v1 fit_scale = {sizeof(plainroot_graph_scale_v1),
                                        PLAINROOT_GRAPH_SCALE_LINEAR,
                                        0.0,
                                        1.0,
                                        0.0,
                                        100.0};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, fit_values, 3, 0.1, 0) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(fit_scale.domain_min, -2.6) || !near(fit_scale.domain_max, 4.6))
    return 22;

  const double positive_values[] = {2.0, 4.0};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, positive_values, 2, 0.0,
                                          1) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(fit_scale.domain_min, 0.0) || !near(fit_scale.domain_max, 4.0))
    return 23;

  const double constant_value[] = {5.0};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, constant_value, 1, 0.0,
                                          0) != PLAINROOT_GRAPH_RESULT_OK ||
      !near(fit_scale.domain_min, 4.0) || !near(fit_scale.domain_max, 6.0))
    return 24;

  const double linear_extremes[] = {-DBL_MAX, DBL_MAX};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, linear_extremes, 2, 0.0,
                                          0) != PLAINROOT_GRAPH_RESULT_OK ||
      fit_scale.domain_min != -DBL_MAX || fit_scale.domain_max != DBL_MAX)
    return 30;

  fit_scale.type = PLAINROOT_GRAPH_SCALE_LOG10;
  const double log_values[] = {-1.0, 1.0, 100.0, NAN};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, log_values, 4, 0.1, 0) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      !near(fit_scale.domain_min, pow(10.0, -0.2)) ||
      !near(fit_scale.domain_max, pow(10.0, 2.2)))
    return 25;

  const double old_fit_min = fit_scale.domain_min;
  const double old_fit_max = fit_scale.domain_max;
  const double invalid_log_values[] = {-2.0, 0.0, NAN};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, invalid_log_values, 3,
                                          0.1, 0) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      fit_scale.domain_min != old_fit_min ||
      fit_scale.domain_max != old_fit_max)
    return 26;
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, positive_values, 2, 0.0,
                                          1) !=
      PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT)
    return 27;

  fit_scale.domain_min = 7.0;
  fit_scale.domain_max = 8.0;
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, log_values, 4, 1.01, 0) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      fit_scale.domain_min != 7.0 || fit_scale.domain_max != 8.0)
    return 28;
  const double extreme_log_value[] = {DBL_MAX};
  if (plainroot_graph_scale_fit_values_v1(&fit_scale, extreme_log_value, 1, 0.0,
                                          0) != PLAINROOT_GRAPH_RESULT_OK ||
      !(fit_scale.domain_min > 0.0 &&
        fit_scale.domain_min < fit_scale.domain_max &&
        fit_scale.domain_max == DBL_MAX))
    return 29;

  return 0;
}
