#version 330 core

layout(location = 0) in vec3 position;

layout(location = 2) in vec4 model_col0;
layout(location = 3) in vec4 model_col1;
layout(location = 4) in vec4 model_col2;
layout(location = 5) in vec4 model_col3;
layout(location = 6) in vec4 instance_color;

uniform mat4 view_projection;
mat4 model = mat4(model_col0, model_col1, model_col2, model_col3);

out vec3 FragPos;
out vec4 color;

void main() {
    FragPos = vec3(model * vec4(position, 1));
    color = instance_color;

    gl_Position = view_projection * vec4(FragPos, 1.0);
}