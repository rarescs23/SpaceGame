#version 330

// A7: gradient vertical, dupa cat de "sus" sau "jos" priveste camera

in vec3 sky_direction;

uniform vec3 color_bottom;      // privind in jos
uniform vec3 color_horizon;     // privind orizontal
uniform vec3 color_top;         // privind in sus

layout(location = 0) out vec4 out_color;

void main()
{
    vec3 D = normalize(sky_direction);
    float t = (D.y + 1.0) * 0.5;        // 0 jos, 0.5 la orizont, 1 sus

    vec3 color;
    if (t < 0.5) {
        color = mix(color_bottom, color_horizon, t / 0.5);
    } else {
        color = mix(color_horizon, color_top, (t - 0.5) / 0.5);
    }

    out_color = vec4(color, 1.0);
}
