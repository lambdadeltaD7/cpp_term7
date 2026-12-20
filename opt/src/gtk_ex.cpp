#include <gtk/gtk.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <mutex>
#include <random>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "gui.h"
#include "gui_params.h"
#include "methods.h"


using vec = std::vector<double>;

std::vector<vec> points;
std::vector<vec> poly;
vec p1;
vec p2;
Func* plot_function = nullptr;
std::shared_ptr<Rect> plot_domain;

GtkWidget* area_pointer = nullptr;
std::mutex state_mutex;
std::atomic<bool> stop_requested{false};
std::thread worker_thread;


void sleep_interruptible(std::size_t milliseconds)
{
    const auto deadline = std::chrono::steady_clock::now() +
        std::chrono::milliseconds(milliseconds);

    while (!stop_requested)
    {
        const auto now = std::chrono::steady_clock::now();
        if (now >= deadline)
        {
            break;
        }

        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
            deadline - now
        ).count();
        std::this_thread::sleep_for(
            std::chrono::milliseconds(remaining < 10 ? remaining : 10)
        );
    }
}


constexpr double kPlotMargin = 0.15;


double map_x(double value, int width)
{
    return (value - p1[0]) * (width * (1 - 2 * kPlotMargin))
            / (p2[0] - p1[0]) + width * kPlotMargin;
}


double map_y(double value, int height)
{
    return (value - p1[1]) * (height * (1 - 2 * kPlotMargin))
            / (p2[1] - p1[1]) + height * kPlotMargin;
}


void draw_rect
(
    cairo_t *cr,
    int w, int h,
    double offset_frac
)
{
    double x1 = w * offset_frac;
    double y1 = h * offset_frac;
    double x2 = w * (1 - offset_frac);
    double y2 = h * (1 - offset_frac);

    cairo_rectangle(cr, x1, y1, x2 - x1, y2 - y1);
    cairo_stroke(cr);
}


std::vector<double> make_ticks(double lower, double upper, int target_count = 5)
{
    std::vector<double> ticks;
    const double range = upper - lower;
    if (!(range > 0.0) || !std::isfinite(range))
    {
        return ticks;
    }

    const double rough = range / target_count;
    const double magnitude = std::pow(10.0, std::floor(std::log10(rough)));
    const double normalized = rough / magnitude;

    double multiplier = 10.0;
    if (normalized <= 1.5)
    {
        multiplier = 1.0;
    }
    else if (normalized <= 3.0)
    {
        multiplier = 2.0;
    }
    else if (normalized <= 7.0)
    {
        multiplier = 5.0;
    }

    const double step = multiplier * magnitude;
    const double first = std::ceil((lower - step * 1e-9) / step) * step;

    for (double value = first; value <= upper + step * 1e-9; value += step)
    {
        const double tick = std::abs(value) < step * 1e-9 ? 0.0 : value;
        ticks.push_back(tick);

        if (ticks.size() > 100)
        {
            break;
        }
    }

    return ticks;
}


std::string format_tick(double value, double step)
{
    if (std::abs(value) < step * 1e-9)
    {
        return "0";
    }

    std::ostringstream out;
    out << std::setprecision(6) << value;
    return out.str();
}


void hsv_to_rgb
(
    double hue,
    double saturation,
    double value,
    double& red,
    double& green,
    double& blue
)
{
    hue = std::fmod(hue, 360.0);
    if (hue < 0.0)
    {
        hue += 360.0;
    }

    const double chroma = value * saturation;
    const double x = chroma *
        (1.0 - std::abs(std::fmod(hue / 60.0, 2.0) - 1.0));
    const double m = value - chroma;

    double r = 0.0;
    double g = 0.0;
    double b = 0.0;

    if (hue < 60.0)
    {
        r = chroma;
        g = x;
    }
    else if (hue < 120.0)
    {
        r = x;
        g = chroma;
    }
    else if (hue < 180.0)
    {
        g = chroma;
        b = x;
    }
    else if (hue < 240.0)
    {
        g = x;
        b = chroma;
    }
    else if (hue < 300.0)
    {
        r = x;
        b = chroma;
    }
    else
    {
        r = chroma;
        b = x;
    }

    red = r + m;
    green = g + m;
    blue = b + m;
}


