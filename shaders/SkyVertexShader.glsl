#version 330

// A7: cerul - o sfera mare centrata in camera

layout(location = 0) in vec3 v_position;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

// Directia din centrul sferei spre varf. Sfera are doar translatie + scalare,
// deci pozitia locala a varfului e chiar directia in axele lumii.
out vec3 sky_direction;

void main()
{
    sky_direction = v_position;
    gl_Position = Projection * View * Model * vec4(v_position, 1.0);
}
