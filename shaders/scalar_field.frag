#version 330 core

in vec2 v_texcoord;
out vec4 frag_color;

uniform sampler2D u_scalar;
uniform sampler2D u_obstacle;
uniform float u_min_value;
uniform float u_inv_range;
uniform int u_colormap;
uniform int u_show_obstacle;

vec3 lerp(vec3 a, vec3 b, float t)
{
    return mix(a, b, clamp(t, 0.0, 1.0));
}

vec3 ramp5(float t, vec3 c0, vec3 c1, vec3 c2, vec3 c3, vec3 c4)
{
    t = clamp(t, 0.0, 1.0);
    if (t < 0.25) {
        return lerp(c0, c1, t / 0.25);
    }
    if (t < 0.50) {
        return lerp(c1, c2, (t - 0.25) / 0.25);
    }
    if (t < 0.75) {
        return lerp(c2, c3, (t - 0.50) / 0.25);
    }
    return lerp(c3, c4, (t - 0.75) / 0.25);
}

vec3 colormap(float t)
{
    if (u_colormap == 0) {
        return ramp5(t,
            vec3(0.267, 0.005, 0.329),
            vec3(0.230, 0.322, 0.545),
            vec3(0.128, 0.567, 0.551),
            vec3(0.369, 0.789, 0.383),
            vec3(0.993, 0.906, 0.144));
    }
    if (u_colormap == 1) {
        return ramp5(t,
            vec3(0.050, 0.030, 0.528),
            vec3(0.494, 0.012, 0.658),
            vec3(0.798, 0.280, 0.470),
            vec3(0.973, 0.586, 0.252),
            vec3(0.940, 0.975, 0.131));
    }
    if (u_colormap == 2) {
        return ramp5(t,
            vec3(0.230, 0.299, 0.754),
            vec3(0.554, 0.690, 0.996),
            vec3(0.865, 0.865, 0.865),
            vec3(0.957, 0.598, 0.477),
            vec3(0.706, 0.016, 0.150));
    }
    if (u_colormap == 4) {
        return ramp5(t,
            vec3(0.001, 0.000, 0.014),
            vec3(0.342, 0.062, 0.429),
            vec3(0.735, 0.216, 0.330),
            vec3(0.978, 0.557, 0.034),
            vec3(0.988, 0.998, 0.645));
    }
    return vec3(t);
}

void main()
{
    float raw = texture(u_scalar, v_texcoord).r;
    float value = clamp((raw - u_min_value) * u_inv_range, 0.0, 1.0);
    vec3 color = colormap(value);

    if (u_show_obstacle != 0 && texture(u_obstacle, v_texcoord).r > 0.5) {
        color = vec3(0.025, 0.027, 0.030);
    }

    frag_color = vec4(color, 1.0);
}
