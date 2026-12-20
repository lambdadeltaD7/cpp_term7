#ifndef GUI_PARAMS_H
#define GUI_PARAMS_H

#include <gtk/gtk.h>

#include "params.h"


std::optional<OptimizationParams> get_params_gui(GtkWindow* parent);

#endif
