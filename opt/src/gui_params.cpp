#include "gui_params.h"

#include <gtk/gtk.h>

#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "param_utils.h"


namespace
{

constexpr int kPageBorders = 0;
constexpr int kPageFunction = 1;
constexpr int kPageMethod = 2;
constexpr int kPageParams = 3;
constexpr int kPageCount = 4;

const char* const kPageNames[kPageCount] = {
    "borders",
    "function",
    "method",
    "params"
};


struct GuiWizard
{
    GtkWidget* dialog = nullptr;
    GtkWidget* stack = nullptr;
    GtkWidget* error_label = nullptr;
    GtkWidget* back_button = nullptr;
    GtkWidget* next_button = nullptr;

    GtkWidget* first_entries[2] = {};
    GtkWidget* second_entries[2] = {};

    std::vector<GtkWidget*> function_checks;
    GtkWidget* method_combo = nullptr;
    GtkWidget* params_stack = nullptr;

    GtkWidget* random_iterations_entry = nullptr;
    GtkWidget* random_seed_entry = nullptr;
    GtkWidget* random_sleep_entry = nullptr;

    GtkWidget* deform_iterations_entry = nullptr;
    GtkWidget* alpha_entry = nullptr;
    GtkWidget* beta_entry = nullptr;
    GtkWidget* gamma_entry = nullptr;
    GtkWidget* vertex_dist_entry = nullptr;
    GtkWidget* deform_sleep_entry = nullptr;

    std::vector<Func*> matches;
    int page = kPageBorders;
    OptimizationParams params;
};


std::string double_text(double value)
{
    std::ostringstream out;
    out << value;
    return out.str();
}


std::string entry_text(GtkWidget* entry)
{
    return param_utils::trim(gtk_entry_get_text(GTK_ENTRY(entry)));
}


void set_error(GuiWizard* wizard, const std::string& message)
{
    gtk_label_set_text(GTK_LABEL(wizard->error_label), message.c_str());
}


void update_buttons(GuiWizard* wizard)
{
    gtk_widget_set_sensitive(
        wizard->back_button,
        wizard->page > kPageBorders
    );

    gtk_button_set_label(
        GTK_BUTTON(wizard->next_button),
        wizard->page == kPageParams ? "Finish" : "Next"
    );
}


void show_page(GuiWizard* wizard, int page)
{
    wizard->page = page;
    gtk_stack_set_visible_child_name(
        GTK_STACK(wizard->stack),
        kPageNames[page]
    );
    set_error(wizard, "");
    update_buttons(wizard);
}


GtkWidget* make_page()
{
    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 16);
    return box;
}


GtkWidget* make_title(const char* text)
{
    GtkWidget* label = gtk_label_new(nullptr);
    const std::string markup =
        std::string("<b>") + text + "</b>";
    gtk_label_set_markup(GTK_LABEL(label), markup.c_str());
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    return label;
}


GtkWidget* make_hint(const char* text)
{
    GtkWidget* label = gtk_label_new(text);
    gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    return label;
}


GtkWidget* make_entry(const char* placeholder)
{
    GtkWidget* entry = gtk_entry_new();
    if (placeholder != nullptr)
    {
        gtk_entry_set_placeholder_text(GTK_ENTRY(entry), placeholder);
    }
    gtk_widget_set_hexpand(entry, TRUE);
    return entry;
}


GtkWidget* make_grid()
{
    GtkWidget* grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 8);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 12);
    return grid;
}


void add_grid_row(
    GtkWidget* grid,
    int row,
    const std::string& label_text,
    GtkWidget* entry
)
{
    GtkWidget* label = gtk_label_new(label_text.c_str());
    gtk_widget_set_halign(label, GTK_ALIGN_START);
    gtk_grid_attach(GTK_GRID(grid), label, 0, row, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), entry, 1, row, 1, 1);
}