std::string format_colorbar_value(double value, double step)
{
    if (std::abs(value) < step * 1e-9)
    {
        return "0";
    }

    std::ostringstream out;
    out << std::setprecision(4) << value;
    return out.str();
}


void draw_colorbar
(
    cairo_t* cr,
    int w,
    int h,
    double min_value,
    double max_value
)
{
    const double x2 = w * (1 - kPlotMargin);
    const double y_top = h * kPlotMargin;
    const double y_bottom = h * (1 - kPlotMargin);
    const double plot_height = y_bottom - y_top;
    const double right_margin = w * kPlotMargin;

    if (plot_height <= 0.0)
    {
        return;
    }

    const double bar_width = std::min(
        18.0,
        std::max(8.0, right_margin * 0.15)
    );
    const double bar_x = x2 + std::max(8.0, right_margin * 0.12);
    const double range = max_value - min_value;
    const int segments = 128;

    cairo_save(cr);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);

    if (range > 0.0)
    {
        for (int i = 0; i < segments; ++i)
        {
            const double normalized =
                (static_cast<double>(i) + 0.5) / segments;
            double red = 0.0;
            double green = 0.0;
            double blue = 0.0;
            hsv_to_rgb(
                (1.0 - normalized) * 240.0,
                1.0,
                1.0,
                red,
                green,
                blue
            );

            const double segment_height = plot_height / segments;
            const double y = y_bottom - (i + 1) * segment_height;

            cairo_set_source_rgb(cr, red, green, blue);
            cairo_rectangle(
                cr,
                bar_x,
                y,
                bar_width,
                segment_height + 0.5
            );
            cairo_fill(cr);
        }
    }
    else
    {
        double red = 0.0;
        double green = 0.0;
        double blue = 0.0;
        hsv_to_rgb(120.0, 1.0, 1.0, red, green, blue);
        cairo_set_source_rgb(cr, red, green, blue);
        cairo_rectangle(cr, bar_x, y_top, bar_width, plot_height);
        cairo_fill(cr);
    }

    cairo_set_antialias(cr, CAIRO_ANTIALIAS_DEFAULT);
    cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
    cairo_set_line_width(cr, 1.0);
    cairo_rectangle(cr, bar_x, y_top, bar_width, plot_height);
    cairo_stroke(cr);

    cairo_select_font_face(
        cr,
        "Sans",
        CAIRO_FONT_SLANT_NORMAL,
        CAIRO_FONT_WEIGHT_NORMAL
    );
    cairo_set_font_size(cr, 10.0);

    const int tick_intervals = range > 0.0 ? 4 : 1;
    const double step = range > 0.0 ? range / tick_intervals : 1.0;

    for (int i = 0; i <= tick_intervals; ++i)
    {
        const double fraction =
            static_cast<double>(i) / tick_intervals;
        const double y = y_bottom - fraction * plot_height;
        const double value = min_value + fraction * range;
        const std::string text = format_colorbar_value(value, step);

        cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
        cairo_move_to(cr, bar_x + bar_width, y);
        cairo_line_to(cr, bar_x + bar_width + 4.0, y);
        cairo_stroke(cr);

        cairo_text_extents_t extents;
        cairo_text_extents(cr, text.c_str(), &extents);
        cairo_move_to(
            cr,
            bar_x + bar_width + 7.0 - extents.x_bearing,
            y - extents.height / 2.0 - extents.y_bearing
        );
        cairo_show_text(cr, text.c_str());
    }

    cairo_restore(cr);
}


