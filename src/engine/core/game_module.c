#include "engine/core/game_module.h"

#include <stdio.h>

static const char *module_init_result_to_string(const ModuleInitResult result) {
    switch (result) {
        case MODULE_INIT_SUCCESS:
            return "Initialization successful";

        case MODULE_INIT_ERROR_STATE_DATA:
            return "Invalid module state";

        case MODULE_INIT_ERROR_ALLOCATION:
            return "Memory allocation failed";

        case MODULE_INIT_ERROR_INITIALIZATION:
            return "Module initialization failed";

        default:
            return "Unknown module initialization error";
    }
}

static const char *module_action_to_string(const ModuleActionResult result) {
    switch (result) {
        case MODULE_ACTION_CONTINUE:
            return "Module requested to continue for the next frame";
        case MODULE_ACTION_QUIT:
            return "Module requested to quit the application";
        case MODULE_ACTION_FINISHED:
            return "Module has finished its lifetime";
        case MODULE_ACTION_ERROR_ALLOCATION:
            return "Module failed to allocate memory for its update";
        case MODULE_ACTION_ERROR:
            return "Module had an action update error";
        case MODULE_ACTION_REQUEST_PAUSE:
            return "Module requested to pause";
        case MODULE_ACTION_REQUEST_SETTINGS:
            return "Module requested the settings page";
        default:
            return "Module had an unknown error";
    }
}

void module_print_action_error(ModuleActionResult result) {
    fprintf(stderr, "[MODULE_ACTION_ERROR] %s\n", module_action_to_string(result));
}

void module_print_init_error(ModuleInitResult result, const char *error_message) {
    fprintf(stderr, "[MODULE_INIT_ERROR] %s", module_init_result_to_string(result));

    if (error_message != NULL && error_message[0] != '\0')
        fprintf(stderr, " (%s)", error_message);

    fprintf(stderr, "\n");
}
