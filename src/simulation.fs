#version 430 core

uniform usampler2D prevState;
uniform usampler2D stateMask;
uniform float WINDOW_WIDTH;
uniform float WINDOW_HEIGHT;
uniform int sandColor;

layout(location = 0) out uint nextState;

uint hash(uint x) {
    x += (x << 10u);
    x ^= (x >>  6u);
    x += (x <<  3u);
    x ^= (x >> 11u);
    x += (x << 15u);
    return x;
}

// Overload for 2D coordinates (e.g., gl_FragCoord.xy)
float random(vec2 v) {
    uvec2 u = floatBitsToUint(v);
    uint h = hash(u.x ^ hash(u.y));
    // Mask to 23 mantissa bits and divide by 2^23 to map to [0.0, 1.0)
    return float(h & 0x007FFFFFu) / float(0x00800000u);
}

void main() {
    ivec2 pos = ivec2(gl_FragCoord.xy);

    uint state = texelFetch(prevState, pos, 0).r;

    // Simulation logic here
    if(state==1u || state==2u){//State is sand
        if(pos.y==0){ //At the bottom stay there
            nextState = state; 
        }else if(texelFetch(prevState,ivec2(pos.x,pos.y-1),0).r==0u){ //Air below move in
            nextState = 0u;
        }else{
            int dir1 = random(gl_FragCoord.xy)>0.5?1:-1;
            int dir2 = -dir1;
            if(pos.x+dir1>=0 && pos.x+dir1<WINDOW_WIDTH && texelFetch(prevState,ivec2(pos.x+dir1,pos.y-1),0).r==0u){//Air on bottom Right move in
                nextState = 0u;
            }else if(pos.x+dir2>=0 && pos.x+dir2<WINDOW_WIDTH && texelFetch(prevState,ivec2(pos.x+dir2,pos.y-1),0).r==0u){//Air on bottom left move in
                nextState = 0u;
            }else{
                nextState = state;
            }
        }
    }else{//State is air
        if(pos.y==WINDOW_HEIGHT-1){//Top of the screen stay as air
            nextState = 0u;
        }else if(texelFetch(prevState,ivec2(pos.x,pos.y+1),0).r==1u || texelFetch(prevState,ivec2(pos.x,pos.y+1),0).r==2u){//Sand above, it moves in
            nextState = texelFetch(prevState, ivec2(pos.x, pos.y+1), 0).r;
        }else{
            int dir1 = random(gl_FragCoord.xy)>0.5?1:-1;
            int dir2 = -dir1;
            if(pos.x+dir1>=0 && pos.x+dir1<WINDOW_WIDTH && (texelFetch(prevState,ivec2(pos.x+dir1,pos.y+1),0).r==1u || texelFetch(prevState,ivec2(pos.x+dir1,pos.y+1),0).r==2u)){//Sand on top right moves in
                nextState = texelFetch(prevState, ivec2(pos.x+dir1, pos.y+1), 0).r;
            }else if(pos.x+dir2>=0 && pos.x+dir2<WINDOW_WIDTH && (texelFetch(prevState,ivec2(pos.x+dir2,pos.y+1),0).r==1u || texelFetch(prevState,ivec2(pos.x+dir2,pos.y+1),0).r==2u)){//Sand on top left moves in
                nextState = texelFetch(prevState, ivec2(pos.x+dir2, pos.y+1), 0).r;
            }else{
                nextState = 0u;
            }
        }
    }

    if(texelFetch(stateMask,pos,0).r==1u) nextState = sandColor==0?1u:2u;
    if(texelFetch(stateMask,pos,0).r==2u) nextState = 0u;
}