void draw_heatmap(cairo_t* cr, int w, int h)
{
    if (plot_function == nullptr || !plot_domain)
    {
        return;
    }

    if (p1.size() < 2 || p2.size() < 2 ||
        p1[0] == p2[0] || p1[1] == p2[1])
    {
        return;
    }

    const double x1 = w * kPlotMargin;
    const double x2 = w * (1 - kPlotMargin);
    const double y_top = h * kPlotMargin;
    const double y_bottom = h * (1 - kPlotMargin);
    const double plot_width = x2 - x1;
    const double plot_height = y_bottom - y_top;

    if (plot_width <= 0.0 || plot_height <= 0.0)
    {
        return;
    }

    constexpr double kChunkPixels = 8.0;
    const int cols = std::max(
        1,
        std::min(120, static_cast<int>(std::ceil(plot_width / kChunkPixels)))
    );
    const int rows = std::max(
        1,
        std::min(120, static_cast<int>(std::ceil(plot_height / kChunkPixels)))
    );

    const double domain_width = p2[0] - p1[0];
    const double domain_height = p2[1] - p1[1];
    const double cell_width = plot_width / cols;
    const double cell_height = plot_height / rows;

    std::vector<double> values(static_cast<std::size_t>(cols * rows));
    double min_value = std::numeric_limits<double>::infinity();
    double max_value = -std::numeric_limits<double>::infinity();

    for (int row = 0; row < rows; ++row)
    {
        const double y = p1[1] +
            (row + 0.5) * domain_height / rows;

        for (int col = 0; col < cols; ++col)
        {
            const double x = p1[0] +
                (col + 0.5) * domain_width / cols;
            const double value = (*plot_function)(vec{x, y});
            const std::size_t index =
                static_cast<std::size_t>(row * cols + col);

            values[index] = value;
            min_value = std::min(min_value, value);
            max_value = std::max(max_value, value);
        }
    }

    const double range = max_value - min_value;
    constexpr double kHeatmapOpacity = 0.35;

    cairo_save(cr);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
    cairo_rectangle(cr, x1, y_top, plot_width, plot_height);
    cairo_clip(cr);

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            const std::size_t index =
                static_cast<std::size_t>(row * cols + col);
            const double normalized = range > 0.0
                ? (values[index] - min_value) / range
                : 0.5;

            double red = 0.0;
            double green = 0.0;
            double blue = 0.0;
            hsv_to_rgb(
                (1.0 - normalized) * 240.0,
                1.0,
                1.0,
                red,
                green,
                blue
            );

            cairo_set_source_rgba(cr, red, green, blue, kHeatmapOpacity);
            cairo_rectangle(
                cr,
                x1 + col * cell_width,
                y_top + row * cell_height,
                cell_width,
                cell_height
            );
            cairo_fill(cr);
        }
    }

    cairo_restore(cr);

    draw_colorbar(cr, w, h, min_value, max_value);
}


void draw_axes_and_ticks(cairo_t* cr, int w, int h)
{
    draw_heatmap(cr, w, h);
    draw_rect(cr, w, h, kPlotMargin);

    const double x1 = w * kPlotMargin;
    const double x2 = w * (1 - kPlotMargin);
    const double y_top = h * kPlotMargin;
    const double y_bottom = h * (1 - kPlotMargin);

    cairo_save(cr);
    cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);

    cairo_set_line_width(cr, 1.5);
    cairo_move_to(cr, x2, y_top);
    cairo_line_to(cr, x1, y_top);
    cairo_line_to(cr, x1, y_bottom);
    cairo_stroke(cr);

    cairo_set_line_width(cr, 1.0);
    cairo_select_font_face(
        cr,
        "Sans",
        CAIRO_FONT_SLANT_NORMAL,
        CAIRO_FONT_WEIGHT_NORMAL
    );
    cairo_set_font_size(cr, 11.0);

    const std::vector<double> x_ticks = make_ticks(p1[0], p2[0]);
    const double x_step = x_ticks.size() > 1
        ? x_ticks[1] - x_ticks[0]
        : (p2[0] - p1[0]);

    for (const double tick : x_ticks)
    {
        const double x = map_x(tick, w);
        cairo_move_to(cr, x, y_top);
        cairo_line_to(cr, x, y_top - 5.0);
        cairo_stroke(cr);

        const std::string text = format_tick(tick, x_step);
        cairo_text_extents_t extents;
        cairo_text_extents(cr, text.c_str(), &extents);
        cairo_move_to(
            cr,
            x - extents.width / 2.0 - extents.x_bearing,
            y_top - 8.0 - extents.height - extents.y_bearing
        );
        cairo_show_text(cr, text.c_str());
    }

    const std::vector<double> y_ticks = make_ticks(p1[1], p2[1]);
    const double y_step = y_ticks.size() > 1
        ? y_ticks[1] - y_ticks[0]
        : (p2[1] - p1[1]);

    for (const double tick : y_ticks)
    {
        const double y = map_y(tick, h);
        cairo_move_to(cr, x1 - 5.0, y);
        cairo_line_to(cr, x1, y);
        cairo_stroke(cr);

        const std::string text = format_tick(tick, y_step);
        cairo_text_extents_t extents;
        cairo_text_extents(cr, text.c_str(), &extents);
        cairo_move_to(
            cr,
            x1 - 8.0 - extents.width - extents.x_bearing,
            y - extents.height / 2.0 - extents.y_bearing
        );
        cairo_show_text(cr, text.c_str());
    }

    cairo_restore(cr);
}


