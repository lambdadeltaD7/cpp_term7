#include <gtk/gtk.h>

#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

#include "gui_params.h"
#include "methods.h"


using vec = std::vector<double>;

std::vector<vec> points;
std::vector<vec> poly;
vec p1;
vec p2;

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


void draw_rect
(
    cairo_t *cr,
    int w, int h,
    double offset_frac
)
{
    int x1 = w * offset_frac;
    int y1 = h * (1 - offset_frac);
    int x2 = w * (1 - offset_frac);
    int y2 = h * offset_frac;

    cairo_move_to(cr, x1, y1);
    cairo_line_to(cr, x1, y2);

    cairo_move_to(cr, x1, y2);
    cairo_line_to(cr, x2, y2);

    cairo_move_to(cr, x2, y2);
    cairo_line_to(cr, x2, y1);

    cairo_move_to(cr, x2, y1);
    cairo_line_to(cr, x1, y1);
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

    if (current_points.size() <= 1)
    {
        return FALSE;
    }

    int w = gtk_widget_get_allocated_width(widget);
    int h = gtk_widget_get_allocated_height(widget);

    double offset_frac = 0.15;
    draw_rect(cr, w, h, offset_frac);

    int x;
    int y;
    int radius = 5;

    for (std::size_t i = 0; i + 1 < current_points.size(); ++i)
    {
        x = (current_points[i][0] - p1[0]) * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;

        y = (current_points[i][1] - p1[1]) * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;

        cairo_move_to(cr, x, y);

        x = (current_points[i + 1][0] - p1[0]) * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;

        y = (current_points[i + 1][1] - p1[1]) * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;

        cairo_line_to(cr, x, y);
    }

    cairo_stroke(cr);

    for (const vec& point : current_points)
    {
        x = (point[0] - p1[0]) * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;

        y = (point[1] - p1[1]) * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;

        cairo_move_to(cr, x, y);

        cairo_arc(cr, x, y, radius, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 1.0, 0.0, 0.0);
        cairo_fill(cr);
    }

    cairo_stroke(cr);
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

    double offset_frac = 0.15;
    draw_rect(cr, w, h, offset_frac);

    const std::size_t n = current_poly.size();
    int x;
    int y;

    for (std::size_t i = 0; i < n; ++i)
    {
        x = (current_poly[i][0] - p1[0]) * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;
        y = (current_poly[i][1] - p1[1]) * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;
        cairo_move_to(cr, x, y);

        x = (current_poly[(i + 1) % n][0] - p1[0])
                * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;
        y = (current_poly[(i + 1) % n][1] - p1[1])
                * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;
        cairo_line_to(cr, x, y);
    }

    cairo_stroke(cr);

    int radius = 5;
    for (std::size_t i = 0; i < n; ++i)
    {
        x = (current_poly[i][0] - p1[0]) * (w * (1 - 2 * offset_frac))
                / (p2[0] - p1[0]) + w * offset_frac;
        y = (current_poly[i][1] - p1[1]) * (h * (1 - 2 * offset_frac))
                / (p2[1] - p1[1]) + h * offset_frac;

        cairo_move_to(cr, x, y);

        cairo_arc(cr, x, y, radius, 0, 2 * M_PI);
        cairo_set_source_rgb(cr, 1.0, 0.0, 0.0);
        cairo_fill(cr);
    }

    cairo_stroke(cr);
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
        params.deform_poly.gamma,
        params.deform_poly.vertex_dist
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


int main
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
