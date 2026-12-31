#version 450 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoords;

uniform vec2 offset;
uniform vec2 visiblePart; //Of the texture

out vec2 TexCoords;

void main(){
    TexCoords = aTexCoords * visiblePart + offset;
    gl_Position = vec4(aPos, 1.0);
}