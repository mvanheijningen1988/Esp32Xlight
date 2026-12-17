#pragma once

#include "settings.h"

enum class SettingsCommandResult { ignored, handled, restart };
SettingsCommandResult handleSettingsCommand(const char* command, Stream& serial,
                                            SettingsStore& store);
