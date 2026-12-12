#version 330

in vec3 world_position;
in vec3 world_normal;

uniform vec3 object_color;
uniform vec3 light_position;   // Soarele, in origine
uniform int  is_emissive;      // 1 = Soare / HUD: culoare plina, fara iluminare

layout(location = 0) out vec4 out_color;

void main()
{
    if (is_emissive == 1) {
        out_color = vec4(object_color, 1.0);
        return;
    }

    vec3 N = normalize(world_normal);
    vec3 L = normalize(light_position - world_position);
    float diffuse = max(dot(N, L), 0.0);
    float ambient = 0.25;

    out_color = vec4(object_color * (ambient + diffuse), 1.0);
}
