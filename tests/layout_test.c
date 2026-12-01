#include <plainroot/graph/graph.h>

#include <math.h>
#include <stddef.h>

static int near(double left, double right) { return fabs(left - right) < 1e-9; }

int main(void) {
  const plainroot_graph_cartesian_v1 transform = {
      sizeof(plainroot_graph_cartesian_v1),
      {sizeof(plainroot_graph_scale_v1), PLAINROOT_GRAPH_SCALE_LINEAR, 0.0,
       10.0, 0.0, 100.0},
      {sizeof(plainroot_graph_scale_v1), PLAINROOT_GRAPH_SCALE_LINEAR, 0.0,
       10.0, 100.0, 0.0},
  };

  plainroot_graph_geometry_v1 axes[2] = {0};
  uint32_t required = 0;
  if (plainroot_graph_cartesian_axes_v1(&transform, axes, 2, &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 2 || axes[0].type != PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE ||
      !near(axes[0].points[1], 100.0) ||
      axes[1].type != PLAINROOT_GRAPH_GEOMETRY_AXIS_LINE ||
      !near(axes[1].points[0], 0.0))
    return 1;

  const double x_ticks[] = {0.0, 5.0, 10.0, 20.0};
  const double y_ticks[] = {0.0, 5.0, 10.0};
  plainroot_graph_geometry_v1 grid[6] = {0};
  if (plainroot_graph_cartesian_grid_v1(&transform, x_ticks, 4, y_ticks, 3, 1,
                                        1, grid, 6, &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 6 || grid[0].type != PLAINROOT_GRAPH_GEOMETRY_GRID_LINE ||
      grid[0].datum_id != 0 || grid[0].next_datum_id != 1 ||
      !near(grid[0].points[0], 0.0) || !near(grid[0].points[1], 100.0) ||
      !near(grid[0].points[3], 0.0) || grid[5].next_datum_id != 2)
    return 2;

  plainroot_graph_geometry_v1 too_small_grid[1] = {{0}};
  too_small_grid[0].layer_id = 777;
  if (plainroot_graph_cartesian_grid_v1(&transform, x_ticks, 4, y_ticks, 3, 1,
                                        1, too_small_grid, 1, &required) !=
          PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 6 || too_small_grid[0].layer_id != 777)
    return 3;

  const plainroot_graph_sample_v1 line_samples[] = {
      {0.0, 0.0, 101, 1},
      {5.0, 5.0, 102, 1},
      {NAN, NAN, 103, 0},
      {10.0, 10.0, 104, 1},
  };
  const plainroot_graph_sample_v1 area_samples[] = {
      {0.0, 2.0, 201, 1},
      {10.0, 8.0, 202, 1},
  };
  const plainroot_graph_sample_v1 scatter_samples[] = {
      {5.0, 5.0, 301, 1},
  };
  const plainroot_graph_sample_v1 bar_samples[] = {
      {5.0, 8.0, 401, 1},
  };
  const plainroot_graph_layer_v1 layers[] = {
      {sizeof(plainroot_graph_layer_v1), PLAINROOT_GRAPH_LAYER_LINE, 1,
       line_samples, 4, 0.0, 0.0, 0.0},
      {sizeof(plainroot_graph_layer_v1), PLAINROOT_GRAPH_LAYER_AREA, 2,
       area_samples, 2, 5.0, 0.0, 0.0},
      {sizeof(plainroot_graph_layer_v1), PLAINROOT_GRAPH_LAYER_SCATTER, 3,
       scatter_samples, 1, 0.0, 0.0, 4.0},
      {sizeof(plainroot_graph_layer_v1), PLAINROOT_GRAPH_LAYER_BAR, 4,
       bar_samples, 1, 0.0, 2.0, 0.0},
  };

  if (plainroot_graph_cartesian_layout_v1(&transform, layers, 4, NULL, 0,
                                          &required) !=
          PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 5)
    return 4;

  plainroot_graph_geometry_v1 geometry[5] = {0};
  if (plainroot_graph_cartesian_layout_v1(&transform, layers, 4, geometry, 5,
                                          &required) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      required != 5)
    return 5;

  if (geometry[0].type != PLAINROOT_GRAPH_GEOMETRY_LINE_SEGMENT ||
      geometry[0].layer_id != 1 || geometry[0].datum_id != 101 ||
      geometry[0].next_datum_id != 102 || geometry[0].vertex_count != 2 ||
      !near(geometry[0].points[0], 0.0) ||
      !near(geometry[0].points[1], 100.0) ||
      !near(geometry[0].points[2], 50.0) || !near(geometry[0].points[3], 50.0))
    return 6;

  if (geometry[1].type != PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE ||
      geometry[2].type != PLAINROOT_GRAPH_GEOMETRY_AREA_TRIANGLE ||
      geometry[1].datum_id != 201 || geometry[1].next_datum_id != 202)
    return 7;

  if (geometry[3].type != PLAINROOT_GRAPH_GEOMETRY_SCATTER_POINT ||
      !near(geometry[3].points[0], 50.0) ||
      !near(geometry[3].points[1], 50.0) || !near(geometry[3].radius, 4.0))
    return 8;

  if (geometry[4].type != PLAINROOT_GRAPH_GEOMETRY_BAR_RECT ||
      !near(geometry[4].points[0], 40.0) ||
      !near(geometry[4].points[1], 20.0) ||
      !near(geometry[4].points[2], 60.0) || !near(geometry[4].points[3], 100.0))
    return 9;

  plainroot_graph_hit_result_v1 hit = {sizeof(hit), 99, 99, 99, 99, 99.0};
  if (plainroot_graph_hit_test_v1(geometry, 1, 25.0, 75.0, 0.1, &hit) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      hit.geometry_index != 0 || hit.layer_id != 1 || hit.datum_id != 101 ||
      hit.next_datum_id != 102 || !near(hit.distance, 0.0))
    return 10;

  plainroot_graph_geometry_v1 overlapping[2] = {geometry[0], geometry[0]};
  overlapping[1].layer_id = 8;
  if (plainroot_graph_hit_test_v1(overlapping, 2, 25.0, 75.0, 0.0, &hit) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      hit.geometry_index != 1 || hit.layer_id != 8)
    return 11;

  hit.geometry_index = 99;
  if (plainroot_graph_hit_test_v1(geometry, 1, 25.0, 75.0, 0.0, &hit) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      hit.geometry_index != 0)
    return 12;

  hit.geometry_index = 99;
  if (plainroot_graph_hit_test_v1(geometry, 1, 25.0, 90.0, 1.0, &hit) !=
          PLAINROOT_GRAPH_RESULT_NOT_FOUND ||
      hit.geometry_index != 99)
    return 13;

  const plainroot_graph_polar_slice_v1 slices[] = {
      {501, 1.0}, {502, 0.0}, {503, 3.0}};
  plainroot_graph_geometry_v1 sectors[2] = {0};
  if (plainroot_graph_polar_layout_v1(5, slices, 3, 50.0, 50.0, 20.0, 40.0,
                                      -1.5707963267948966, sectors, 2,
                                      &required) != PLAINROOT_GRAPH_RESULT_OK ||
      required != 2 || sectors[0].datum_id != 501 ||
      sectors[1].datum_id != 503 || !near(sectors[0].end_angle, 0.0) ||
      !near(sectors[1].end_angle - sectors[1].start_angle, 4.71238898038469))
    return 14;

  if (plainroot_graph_hit_test_v1(sectors, 2, 78.0, 22.0, 0.0, &hit) !=
          PLAINROOT_GRAPH_RESULT_OK ||
      hit.layer_id != 5 || hit.datum_id != 501)
    return 15;

  if (plainroot_graph_hit_test_v1(sectors, 2, 50.0, 50.0, 0.0, &hit) !=
      PLAINROOT_GRAPH_RESULT_NOT_FOUND)
    return 16;

  const plainroot_graph_polar_slice_v1 tiny_slice[] = {{501, 1}, {502, 1e-17}};
  if (plainroot_graph_polar_layout_v1(5, tiny_slice, 2, 0, 0, 0, 10, 0,
                                      NULL, 0, &required) != PLAINROOT_GRAPH_RESULT_BUFFER_TOO_SMALL ||
      required != 1 ||
      plainroot_graph_polar_layout_v1(5, tiny_slice, 2, 0, 0, 0, 10, 0,
                                      sectors, 1, &required) != PLAINROOT_GRAPH_RESULT_OK ||
      plainroot_graph_hit_test_v1(sectors, required, 0, 1, 0, &hit) != PLAINROOT_GRAPH_RESULT_OK ||
      hit.datum_id != 501)
    return 19;

  const plainroot_graph_polar_slice_v1 invalid_slices[] = {{1, -1.0}};
  sectors[0].layer_id = 777;
  if (plainroot_graph_polar_layout_v1(5, invalid_slices, 1, 50.0, 50.0, 0.0,
                                      40.0, 0.0, sectors, 2, &required) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      sectors[0].layer_id != 777)
    return 17;

  plainroot_graph_cartesian_v1 log_transform = transform;
  log_transform.y.type = PLAINROOT_GRAPH_SCALE_LOG10;
  log_transform.y.domain_min = 1.0;
  log_transform.y.domain_max = 10.0;
  const plainroot_graph_layer_v1 invalid_log_area = {
      sizeof(plainroot_graph_layer_v1),
      PLAINROOT_GRAPH_LAYER_AREA,
      10,
      area_samples,
      2,
      0.0,
      0.0,
      0.0};
  plainroot_graph_geometry_v1 untouched_geometry = {0};
  untouched_geometry.layer_id = 777;
  if (plainroot_graph_cartesian_layout_v1(&log_transform, &invalid_log_area, 1,
                                          &untouched_geometry, 1, &required) !=
          PLAINROOT_GRAPH_RESULT_INVALID_ARGUMENT ||
      required != 0 || untouched_geometry.layer_id != 777)
    return 18;

  return 0;
}
