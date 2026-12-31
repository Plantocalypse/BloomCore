#pragma once
#include "bloomcore/module.h"

// Hooks the game's text formatter so resource errors reach pvz2_mod_log.txt.
void installGameErrorLog(const bloom::ModuleInfo& game);