GtkWidget* make_borders_page(GuiWizard* wizard)
{
    GtkWidget* page = make_page();
    gtk_box_pack_start(
        GTK_BOX(page),
        make_title("Step 1: Borders"),
        FALSE,
        FALSE,
        0
    );
    gtk_box_pack_start(
        GTK_BOX(page),
        make_hint(
            "Enter two 2D points. Each coordinate of the two points "
            "must differ; the bounds are normalized automatically."
        ),
        FALSE,
        FALSE,
        0
    );

    GtkWidget* grid = make_grid();

    wizard->first_entries[0] = make_entry("x");
    wizard->first_entries[1] = make_entry("y");
    wizard->second_entries[0] = make_entry("x");
    wizard->second_entries[1] = make_entry("y");

    add_grid_row(grid, 0, "First point x:", wizard->first_entries[0]);
    add_grid_row(grid, 1, "First point y:", wizard->first_entries[1]);
    add_grid_row(grid, 2, "Second point x:", wizard->second_entries[0]);
    add_grid_row(grid, 3, "Second point y:", wizard->second_entries[1]);

    gtk_box_pack_start(GTK_BOX(page), grid, FALSE, FALSE, 0);
    return page;
}


void on_function_toggled(GtkToggleButton* button, gpointer data)
{
    if (!gtk_toggle_button_get_active(button))
    {
        return;
    }

    GuiWizard* wizard = static_cast<GuiWizard*>(data);
    for (GtkWidget* check : wizard->function_checks)
    {
        if (GTK_WIDGET(check) == GTK_WIDGET(button))
        {
            continue;
        }

        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(check)))
        {
            gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(check), FALSE);
        }
    }
}


GtkWidget* make_function_page(GuiWizard* wizard)
{
    GtkWidget* page = make_page();
    gtk_box_pack_start(
        GTK_BOX(page),
        make_title("Step 2: Function"),
        FALSE,
        FALSE,
        0
    );
    gtk_box_pack_start(
        GTK_BOX(page),
        make_hint("Check one function with dimension 2."),
        FALSE,
        FALSE,
        0
    );

    GtkWidget* scrolled = gtk_scrolled_window_new(nullptr, nullptr);
    gtk_scrolled_window_set_policy(
        GTK_SCROLLED_WINDOW(scrolled),
        GTK_POLICY_AUTOMATIC,
        GTK_POLICY_AUTOMATIC
    );
    gtk_scrolled_window_set_shadow_type(
        GTK_SCROLLED_WINDOW(scrolled),
        GTK_SHADOW_IN
    );
    gtk_widget_set_size_request(scrolled, 400, 180);

    GtkWidget* list = gtk_list_box_new();
    gtk_list_box_set_selection_mode(GTK_LIST_BOX(list), GTK_SELECTION_NONE);

    for (Func* function : wizard->matches)
    {
        GtkWidget* row = gtk_list_box_row_new();
        gtk_list_box_row_set_activatable(GTK_LIST_BOX_ROW(row), FALSE);

        GtkWidget* check = gtk_check_button_new_with_label(
            function->to_str().c_str()
        );
        GtkWidget* label = gtk_bin_get_child(GTK_BIN(check));
        if (GTK_IS_LABEL(label))
        {
            gtk_label_set_line_wrap(GTK_LABEL(label), TRUE);
            gtk_label_set_xalign(GTK_LABEL(label), 0.0f);
        }
        gtk_widget_set_margin_start(check, 8);
        gtk_widget_set_margin_end(check, 8);
        gtk_widget_set_margin_top(check, 6);
        gtk_widget_set_margin_bottom(check, 6);

        gtk_container_add(GTK_CONTAINER(row), check);
        gtk_container_add(GTK_CONTAINER(list), row);
        wizard->function_checks.push_back(check);

        g_signal_connect(
            check,
            "toggled",
            G_CALLBACK(on_function_toggled),
            wizard
        );
    }

    gtk_container_add(GTK_CONTAINER(scrolled), list);
    gtk_box_pack_start(GTK_BOX(page), scrolled, TRUE, TRUE, 0);

    return page;
}


GtkWidget* make_method_page(GuiWizard* wizard)
{
    GtkWidget* page = make_page();
    gtk_box_pack_start(
        GTK_BOX(page),
        make_title("Step 3: Method"),
        FALSE,
        FALSE,
        0
    );

    wizard->method_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(wizard->method_combo),
        "Random search"
    );
    gtk_combo_box_text_append_text(
        GTK_COMBO_BOX_TEXT(wizard->method_combo),
        "Deformable polyhedron"
    );
    gtk_box_pack_start(
        GTK_BOX(page),
        wizard->method_combo,
        FALSE,
        FALSE,
        0
    );

    return page;
}


