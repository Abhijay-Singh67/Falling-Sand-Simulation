#version 330 core

out vec4 FragColor;

uniform usampler2D state;

void main(){
    ivec2 pos = ivec2(gl_FragCoord.xy);
    uint material = texelFetch(state, pos, 0).r;
    if(material == 0u){
        FragColor = vec4(1.0f, 1.0f, 1.0f, 1.0f);
    }else if(material == 1u){
        FragColor = vec4(1.0f, 0.2706f, 0.0f, 1.0f);
    }
    
}