void draw_extrema(cairo_t* cr, int w, int h)
{
    if (plot_function == nullptr || !plot_domain)
    {
        return;
    }

    vec extremum = plot_function->find_min(*plot_domain);
    if (extremum.size() < 2)
    {
        return;
    }

    const vec lower = plot_domain->lower();
    const vec upper = plot_domain->upper();
    for (std::size_t i = 0;
         i < extremum.size() && i < lower.size() && i < upper.size();
         ++i)
    {
        extremum[i] = std::max(lower[i], std::min(upper[i], extremum[i]));
    }

    const double x = map_x(extremum[0], w);
    const double y = map_y(extremum[1], h);
    const double radius = 6.0;

    cairo_save(cr);
    cairo_set_source_rgb(cr, 0.0, 0.8, 0.0);
    cairo_arc(cr, x, y, radius, 0, 2 * M_PI);
    cairo_fill(cr);
    cairo_restore(cr);
}


gboolean draw_rand
(
    GtkWidget *widget,
    cairo_t *cr,
    [[maybe_unused]] gpointer data
)
{
    std::vector<vec> current_points;
    {
        std::lock_guard<std::mutex> lock(state_mutex);
        current_points = points;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);

    draw_axes_and_ticks(cr, w, h);

    if (current_points.size() > 1)
    {
        cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
        for (std::size_t i = 0; i + 1 < current_points.size(); ++i)
        {
            cairo_move_to(
                cr,
                map_x(current_points[i][0], w),
                map_y(current_points[i][1], h)
            );
            cairo_line_to(
                cr,
                map_x(current_points[i + 1][0], w),
                map_y(current_points[i + 1][1], h)
            );
        }
        cairo_stroke(cr);
    }

    int radius = 5;
    for (const vec& point : current_points)
    {
        const double x = map_x(point[0], w);
        const double y = map_y(point[1], h);

        cairo_move_to(cr, x, y);
        cairo_arc(cr, x, y, radius, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 1.0, 0.0, 0.0);
        cairo_fill(cr);
    }

    draw_extrema(cr, w, h);
    return FALSE;
}


gboolean draw_deform
(
    GtkWidget *widget,
    cairo_t *cr,
    [[maybe_unused]] gpointer data
)
{
    std::vector<vec> current_poly;
    {
        std::lock_guard<std::mutex> lock(state_mutex);
        current_poly = poly;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);

    draw_axes_and_ticks(cr, w, h);

    const std::size_t n = current_poly.size();

    cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
    for (std::size_t i = 0; i < n; ++i)
    {
        cairo_move_to(
            cr,
            map_x(current_poly[i][0], w),
            map_y(current_poly[i][1], h)
        );
        cairo_line_to(
            cr,
            map_x(current_poly[(i + 1) % n][0], w),
            map_y(current_poly[(i + 1) % n][1], h)
        );
    }
    cairo_stroke(cr);

    int radius = 5;
    for (std::size_t i = 0; i < n; ++i)
    {
        const double x = map_x(current_poly[i][0], w);
        const double y = map_y(current_poly[i][1], h);

        cairo_move_to(cr, x, y);
        cairo_arc(cr, x, y, radius, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 1.0, 0.0, 0.0);
        cairo_fill(cr);
    }

    draw_extrema(cr, w, h);
    return FALSE;
}