GtkWidget* make_random_params_page(GuiWizard* wizard)
{
    GtkWidget* page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    GtkWidget* grid = make_grid();

    wizard->random_iterations_entry = make_entry(
        std::to_string(param_utils::kDefaultRandomIterations).c_str()
    );
    wizard->random_seed_entry = make_entry("blank = random");
    wizard->random_sleep_entry = make_entry(
        std::to_string(param_utils::kDefaultRandomSleepMs).c_str()
    );

    add_grid_row(
        grid,
        0,
        "Maximum iterations (default: " +
            std::to_string(param_utils::kDefaultRandomIterations) + "):",
        wizard->random_iterations_entry
    );
    add_grid_row(
        grid,
        1,
        "Random seed (blank = random):",
        wizard->random_seed_entry
    );
    add_grid_row(
        grid,
        2,
        "Sleep duration in ms (default: " +
            std::to_string(param_utils::kDefaultRandomSleepMs) + "):",
        wizard->random_sleep_entry
    );

    gtk_box_pack_start(GTK_BOX(page), grid, FALSE, FALSE, 0);
    return page;
}


GtkWidget* make_deform_params_page(GuiWizard* wizard)
{
    GtkWidget* page = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget* grid = make_grid();

    wizard->deform_iterations_entry = make_entry(
        std::to_string(param_utils::kDefaultDeformIterations).c_str()
    );
    wizard->alpha_entry = make_entry(
        double_text(param_utils::kDefaultAlpha).c_str()
    );
    wizard->beta_entry = make_entry(
        double_text(param_utils::kDefaultBeta).c_str()
    );
    wizard->gamma_entry = make_entry(
        double_text(param_utils::kDefaultGamma).c_str()
    );
    wizard->vertex_dist_entry = make_entry(
        double_text(param_utils::kDefaultVertexDist).c_str()
    );
    wizard->deform_sleep_entry = make_entry(
        std::to_string(param_utils::kDefaultDeformSleepMs).c_str()
    );

    add_grid_row(
        grid,
        0,
        "Maximum iterations (default: " +
            std::to_string(param_utils::kDefaultDeformIterations) + "):",
        wizard->deform_iterations_entry
    );
    add_grid_row(
        grid,
        1,
        "alpha > 0 (default: " +
            double_text(param_utils::kDefaultAlpha) + "):",
        wizard->alpha_entry
    );
    add_grid_row(
        grid,
        2,
        "0 < beta < 1 (default: " +
            double_text(param_utils::kDefaultBeta) + "):",
        wizard->beta_entry
    );
    add_grid_row(
        grid,
        3,
        "gamma > 1 (default: " +
            double_text(param_utils::kDefaultGamma) + "):",
        wizard->gamma_entry
    );
    add_grid_row(
        grid,
        4,
        "vertex_dist > 0 (default: " +
            double_text(param_utils::kDefaultVertexDist) + "):",
        wizard->vertex_dist_entry
    );
    add_grid_row(
        grid,
        5,
        "Sleep duration in ms (default: " +
            std::to_string(param_utils::kDefaultDeformSleepMs) + "):",
        wizard->deform_sleep_entry
    );

    gtk_box_pack_start(GTK_BOX(page), grid, FALSE, FALSE, 0);
    return page;
}


GtkWidget* make_params_page(GuiWizard* wizard)
{
    GtkWidget* page = make_page();
    gtk_box_pack_start(
        GTK_BOX(page),
        make_title("Step 4: Method parameters"),
        FALSE,
        FALSE,
        0
    );
    gtk_box_pack_start(
        GTK_BOX(page),
        make_hint("Leave a field blank to use its default value."),
        FALSE,
        FALSE,
        0
    );

    wizard->params_stack = gtk_stack_new();
    gtk_stack_add_named(
        GTK_STACK(wizard->params_stack),
        make_random_params_page(wizard),
        "random"
    );
    gtk_stack_add_named(
        GTK_STACK(wizard->params_stack),
        make_deform_params_page(wizard),
        "deform"
    );
    gtk_stack_set_visible_child_name(
        GTK_STACK(wizard->params_stack),
        "random"
    );

    gtk_box_pack_start(
        GTK_BOX(page),
        wizard->params_stack,
        FALSE,
        FALSE,
        0
    );

    return page;
}


