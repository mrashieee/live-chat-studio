#pragma once

#include "studio.hpp"

// Adds the "App updates" preferences group to the Data page.
AdwPreferencesGroup* build_update_group();

// Starts an asynchronous GitHub release check.
void updates_check_async();
int updates_cli_check();
