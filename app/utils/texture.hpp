#pragma once

namespace rg {
// Loads an image into an OpenGl 2D texture ; returns 0 on failure.
// call only after the opengl context and glad are initizalized
unsigned int load_texture(const char *path);
} // namespace rg