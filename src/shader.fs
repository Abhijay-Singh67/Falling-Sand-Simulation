#version 430 core

out vec4 FragColor;

uniform usampler2D state;

void main(){
    ivec2 pos = ivec2(gl_FragCoord.xy);
    uint material = texelFetch(state, pos, 0).r;
    if(material == 0u){ //AIR
        FragColor = vec4(0.0392f, 0.0471f, 0.0510f, 1.0f);
    }else if(material == 3u){ //SAND COLOR 1
        FragColor = vec4(0.15, 0.85, 1.00, 1.0);
    }else if(material == 4u){ //SAND COLOR 2
        FragColor = vec4(1.00, 0.25, 0.60, 1.0);
    }else if(material == 5u){ //SAND COLOR 3
        FragColor = vec4(0.70, 1.00, 0.20, 1.0);
    }else if(material == 6u){ //SAND COLOR 4
        FragColor = vec4(1.00, 0.55, 0.15, 1.0);
    }else if(material == 7u){ //SAND COLOR 5
        FragColor = vec4(0.60, 0.40, 1.00, 1.0);
    }else if(material == 2u){ //CONCRETE
        FragColor = vec4(0.82f, 0.816f, 0.792f, 1.0f);
    }
    
}