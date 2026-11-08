# plainroot-graph

`plainroot-graph` is the renderer-independent graphing core for PlainrootDE.
Its versioned C API and thin C++ wrapper provide:

- Linear and base-10 logarithmic scales, inversion, fit-to-data domains, bounded
  ticks, and pan/zoom.
- Cartesian transforms, axis and grid geometry.
- Line, area, scatter, and bar layouts, with explicit gaps and stable datum IDs.
- Polar pie/donut sectors and geometry hit testing.

Inputs are borrowed for each call. The caller owns output geometry and chooses
how to draw and label it. Geometry and samples are bounded by the constants in
`graph.h`; the core does not allocate or retain application data while laying
out a graph.

It does not parse mathematical expressions, draw UI widgets, run Lua, or depend
on a rendering backend. The calculator owns expression evaluation and supplies
sampled points. UI adapters draw the resulting graph through Canvas2D and
`plainroot-render`. The sound visualizer remains on its specialized
performance-focused rendering path and is outside this graph project.

Declarative `*.graph.lua` specifications are provided by the companion
[`plainroot-graph-lua`](https://github.com/LineageWorks/plainroot-graph-lua)
adapter. It uses `plainroot-config` to load and validate bounded configuration
and maps it into the same graph model without adding Lua to this core library.

The [Plainroot Graph roadmap](https://github.com/LineageWorks/plainroot-docs/blob/main/plainroot-graph-roadmap.md)
defines the intended calculator, UI, and Lua integrations.

## Build and test

~~~sh
meson setup builddir --prefix=/usr/local
meson compile -C builddir
meson test -C builddir --print-errorlogs
meson install -C builddir
~~~

Applications can use the installed `plainroot-graph` pkg-config module and the
headers under `plainroot/graph/`.
