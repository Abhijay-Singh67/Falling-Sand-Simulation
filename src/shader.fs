#version 330 core

out vec4 FragColor;

uniform usampler2D state;

void main(){
    ivec2 pos = ivec2(gl_FragCoord.xy);
    uint material = texelFetch(state, pos, 0).r;
    if(material == 0u){ //AIR
        FragColor = vec4(0.0392f, 0.0471f, 0.0510f, 1.0f);
    }else if(material == 1u){ //SAND COLOR 1
        FragColor = vec4(1.0f, 0.8706f, 0.1294f, 1.0f);
    }else if(material == 2u){ //SAND COLOR 2
        FragColor = vec4(0.8000f, 0.6500f, 0.0500f, 1.0f);
    }
    
}