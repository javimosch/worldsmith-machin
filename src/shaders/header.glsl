#version 300 es
precision highp float;
precision highp int;
precision highp sampler2D;
precision highp samplerCube;
precision highp sampler3D;
precision highp sampler2DArray;
precision highp sampler2DShadow;
precision highp usampler2D;
uniform int uZero;
// pow(x, 2.0) is undefined for a negative x; this is not
float sqf(float x) { return x * x; }
