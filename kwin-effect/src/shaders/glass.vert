#version 140
// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from liquid-de/liquid-glass-kwin-effect-dock-demo (see kwin-effect/LICENSE).

uniform mat4 modelViewProjectionMatrix;

in vec2 position;
in vec2 texcoord;

out vec2 uv;
out vec2 vertex; // device pixels, relative to the window's top-left

void main(void)
{
    gl_Position = modelViewProjectionMatrix * vec4(position, 0.0, 1.0);
    uv = texcoord;
    vertex = position;
}