void gui_worker(OptimizationParams params)
{
    OptimizationContext context;
    context.domain = params.domain;
    context.function = params.function;

    if (params.method == MethodKind::RandomSearch)
    {
        std::mt19937 generator(params.random_search.seed);
        RandomSearch method(
            params.random_search.max_iterations,
            generator
        );
        method.setup_optimization(context);

        while (!method.is_done() && !stop_requested)
        {
            method.optimization_step();

            if (method.is_updated())
            {
                {
                    std::lock_guard<std::mutex> lock(state_mutex);
                    points.push_back(method.get_search_res().point);
                }

                if (!stop_requested)
                {
                    gtk_widget_queue_draw(GTK_WIDGET(area_pointer));
                    sleep_interruptible(params.random_search.sleep_ms);
                }
            }
        }

        std::cout << '\n' << method.get_search_res() << '\n';
        return;
    }

    DeformPoly method(
        params.deform_poly.max_iterations,
        params.deform_poly.alpha,
        params.deform_poly.beta,
        params.deform_poly.gamma
    );
    method.setup_optimization(context);

    while (!method.is_done() && !stop_requested)
    {
        method.optimization_step();

        {
            std::lock_guard<std::mutex> lock(state_mutex);
            poly = method.get_poly();
        }

        if (!stop_requested)
        {
            gtk_widget_queue_draw(GTK_WIDGET(area_pointer));
            sleep_interruptible(params.deform_poly.sleep_ms);
        }
    }

    std::cout << '\n' << method.get_search_res() << '\n';
}


gboolean on_window_delete(
    [[maybe_unused]] GtkWidget* widget,
    [[maybe_unused]] GdkEvent* event,
    [[maybe_unused]] gpointer data
)
{
    stop_requested = true;
    if (worker_thread.joinable())
    {
        worker_thread.join();
    }
    area_pointer = nullptr;
    return FALSE;
}


void activate(
    GtkApplication* app,
    [[maybe_unused]] gpointer user_data
)
{
    GtkWidget* window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Optimization");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);

    GtkWidget* area = gtk_drawing_area_new();
    area_pointer = area;

    gtk_container_add(GTK_CONTAINER(window), area);
    gtk_widget_show_all(window);

    const auto params = get_params_gui(GTK_WINDOW(window));
    if (!params || !params->domain || params->function == nullptr)
    {
        area_pointer = nullptr;
        gtk_widget_destroy(window);
        g_application_quit(G_APPLICATION(app));
        return;
    }

    const vec lower = params->domain->lower();
    const vec upper = params->domain->upper();
    if (lower.size() < 2 || upper.size() < 2)
    {
        area_pointer = nullptr;
        gtk_widget_destroy(window);
        g_application_quit(G_APPLICATION(app));
        return;
    }

    p1 = lower;
    p2 = upper;
    plot_function = params->function;
    plot_domain = params->domain;
    {
        std::lock_guard<std::mutex> lock(state_mutex);
        points.clear();
        poly.clear();
    }
    stop_requested = false;

    if (params->method == MethodKind::RandomSearch)
    {
        g_signal_connect(
            area,
            "draw",
            G_CALLBACK(draw_rand),
            nullptr
        );
    }
    else
    {
        g_signal_connect(
            area,
            "draw",
            G_CALLBACK(draw_deform),
            nullptr
        );
    }

    g_signal_connect(
        window,
        "delete-event",
        G_CALLBACK(on_window_delete),
        nullptr
    );

    worker_thread = std::thread(gui_worker, *params);
}


int run_gui
(
    int argc,
    char **argv
)
{
    GtkApplication *app;

    app = gtk_application_new(
        nullptr,
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(
        app,
        "activate",
        G_CALLBACK(activate),
        nullptr
    );

    const int status = g_application_run(
        G_APPLICATION(app),
        argc,
        argv
    );

    if (worker_thread.joinable())
    {
        worker_thread.join();
    }

    g_object_unref(app);

    return status;
}