void on_method_changed(
    [[maybe_unused]] GtkComboBox* combo,
    gpointer data
)
{
    GuiWizard* wizard = static_cast<GuiWizard*>(data);
    const int active = gtk_combo_box_get_active(
        GTK_COMBO_BOX(wizard->method_combo)
    );

    gtk_stack_set_visible_child_name(
        GTK_STACK(wizard->params_stack),
        active == 1 ? "deform" : "random"
    );
}


bool validate_borders(GuiWizard* wizard)
{
    GtkWidget* entries[4] = {
        wizard->first_entries[0],
        wizard->first_entries[1],
        wizard->second_entries[0],
        wizard->second_entries[1]
    };
    double values[4] = {};

    for (int i = 0; i < 4; ++i)
    {
        if (!param_utils::parse_double(entry_text(entries[i]), values[i]))
        {
            set_error(wizard, "All coordinates must be finite numbers.");
            return false;
        }
    }

    std::shared_ptr<Rect> rect;
    std::string error;
    if (!param_utils::make_rect(
            vec{values[0], values[1]},
            vec{values[2], values[3]},
            rect,
            error))
    {
        set_error(wizard, error);
        return false;
    }

    wizard->params.domain = rect;
    return true;
}


bool validate_function(GuiWizard* wizard)
{
    for (std::size_t i = 0; i < wizard->function_checks.size(); ++i)
    {
        if (gtk_toggle_button_get_active(
                GTK_TOGGLE_BUTTON(wizard->function_checks[i])))
        {
            wizard->params.function = wizard->matches[i];
            return true;
        }
    }

    set_error(wizard, "Choose a function.");
    return false;
}


bool validate_method(GuiWizard* wizard)
{
    const int active = gtk_combo_box_get_active(
        GTK_COMBO_BOX(wizard->method_combo)
    );

    if (active == 0)
    {
        wizard->params.method = MethodKind::RandomSearch;
        return true;
    }

    if (active == 1)
    {
        wizard->params.method = MethodKind::DeformPoly;
        return true;
    }

    set_error(wizard, "Choose a method.");
    return false;
}


bool read_size_field(
    GtkWidget* entry,
    const std::string& name,
    std::size_t default_value,
    std::size_t& value,
    std::string& error
)
{
    const std::string text = entry_text(entry);
    if (text.empty())
    {
        value = default_value;
        return true;
    }

    if (!param_utils::parse_size(text, value) || value == 0)
    {
        error = name + " must be a positive integer or blank for default " +
            std::to_string(default_value) + ".";
        return false;
    }

    return true;
}


bool read_delay_field(
    GtkWidget* entry,
    const std::string& name,
    std::size_t default_value,
    std::size_t& value,
    std::string& error
)
{
    const std::string text = entry_text(entry);
    if (text.empty())
    {
        value = default_value;
        return true;
    }

    if (!param_utils::parse_size(text, value))
    {
        error = name + " must be a non-negative integer or blank for default " +
            std::to_string(default_value) + ".";
        return false;
    }

    return true;
}


bool read_positive_double_field(
    GtkWidget* entry,
    const std::string& name,
    double default_value,
    double& value,
    std::string& error
)
{
    const std::string text = entry_text(entry);
    if (text.empty())
    {
        value = default_value;
        return true;
    }

    if (!param_utils::parse_double(text, value) || value <= 0.0)
    {
        error = name + " must be a finite number greater than 0 "
            "or blank for default " + double_text(default_value) + ".";
        return false;
    }

    return true;
}


bool read_beta_field(
    GtkWidget* entry,
    double& value,
    std::string& error
)
{
    const std::string text = entry_text(entry);
    if (text.empty())
    {
        value = param_utils::kDefaultBeta;
        return true;
    }

    if (!param_utils::parse_double(text, value) ||
        value <= 0.0 ||
        value >= 1.0)
    {
        error = "beta must be a finite number strictly between 0 and 1 "
            "or blank for default " + double_text(param_utils::kDefaultBeta) + ".";
        return false;
    }

    return true;
}


