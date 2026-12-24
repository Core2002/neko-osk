// SPDX-License-Identifier: MIT
#pragma once

namespace PanelGeometry
{
// Distance from the bottom edge of the screen to the bottom edge of the
// keyboard.  When a Plasma panel is docked at the bottom this includes the
// panel thickness plus a small visual gap, so the keyboard sits directly above
// the taskbar instead of covering it.
int bottomInset();
} // namespace PanelGeometry
