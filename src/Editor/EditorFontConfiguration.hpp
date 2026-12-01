#pragma once

namespace ember
{
class Logger;

// Configures the bundled Editor fonts for the active display DPI.
// Falls back to ImGui's default font when the Thai font cannot be loaded.
void ConfigureEditorFonts(float dpiScale, Logger& logger);
} // namespace ember