bool read_gamma_field(
    GtkWidget* entry,
    double& value,
    std::string& error
)
{
    const std::string text = entry_text(entry);
    if (text.empty())
    {
        value = param_utils::kDefaultGamma;
        return true;
    }

    if (!param_utils::parse_double(text, value) || value <= 1.0)
    {
        error = "gamma must be a finite number greater than 1 "
            "or blank for default " + double_text(param_utils::kDefaultGamma) + ".";
        return false;
    }

    return true;
}


bool validate_params(GuiWizard* wizard)
{
    std::string error;

    if (wizard->params.method == MethodKind::RandomSearch)
    {
        RandomSearchParams params;

        if (!read_size_field(
                wizard->random_iterations_entry,
                "Maximum iterations",
                param_utils::kDefaultRandomIterations,
                params.max_iterations,
                error) ||
            !read_delay_field(
                wizard->random_sleep_entry,
                "Sleep duration",
                param_utils::kDefaultRandomSleepMs,
                params.sleep_ms,
                error))
        {
            set_error(wizard, error);
            return false;
        }

        const std::string seed_text = entry_text(wizard->random_seed_entry);
        if (seed_text.empty())
        {
            std::random_device device;
            params.seed = device();
        }
        else if (!param_utils::parse_unsigned_int(seed_text, params.seed))
        {
            set_error(
                wizard,
                "Seed must be a non-negative integer that fits in "
                "unsigned int, or blank for a random seed."
            );
            return false;
        }

        wizard->params.random_search = params;
        return true;
    }

    DeformPolyParams params;

    if (!read_size_field(
            wizard->deform_iterations_entry,
            "Maximum iterations",
            param_utils::kDefaultDeformIterations,
            params.max_iterations,
            error) ||
        !read_positive_double_field(
            wizard->alpha_entry,
            "alpha",
            param_utils::kDefaultAlpha,
            params.alpha,
            error) ||
        !read_beta_field(wizard->beta_entry, params.beta, error) ||
        !read_gamma_field(wizard->gamma_entry, params.gamma, error) ||
        !read_positive_double_field(
            wizard->vertex_dist_entry,
            "vertex_dist",
            param_utils::kDefaultVertexDist,
            params.vertex_dist,
            error) ||
        !read_delay_field(
            wizard->deform_sleep_entry,
            "Sleep duration",
            param_utils::kDefaultDeformSleepMs,
            params.sleep_ms,
            error))
    {
        set_error(wizard, error);
        return false;
    }

    wizard->params.deform_poly = params;
    return true;
}


bool validate_current_page(GuiWizard* wizard)
{
    switch (wizard->page)
    {
        case kPageBorders:
            return validate_borders(wizard);
        case kPageFunction:
            return validate_function(wizard);
        case kPageMethod:
            return validate_method(wizard);
        case kPageParams:
            return validate_params(wizard);
        default:
            return false;
    }
}


void on_back_clicked(
    [[maybe_unused]] GtkButton* button,
    gpointer data
)
{
    GuiWizard* wizard = static_cast<GuiWizard*>(data);
    if (wizard->page > kPageBorders)
    {
        show_page(wizard, wizard->page - 1);
    }
}


void on_next_clicked(
    [[maybe_unused]] GtkButton* button,
    gpointer data
)
{
    GuiWizard* wizard = static_cast<GuiWizard*>(data);

    if (!validate_current_page(wizard))
    {
        return;
    }

    if (wizard->page == kPageParams)
    {
        gtk_dialog_response(
            GTK_DIALOG(wizard->dialog),
            GTK_RESPONSE_OK
        );
        return;
    }

    show_page(wizard, wizard->page + 1);
}


void on_cancel_clicked(
    [[maybe_unused]] GtkButton* button,
    gpointer data
)
{
    GuiWizard* wizard = static_cast<GuiWizard*>(data);
    gtk_dialog_response(
        GTK_DIALOG(wizard->dialog),
        GTK_RESPONSE_CANCEL
    );
}

} // namespace


