#version 330 core

out vec4 FragColor;
in vec2 ourTexCoord;
uniform sampler2D uSlice;

void main()
{
   vec3 color = texture(uSlice, ourTexCoord).rgb;
   FragColor = vec4(color, 1.0);
}
