// No-op stub of the libxlsxwriter API used by benchmark.cpp (headless benchmarking only).
#pragma once
typedef struct { int d; } lxw_workbook; typedef struct { int d; } lxw_worksheet; typedef struct { int d; } lxw_format;
typedef struct { int d; } lxw_chart_series; typedef struct { int d; } lxw_axis;
typedef struct { lxw_axis* x_axis; lxw_axis* y_axis; } lxw_chart;
typedef unsigned lxw_row_t; typedef unsigned short lxw_col_t;
enum { LXW_CHART_LINE = 1, LXW_CHART_SCATTER_STRAIGHT = 2, LXW_CHART_SCATTER = 3 };
static inline lxw_workbook* workbook_new(const char*) { return nullptr; }
static inline lxw_worksheet* workbook_add_worksheet(lxw_workbook*, const char*) { return nullptr; }
static inline lxw_format* workbook_add_format(lxw_workbook*) { return nullptr; }
static inline void format_set_bold(lxw_format*) {}
static inline int worksheet_write_string(lxw_worksheet*, lxw_row_t, lxw_col_t, const char*, lxw_format*) { return 0; }
static inline int worksheet_write_number(lxw_worksheet*, lxw_row_t, lxw_col_t, double, lxw_format*) { return 0; }
static inline lxw_chart* workbook_add_chart(lxw_workbook*, int) { static lxw_axis a; static lxw_chart c{&a,&a}; return &c; }
static inline lxw_chart_series* chart_add_series(lxw_chart*, const char*, const char*) { return nullptr; }
static inline void chart_series_set_name(lxw_chart_series*, const char*) {}
static inline void chart_title_set_name(lxw_chart*, const char*) {}
static inline void chart_axis_set_name(lxw_axis*, const char*) {}
static inline int worksheet_insert_chart(lxw_worksheet*, lxw_row_t, lxw_col_t, lxw_chart*) { return 0; }
static inline int workbook_close(lxw_workbook*) { return 0; }