std::optional<OptimizationParams> get_params_gui(GtkWindow* parent)
{
    GuiWizard wizard;
    wizard.matches = param_utils::matching_functions(2);

    if (wizard.matches.empty())
    {
        GtkWidget* message = gtk_message_dialog_new(
            parent,
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_ERROR,
            GTK_BUTTONS_CLOSE,
            "No functions with dimension 2 are available."
        );
        gtk_dialog_run(GTK_DIALOG(message));
        gtk_widget_destroy(message);
        return std::nullopt;
    }

    wizard.dialog = gtk_dialog_new();
    gtk_window_set_title(GTK_WINDOW(wizard.dialog), "Optimization parameters");
    gtk_window_set_default_size(GTK_WINDOW(wizard.dialog), 560, 420);
    gtk_window_set_modal(GTK_WINDOW(wizard.dialog), TRUE);
    if (parent != nullptr)
    {
        gtk_window_set_transient_for(GTK_WINDOW(wizard.dialog), parent);
    }

    GtkWidget* content = gtk_dialog_get_content_area(
        GTK_DIALOG(wizard.dialog)
    );
    gtk_container_set_border_width(GTK_CONTAINER(content), 10);
    gtk_box_set_spacing(GTK_BOX(content), 10);

    wizard.stack = gtk_stack_new();
    gtk_stack_set_transition_type(
        GTK_STACK(wizard.stack),
        GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT
    );
    gtk_widget_set_vexpand(wizard.stack, TRUE);

    gtk_stack_add_named(
        GTK_STACK(wizard.stack),
        make_borders_page(&wizard),
        kPageNames[kPageBorders]
    );
    gtk_stack_add_named(
        GTK_STACK(wizard.stack),
        make_function_page(&wizard),
        kPageNames[kPageFunction]
    );
    gtk_stack_add_named(
        GTK_STACK(wizard.stack),
        make_method_page(&wizard),
        kPageNames[kPageMethod]
    );
    gtk_stack_add_named(
        GTK_STACK(wizard.stack),
        make_params_page(&wizard),
        kPageNames[kPageParams]
    );

    gtk_box_pack_start(GTK_BOX(content), wizard.stack, TRUE, TRUE, 0);

    wizard.error_label = gtk_label_new("");
    gtk_label_set_line_wrap(GTK_LABEL(wizard.error_label), TRUE);
    gtk_widget_set_halign(wizard.error_label, GTK_ALIGN_START);
    gtk_box_pack_start(
        GTK_BOX(content),
        wizard.error_label,
        FALSE,
        FALSE,
        0
    );

    GtkWidget* buttons = gtk_button_box_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_button_box_set_layout(GTK_BUTTON_BOX(buttons), GTK_BUTTONBOX_END);
    gtk_box_set_spacing(GTK_BOX(buttons), 8);

    wizard.back_button = gtk_button_new_with_label("Back");
    GtkWidget* cancel_button = gtk_button_new_with_label("Cancel");
    wizard.next_button = gtk_button_new_with_label("Next");

    gtk_container_add(GTK_CONTAINER(buttons), wizard.back_button);
    gtk_container_add(GTK_CONTAINER(buttons), cancel_button);
    gtk_container_add(GTK_CONTAINER(buttons), wizard.next_button);
    gtk_box_pack_end(GTK_BOX(content), buttons, FALSE, FALSE, 0);

    g_signal_connect(
        wizard.back_button,
        "clicked",
        G_CALLBACK(on_back_clicked),
        &wizard
    );
    g_signal_connect(
        cancel_button,
        "clicked",
        G_CALLBACK(on_cancel_clicked),
        &wizard
    );
    g_signal_connect(
        wizard.next_button,
        "clicked",
        G_CALLBACK(on_next_clicked),
        &wizard
    );
    g_signal_connect(
        wizard.method_combo,
        "changed",
        G_CALLBACK(on_method_changed),
        &wizard
    );

    gtk_combo_box_set_active(GTK_COMBO_BOX(wizard.method_combo), 0);
    gtk_widget_set_can_default(wizard.next_button, TRUE);
    gtk_window_set_default(
        GTK_WINDOW(wizard.dialog),
        wizard.next_button
    );

    show_page(&wizard, kPageBorders);
    gtk_widget_show_all(wizard.dialog);

    const gint response = gtk_dialog_run(GTK_DIALOG(wizard.dialog));
    const bool accepted = response == GTK_RESPONSE_OK;
    OptimizationParams result = wizard.params;

    gtk_widget_destroy(wizard.dialog);

    if (!accepted)
    {
        return std::nullopt;
    }

    return result;
}
