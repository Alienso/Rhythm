#version 460 core

out vec4 FragColor;

in vec2 TexCoord;

layout(binding=0) uniform sampler2D texture1;

uniform vec4 tint = vec4(0.0); // rgb = color, a = how much of it is mixed in
uniform float alpha = 1.0;

void main(){
    vec4 color = texture(texture1, TexCoord);
    FragColor = vec4(mix(color.rgb, tint.rgb, tint.a), color.a * alpha);
}