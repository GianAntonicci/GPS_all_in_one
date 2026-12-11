#pragma once
// Task de UI (core 1): encoder, telas, banner e OLED.
#include "storage.h"

void uiStart(Settings& s);  // task "ui", core 1, prioridade 2, stack 8192
void uiWakeScreen();        // thread-safe; acorda o TFT por movimento
