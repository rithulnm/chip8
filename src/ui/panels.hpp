#pragma once

#include "../cpu.hpp"
#include "ui_common.hpp"

void drawHeaderPanel(const CPU& cpu, bool isPaused);
void drawDisplayPanel(const CPU& cpu);
void drawCIPanel(const CPU& cpu, InspectionState& inspection);
void drawRegPanel(const CPU& cpu, const RegisterTrackingState& registerState, Uint32 now);
void drawStackPanel(const CPU& cpu);