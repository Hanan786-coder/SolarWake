// Solar Wake | C++17, OpenGL 3.3 core, GLFW. See FLIGHT_GUIDE.md for controls.
#include <ctime>
#include <iterator>
#include <algorithm>
#ifdef __EMSCRIPTEN__
#define GLFW_INCLUDE_NONE
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <emscripten/html5.h>
#else
#include <glad/glad.h>
#endif
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>

namespace wake {
#ifdef __EMSCRIPTEN__
#include "browser.inl"
#endif
bool touchControls=false;
const float PI=3.14159265f, TAU=2*PI;
float low(float a,float b){return a<b?a:b;}
float high(float a,float b){return a>b?a:b;}
float clamp(float x,float a,float b){return low(b,high(x,a));}
float mix(float a,float b,float t){return a+(b-a)*t;}
float smooth(float x){x=clamp(x,0,1);return x*x*(3-2*x);}
float damp(float a,float b,float k,float dt){return mix(a,b,1-std::exp(-k*dt));}
float noise(unsigned n){
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; n^=n>>16;
    return float(n&0xffffffu)/16777216.f;
}
unsigned seed=41;
float rnd(){return noise(seed++);}
struct V {
    float x,y,z;
    V(float a=0,float b=0,float c=0):x(a),y(b),z(c){}
    V operator+(V b)const{return V(x+b.x,y+b.y,z+b.z);}
    V operator-(V b)const{return V(x-b.x,y-b.y,z-b.z);}
    V operator*(float k)const{return V(x*k,y*k,z*k);}
};
V cross(V a,V b){return V(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V unit(V a){return a*(1.f/std::sqrt(high(dot(a,a),1e-10f)));}
V lerp(V a,V b,float k){return a+(b-a)*k;}
const V white(1,1,1),mint(.09f,1.02f,.91f),ice(.2f,.67f,1.4f),pink(1.5f,.06f,.29f),
        gold(1.6f,.64f,.08f),dark(.031f,.018f,.11f);

// A full-screen triangle drives the ocean, bloom passes and final composite.
const char* quadVS=R"GLSL(#version 330 core
out vec2 uv;
void main(){
    uv=vec2((gl_VertexID<<1)&2, gl_VertexID&2);
    // Place the background at the far plane for early depth rejection.
    gl_Position=vec4(2.*uv-1.,1.,1.);
}
)GLSL";
const char* oceanFS=R"GLSL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D mirrored;
uniform vec4 view;  // aspect, lens, horizon, time
uniform vec3 eye;
uniform float travel;
uniform int theme;
uniform vec3 tint;
uniform float dive,blend;
uniform vec4 arenaView;
uniform vec3 curveSin,curveCos;
float hash(vec2 p){
    vec3 p3=fract(p.xyx*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float n(vec2 p){
    vec2 i=floor(p),f=fract(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
               mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
// At integer y the second row of noise has zero weight.
float rowNoise(float x,float y){
    vec2 i=vec2(floor(x),y);
    float f=fract(x);
    return mix(hash(i),hash(i+vec2(1,0)),f*f*(3.-2.*f));
}
float ridge(float x,float k){
    return rowNoise(x*8.,k)*.062+rowNoise(x*19.,k)*.025+
           rowNoise(x*44.,k)*.013+rowNoise(x*108.,k)*.007+
           rowNoise(x*244.,k)*.003;
}
vec3 sky(vec2 p,bool mirror){
    if(arenaView.w>0.)p.x=atan(p.x)+arenaView.z;
    if(arenaView.w>0.)p.x=mod(p.x+3.14159265,6.2831853)-3.14159265;
    float h=p.y;
    float d=length(p-vec2(.0,.078));
    vec3 c;
    if(theme!=1||blend<1.){
        c=mix(vec3(1.,.275,.115),vec3(.72,.086,.278),smoothstep(0.,.13,h));
        c=mix(c,vec3(.152,.038,.306),smoothstep(.06,.31,h));
        c=mix(c,vec3(.014,.008,.092),smoothstep(.22,.5,h));
        c+=vec3(.95,.22,.045)*exp(-d*5.8);
        c+=vec3(.58,.15,.042)*exp(-abs(h)*24.);
        if(!mirror){
            vec2 g=p*93.;
            float a=hash(floor(g));
            float b=length(fract(g)-.5);
            c+=step(.87,a)*(1.-smoothstep(.0,.102,b))*(.55+.45*sin(view.w*2.+a*375.))
               *smoothstep(.14,.35,h)*vec3(1.,.85,1.5);
            // Fine orbital lines and a rim-lit moon.
            vec2 m=p-vec2(-.594,.251);
            float r=length(m);
            float orbit=length(vec2(p.x*.41,p.y-.64+p.x*.18));
            c+=vec3(.24,.12,.3)*(1.-smoothstep(.0001,.0009,abs(orbit-.405)))*smoothstep(.14,.32,h);
            vec3 moon=vec3(.074,.039,.188)+vec3(.92,.36,.34)*pow(clamp((m.x-m.y*.5)/.059,0.,1.),5.);
            c=mix(c,moon,(1.-smoothstep(.051,.052,r))*.85);
            c+=vec3(.65,.38,.25)*exp(-380.*abs(r-.052))*max(0.,m.x*18.);
        }
        // Horizontal bands open gradually toward the base of the sun.
        float stripe=smoothstep(.001,.0025,mod(h+.004,.015)-max(0.,.006-h*.06));
        float disk=(1.-smoothstep(.125,.1265,d))*mix(stripe,1.,smoothstep(.085,.11,h));
        c=mix(c,mix(vec3(2.1,.32,.06),vec3(2.9,2.24,.83),smoothstep(.015,.19,h)),disk);
    }
    if(theme==1){
        vec3 prev=blend<1.?c:vec3(0.);
        float wave=.23+.035*sin(9.*p.x+view.w*.6)+.02*sin(p.x*17.-view.w*.34);
        float ray=.3+.7*rowNoise(p.x*85.+view.w*.3,1.);
        c=vec3(.065,.31,.43)*exp(-h*6.)+vec3(.006,.014,.092);
        c+=vec3(.025,.87,.68)*ray*exp(-abs(h-wave)*14.);
        c+=vec3(.14,.18,.7)*exp(-abs(h-wave-.04)*18.);
        c+=vec3(.27,.58,.9)*exp(-d*10.);
        c+=vec3(.86,1.,1.2)*(1.-smoothstep(.084,.086,d));
        c+=vec3(.32,.72,.88)*step(.95,hash(floor(p*96.)))*(1.-smoothstep(.0,.12,length(fract(p*96.)-.5)));
        c=mix(prev,c,blend);
    }
    if(theme==2){
        vec3 prev=c;
        c*=vec3(.71,.2,1.24);
        c+=vec3(.89,.08,.46)*exp(-abs(d-.109)*30.);
        c=mix(vec3(.007,.004,.03),c,smoothstep(.106,.11,d));
        c+=vec3(2.4,.75,.29)*exp(-abs(d-.108)*330.);
        c=mix(prev,c,blend);
    }
    if(h>.01 && h<.34){
        vec2 q=p*vec2(4.,65.)+vec2(view.w*.026,0.);
        float cloud=.63*n(q)+.25*n(q*2.1)+.12*n(q*5.);
        c+=smoothstep(.61,.76,cloud)*smoothstep(.01,.09,h)*(1.-smoothstep(.16,.34,h))
           *vec3(.43,.112,.095);
    }
    // Ridge amplitudes sum to .110. Include the offset and feather.
    float slope=smoothstep(.035,.42,abs(p.x)+.05);
    if(h>.110*slope+.006)return c;
    for(int i=0;i<3;i++){
        float k=float(i);
        float height=ridge(p.x*(1.+.36*k)+k*4.+eye.x*.001,7.*k)
          *(.98-.22*k)*slope+.004;
        vec3 hill=mix(vec3(.56,.104,.265),vec3(.11,.032,.201),k*.46);
        hill+=vec3(.56,.127,.087)*exp(-abs(p.x)*5.)+vec3(.23,.056,.036)*exp(-h*73.);
        if(theme==1)hill=mix(hill,hill.brg*vec3(.38,.77,2.)+vec3(.01,.06,.16),blend);
        if(theme==2)hill*=mix(vec3(1.),vec3(.68,.32,1.12),blend);
        c=mix(c,hill,1.-smoothstep(height-.001,height+.001,h));
    }
    return c;
}
void main(){
    vec2 p=(uv-vec2(.5,view.z))*vec2(view.x,1.)/view.y;
    if(p.y>=0.){frag=vec4(sky(p,false)*tint,1.);return;}
    float dep=eye.y/max(-p.y,.001);
    vec2 w=vec2(p.x*dep+eye.x,dep+eye.z+travel);
    if(arenaView.w>0.){
        float c=cos(arenaView.z),s=sin(arenaView.z);
        w=arenaView.xy+mat2(c,-s,s,c)*w;
    }
    vec2 q=w*vec2(.58,2.6);
    float t=view.w;
    float f=n(q+vec2(t*.6,-t*.8))*.54+n(q*2.31+vec2(3.,t))*.31+n(q*5.3-t)*.15;
    float ripple=(f-.5)*smoothstep(.0,.13,-p.y);
    vec2 warp=vec2(ripple*.023,ripple*.16);
    vec3 s=sky(vec2(p.x,-p.y)+warp,true);
    vec4 obj=texture(mirrored,uv+warp*vec2(.8,.51));
    s=mix(s,obj.rgb,obj.a);
    float farWater=exp(p.y*5.);
    vec3 c=mix(vec3(.009,.036,.096),vec3(.19,.04,.228),farWater);
    c+=s*(.16+.56*farWater)*vec3(.96,.78,.91);
    float glint=exp(-abs(p.x)*13.)*smoothstep(.54,.71,f)*exp(p.y*2.);
    c+=mix(vec3(1.32,.44,.095)*glint,vec3(.055,.55,.88)*glint+vec3(0.,.054,.071),theme==1?blend:0.);
    c+=vec3(.02,.11,.175)*smoothstep(.49,.81,f);
    c+=vec3(.05,.32,.46)*smoothstep(.74,.86,f);
    if(arenaView.w>0.){frag=vec4(c*tint,1.);return;}
    // A pair of wakes skims along the edges of the course.
    float z=dep+eye.z;
    vec3 k=6.2831853/vec3(168.,105.,60.);
    float bend=dot(curveSin,cos(z*k)-1.)+dot(curveCos,sin(z*k)-k*(z/(1.+.032*abs(z))));
    float edge=abs(abs(w.x-bend)-11.);
    c+=vec3(.012,.35,.53)*exp(-edge*2.7)*(.45+f);
    c+=vec3(.01,.092,.14)*exp(-edge*.43);
    vec2 local=w-vec2(eye.x/.79,travel);
    float foam=abs(abs(local.x)-1.4+.43*local.y);
    c+=vec3(.055,.45,.64)*smoothstep(.37,.72,f)*exp(-foam*3.)*
       (1.-smoothstep(-1.,.85,local.y))*exp(min(local.y,0.)*.23);
    c=mix(c,c*vec3(.12,.57,.96)+vec3(.004,.095,.19)*(.3+f),dive);
    frag=vec4(c*tint,1.);
}
)GLSL";
const char* geoVS=R"GLSL(#version 330 core
layout(location=0) in vec3 pos;
layout(location=1) in vec4 tint;
uniform vec4 view;
uniform vec3 eye;
uniform float flip;
uniform vec3 curveSin,curveCos;
uniform int overlay;
out vec4 color;
out float depth;
void main(){
    color=tint;
    if(overlay==1){
        gl_Position=vec4(pos.xy*2.-1.,0.,1.);
        depth=0.;
    }else{
        vec3 a=vec3(pos.x,pos.y*flip,pos.z)-eye;
        vec3 k=6.2831853/vec3(168.,105.,60.);
        float z=pos.z;
        a.x+=dot(curveSin,cos(z*k)-1.)+dot(curveCos,sin(z*k)-k*(z/(1.+.032*abs(z))));
        depth=a.z;
        gl_Position=vec4(2.*view.y*a.x/view.x,2.*view.y*a.y+(2.*view.z-1.)*a.z,
                         1.001*a.z-.2001,a.z);
    }
}
)GLSL";
const char* geoFS=R"GLSL(#version 330 core
in vec4 color;
in float depth;
out vec4 frag;
void main(){
    float haze=1.-exp(-.00015*depth*depth);
    frag=vec4(mix(color.rgb,vec3(.58,.105,.21),haze),color.a);
}
)GLSL";
const char* blurFS=R"GLSL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D src;
uniform vec2 stepUV;
uniform int first;
void main(){
    vec3 c;
    if(first==1){
        vec2 d=stepUV;
        c=(texture(src,uv+d).rgb+texture(src,uv-d).rgb+
           texture(src,uv+vec2(d.x,-d.y)).rgb+texture(src,uv+vec2(-d.x,d.y)).rgb)*.25;
        c=max(c-.73,vec3(0.));
    }else{
        c=.227027*texture(src,uv).rgb;
        c+=.316216*(texture(src,uv+stepUV*1.384615).rgb+texture(src,uv-stepUV*1.384615).rgb);
        c+=.070270*(texture(src,uv+stepUV*3.230769).rgb+texture(src,uv-stepUV*3.230769).rgb);
    }
    frag=vec4(c,1.);
}
)GLSL";
const char* finishFS=R"GLSL(#version 330 core
in vec2 uv;
out vec4 frag;
uniform sampler2D src,glow;
uniform float brightness;
uniform vec4 effect; // boost, collision, dim, time
void main(){
    vec2 p=uv-.5;
    float d=dot(p,p);
    vec2 offset=p*d*(.003+effect.x*.018);
    vec3 c=texture(src,uv).rgb;
    // Filter high-contrast edges in the scene before drawing the crisp HUD.
    vec2 dx=vec2(1./float(textureSize(src,0).x),0.);
    vec2 dy=vec2(0.,1./float(textureSize(src,0).y));
    vec3 a=texture(src,uv+dx).rgb,b=texture(src,uv-dx).rgb;
    vec3 e=texture(src,uv+dy).rgb,f=texture(src,uv-dy).rgb;
    vec3 l=vec3(.299,.587,.114);
    float contrast=max(abs(dot(l,a-b)),abs(dot(l,e-f)));
    vec3 filtered=(a+b+e+f)*.25;
    c.r=texture(src,uv+offset).r;
    c.b=texture(src,uv-offset).b;
    c=mix(c,filtered,.39*smoothstep(.065,.43,contrast));
    c+=texture(glow,uv).rgb*.81;
    c*=1.03-.94*d;
    c+=effect.y*vec3(1.,.026,.049)*(.08+2.5*d);
    c+=effect.x*vec3(.02,.28,.44)*d;
    c=1.-exp(-c*1.37);
    c=pow(max(c,vec3(.0)),vec3(.78));
    c*=brightness*(1.-effect.z);
    float grain=fract(52.982*fract(dot(gl_FragCoord.xy,vec2(.06711,.00584))+effect.w*.01));
    frag=vec4(c+(.016*grain-.008),1.);
}
)GLSL";

struct Vertex {V p,col; float alpha;};
struct Batch {
    std::vector<Vertex> v;
    void tri(V a,V b,V c,V col,float alpha=1){
        v.push_back({a,col,alpha});v.push_back({b,col,alpha});v.push_back({c,col,alpha});
    }
    void quad(V a,V b,V c,V d,V col,float alpha=1){
        tri(a,b,c,col,alpha);tri(a,c,d,col,alpha);
    }
    void beam(V a,V b,float width,V col,float alpha=1){
        V n=unit(V(a.y-b.y,b.x-a.x,0))*width*.5f;
        quad(a-n,b-n,b+n,a+n,col,alpha);
    }
    void gem(V p,float r,float h,V col,float spin){
        for(int j=0;j<6;j++){
            float a=spin+j*TAU/6,b=a+TAU/6;
            V l=p+V(r*std::cos(a),0,r*std::sin(a)),m=p+V(r*std::cos(b),0,r*std::sin(b));
            tri(p+V(0,h,0),l,m,col*(.75f+.22f*std::sin(a*2)));
            tri(p-V(0,h,0),l,m,col*(.37f+.14f*std::cos(a)));
        }
    }
    void upload(){
        if(v.empty())return;
        glBufferData(GL_ARRAY_BUFFER,GLsizeiptr(v.size()*sizeof(Vertex)),v.data(),GL_STREAM_DRAW);
    }
    void draw(){
        glDrawArrays(GL_TRIANGLES,0,GLsizei(v.size()));
    }
} world,fx,hud;

#include "track.h"
struct Spark {V p,speed,col;float life;};
struct Wake {V p;double birth;float strength;};
// Keep the same save location when launching from another working directory.
struct ScoreFile {
    std::vector<char> path;
    bool failed=false;
    std::FILE* openFile(const char* mode)const{
        if(path.empty())return nullptr;
#ifdef _MSC_VER
        std::FILE* file=nullptr;
        return fopen_s(&file,path.data(),mode)==0?file:nullptr;
#else
        return std::fopen(path.data(),mode);
#endif
    }
    bool finishWrite(std::FILE* f){
        if(std::fclose(f)!=0)return false;
#ifdef __EMSCRIPTEN__
        return persistFile(path.data());
#else
        return true;
#endif
    }
    void setPath(const char* executable,const char* filename){
#ifdef __EMSCRIPTEN__
        executable="";
        restoreFile(filename);
#endif
        const char* name=executable;
        for(const char* p=executable;*p;++p)
            if(*p=='/'||*p=='\\')name=p+1;
        path.assign(executable,name);
        path.insert(path.end(),filename,filename+std::strlen(filename)+1);
    }
    long long load(const char* executable){
        setPath(executable,"SolarWake-best.txt");
        failed=false;
        std::FILE* file=openFile("rb");
        if(!file)return 0;
        // Only accept a single non-negative integer. Reject overflow and damaged data.
        char data[32];
        auto n=std::fread(data,1,sizeof data,file);
        bool error=std::ferror(file)!=0;
        std::fclose(file);
        if(error||n==sizeof data)return 0;
        while(n&&(data[n-1]=='\n'||data[n-1]=='\r'))--n;
        long long value=0;
        for(unsigned i=0;i<n;++i){
            int digit=data[i]-'0';
            if(digit<0||digit>9||value>(9223372036854775807LL-digit)/10)return 0;
            value=value*10+digit;
        }
        return value;
    }
    void save(long long value){
        if(path.empty())return;
        std::FILE* file=openFile("wb");
        bool ok=false;
        if(file){
            bool written=std::fprintf(file,"%lld\n",value)>0;
            ok=finishWrite(file)&&written;
        }
        if(!ok&&!failed)std::cerr<<"Could not save personal best to "<<path.data()<<'\n';
        failed=!ok;
    }
} scores;

// The settings file is independent of the player's existing high score.
struct Options {
    int discipline=ENDLESS,level=0,difficulty=0,volume=70,pace=100,brightness=100;
    bool fullscreen=false;
    bool buttons=false;
    int sensitivity=50;
    void defaults(){
        volume=70;pace=100;brightness=100;
        buttons=false;sensitivity=50;
    }
    void applyTouchSettings()const{
#ifdef __EMSCRIPTEN__
        EM_ASM({Module.setControls($0,$1);},int(buttons),sensitivity);
#endif
    }
    ScoreFile storage;
    void load(const char* app){
        storage.setPath(app,"SolarWake-settings.txt");
        std::FILE* f=storage.openFile("rb");
        if(!f)return;
        int a,b,c,d,e,full=0,mode=-1,pad=0,sense=50;
#ifdef _MSC_VER
        int n=fscanf_s(f,"SW1 %1d %1d %3d %3d %3d %1d %1d %1d %3d",&a,&b,&c,&d,&e,&full,&mode,&pad,&sense);
#else
        int n=std::fscanf(f,"SW1 %1d %1d %3d %3d %3d %1d %1d %1d %3d",&a,&b,&c,&d,&e,&full,&mode,&pad,&sense);
#endif
        std::fclose(f);
        if((n>=5&&n<=9)&&a>=0&&a<4&&b>=0&&b<6&&c>=0&&c<=100&&c%10==0&&
           d>=75&&d<=125&&d%5==0&&e>=50&&e<=150&&e%10==0){
            buttons=pad==1;
            sensitivity=sense>=0&&sense<=100&&sense%10==0?sense:50;
            level=a;difficulty=b;volume=c;pace=d;brightness=e;fullscreen=full==1;
            discipline=level?CAMPAIGN:(mode>=TIME_ATTACK&&mode<=ZEN?mode:ENDLESS);
        }
    }
    void save(){
        applyTouchSettings();
        std::FILE* f=storage.openFile("wb");
        storage.failed=true;
        if(!f)return;
        bool ok=std::fprintf(f,"SW1 %d %d %d %d %d %d %d %d %d\n",level,difficulty,volume,pace,brightness,
                             int(fullscreen),discipline,int(buttons),sensitivity)>0;
        storage.failed=!storage.finishWrite(f)||!ok;
    }
} opt;

#include "profile.inl"
const char* courses[]={"ENDLESS","CAMPAIGN 1","CAMPAIGN 2","CAMPAIGN 3","TIME ATTACK","SURVIVAL","BOSS RUSH","ZEN"};
const char* objectives[]={"OUTRUN THE LEVIATHAN","12 GATES THEN MANTA","20 COINS THEN HYDRA","30 GATES THEN KRAKEN",
                          "BEAT EACH 500 M TIMER","ONE HIT ENDS THE RUN","DEFEAT 3 BOSSES","EXPLORE WITHOUT DAMAGE"};
const char* difficultyNames[]={"BEGINNER","INTERMEDIATE","ADVANCED","EXPERT","INSANE","NIGHTMARE"};
const char* zoneNames[]={"SUNSET COAST","NEON HARBOR","CRYSTAL CANYON","CYBER CITY","STORM OCEAN",
                         "FROZEN ABYSS","VOLCANIC RIFT","ALIEN RUINS","SPACE PORTAL"};
const char* powerNames[]={"MAGNET","SHIELD","TURBO","TIME FREEZE","GHOST","DOUBLE SCORE","AUTO PILOT","EMP"};
const int targets[]={0,12,20,30};
const int lives[]={5,4,3,3,2,2};

// Generate short PCM effects in memory. On Windows, WinMM plays them on its
// own thread. Keep the buffer alive until playback stops, even when muted.
enum Cue {MOVE,ACCEPT,PICKUP,PERFECT,IMPACT,BOOST,CLEAR,DEFEAT,CANNON,LAUNCH,CUE_COUNT};
#if defined(_WIN32)
extern "C" __declspec(dllimport) int __stdcall PlaySoundA(const char*,void*,unsigned long);
#ifdef _MSC_VER
#pragma comment(lib, "winmm.lib")
#endif
#endif
struct Sound {
    std::vector<char> wav;
    void put(int i,unsigned x,int bytes){
        for(int k=0;k<bytes;k++)wav[i+k]=char((x>>(8*k))&255);
    }
    void build(Cue cue){
        const int rate=22050;
        const float lengths[]={.053f,.16f,.13f,.21f,.29f,.31f,.66f,.49f,.079f,.32f};
        const float starts[]={620,490,760,880,132,120,523,330,480,840};
        int count=int(rate*lengths[cue]);
        wav.resize(44+2*count);
        std::memcpy(wav.data(),"RIFF",4);put(4,36+2*count,4);
        std::memcpy(wav.data()+8,"WAVEfmt ",8);put(16,16,4);
        put(20,1,2);put(22,1,2);put(24,rate,4);put(28,2*rate,4);
        put(32,2,2);put(34,16,2);std::memcpy(wav.data()+36,"data",4);put(40,2*count,4);
        float phase=0;
        const float notes[]={1,1.25f,1.5f,2};
        for(int i=0;i<count;i++){
            float u=float(i)/count,f=starts[cue];
            if(cue==CLEAR)f*=notes[int(4*u)];
            else if(cue==IMPACT||cue==DEFEAT)f*=1-.74f*u;
            else if(cue==CANNON||cue==LAUNCH)f*=.14f+.86f*(1-u)*(1-u);
            else if(cue==BOOST)f+=560*u*u;
            else if(cue!=MOVE)f*=u>.38f?1.5f:1.f;
            phase+=TAU*f/rate;
            float a=.78f*std::sin(phase)+.16f*std::sin(2*phase);
            if(cue==IMPACT||cue==BOOST)a=a*.69f+.29f*(2*noise(i)-1);
            if(cue==CANNON||cue==LAUNCH)a=a*.33f+.23f*(2*noise(i)-1);
            float env=low(1,i/70.f)*(1-u)*(cue==CLEAR?1.f:1-u);
            int sample=int(a*env*opt.volume*180.f);
            put(44+2*i,unsigned(sample),2);
        }
    }
};
struct Audio {
    Sound clips[CUE_COUNT];
    int volume=-1;
    bool failed=false;
    void stop(){
#ifdef _WIN32
        PlaySoundA(nullptr,nullptr,0);
#elif defined(__EMSCRIPTEN__)
        EM_ASM({ if(Module.voice) Module.voice.stop(); });
#endif
    }
    // Rebuild only after stopping playback, since WinMM borrows the samples.
    void prepare(){
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
        if(volume==opt.volume)return;
        for(int i=0;i<CUE_COUNT;++i)clips[i].build(Cue(i));
        volume=opt.volume;
#endif
    }
    void play(Cue cue){
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
        stop();
        if(!opt.volume)return;
        prepare();
#ifdef __EMSCRIPTEN__
        auto& wav=clips[cue].wav;
        failed=!playSamples(cue,volume,wav.data()+44,(wav.size()-44)/2);
#else
        // SND_ASYNC | SND_NODEFAULT | SND_MEMORY
        failed=PlaySoundA(clips[cue].wav.data(),nullptr,0x0007UL)==0;
#endif
#else
        (void)cue;
#endif
    }
} audio;

enum Page {ROOT,OPTIONS,HELP,HANGAR,LOGBOOK};
int preview[3]={};
struct Navigation {Page page=ROOT;int row=0;} nav;
void page(Page p=ROOT,int row=0){nav.page=p;nav.row=row;}

enum Mode {TITLE,PLAY,PAUSED,RESULT};
#include "race.inl"
#include "rewards.inl"
#include "maps.inl"
#include "hazards.inl"
#include "guardians.inl"
#include "arena_art.inl"

void gates(){
    for(auto& g:game.course){
        if(g.z< -5||g.z>132)continue;
        if(g.kind==BARRIER&&!g.disabled)continue;
        if(g.lane||(!g.bypassed&&g.kind==SPLIT)||g.kind==SECRET)continue;
        V center(g.x,1.25f,g.z);
        V light=g.live?mint*2.55f:ice*.6f;
        // Segmented arch, inset running lights and moving ticks.
        for(int j=0;j<40;j++){
            float a=-.49f+j*(PI+.98f)/40,b=a+(PI+.98f)/40;
            V u(std::cos(a),std::sin(a),0),v(std::cos(b),std::sin(b),0);
            V f(0,0,-.15f);
            world.quad(center+u*2.46f,center+v*2.46f,center+v*2.46f+f,center+u*2.46f+f,ice*.55f);
            if(j%10!=9){
                world.quad(center+u*2.46f+f,center+v*2.46f+f,center+v*2.72f+f,center+u*2.72f+f,dark);
                world.quad(center+u*2.47f+f*1.1f,center+v*2.47f+f*1.1f,
                           center+v*2.57f+f*1.1f,center+u*2.57f+f*1.1f,light);
            }
            if((j+int(game.t*10))%5==0)
                world.beam(center+u*2.76f,center+u*2.91f,.072f,light);
        }
        if(g.live&&g.power<0){
            float a=game.t*2;
            world.gem(center,.39f,.68f,gold*2.1f,a);
            world.gem(center+V(0,0,-.28f),.15f,.42f,white*2,a);
            for(int s=-1;s<=1;s+=2){
                V p=center+V(s*(1.03f+.12f*std::cos(a*2)),0,0);
                for(int k=-1;k<=1;k+=2)world.beam(p,p+V(s*.32f,k*.24f,0),.068f,light);
            }
        }
    }
}

#include "jet.inl"
void particles(){
    for(const auto& s:game.sparks){
        V a=s.p,b=a+s.speed*.044f;
        fx.beam(a,b,.039f+s.life*.061f,s.col,low(1,s.life*4));
    }
    if(game.inBoss())return;
    for(int i=0;i<112;i++){
        float y=noise(i+434)*7+.15f;
        float x=noise(i+672)*30-15;
        float z=std::fmod(noise(i+542)*70+70-float(std::fmod(game.dist,70.)),70.f)-7;
        float k=game.boost+.36f*(game.cruise()-25.f)/35.f;
        if(std::fabs(x-game.x)<2&&y<2)continue;
        V a(x,y,z),b(x,y+.032f,z+.13f+k*2.4f);
        fx.quad(a-V(.015f),a+V(.015f),b+V(.015f),b-V(.015f),ice*1.8f,.33f+k*.5f);
    }
}

// Single-stroke vector alphabet. Each pair of digits is a point on a 4 by 6 grid.
const char* glyph(char c){
    switch(c){
    case 'A':return "000516364540 0343";
    case 'B':return "00063645443303 3342413000";
    case 'C':return "4536160501103041";
    case 'D':return "00062645412000";
    case 'E':return "46060040 0333";
    case 'F':return "460600 0333";
    case 'G':return "45361605011030414323";
    case 'H':return "0006 0343 4640";
    case 'I':return "062646 2620 0040";
    case 'J':return "46411001";
    case 'K':return "0006 0246 1340";
    case 'L':return "060040";
    case 'M':return "0006234640";
    case 'N':return "00064046";
    case 'O':return "011030414536160501";
    case 'P':return "00063645443303";
    case 'Q':return "011030414536160501 2240";
    case 'R':return "00063645443303 2340";
    case 'S':return "46160504133342413000";
    case 'T':return "0646 2620";
    case 'U':return "060110304146";
    case 'V':return "062046";
    case 'W':return "0600234046";
    case 'X':return "0640 0046";
    case 'Y':return "062346 2320";
    case 'Z':return "06460040";
    case '0':return "011030414536160501";
    case '1':return "152620 1030";
    case '2':return "05163645443313020040";
    case '3':return "063645413000 1343";
    case '4':return "3630 360242";
    case '5':return "4606033342413000";
    case '6':return "4536160501103041423303";
    case '7':return "064610";
    case '8':return "13334445361605041302011030414233";
    case '9':return "4313040516364541301001";
    case '+':return "0343 2521";
    case '-':return "0343";
    case '/':return "0046";
    case '.':return "2021";
    case ':':return "2122 2425";
    case '%':return "0046 0506161505 3031414030";
    default:return "";
    }
}
float aspect=1;
V screen(float x,float y){return V(x/aspect+.5f,y,0);}
void rect(float l,float b,float r,float t,V c,float alpha=1){
    hud.quad(screen(l,b),screen(r,b),screen(r,t),screen(l,t),c,alpha);
}
void line(float x,float y,float u,float v,float w,V c,float a=1){
    V n=unit(V(y-v,u-x,0))*(w*.5f),d=unit(V(u-x,v-y,0))*(w*.4f);
    V p=V(x,y)-d,q=V(u,v)+d;
    auto s=[](V a){return screen(a.x,a.y);};
    hud.quad(s(p-n),s(p+n),s(q+n),s(q-n),c,a);
}
void label(const char* msg,float x,float y,float h,V color,float weight=.119f,float slant=0,
           float spacing=1.f,int align=0){
    float stride=h*spacing;
    float width=(std::strlen(msg)-1)*stride+h*(.667f+slant);
    if(align==0)x-=width*.5f;
    if(align==1)x-=width;
    for(;*msg;msg++,x+=stride){
        const char* code=glyph(*msg);
        float px=0,py=0;bool first=true;
        while(*code){
            if(*code==' '){first=true;code++;continue;}
            float a=(*code++-'0')/6.f,b=(*code++-'0')/6.f;
            float xx=x+h*(a+slant*b),yy=y+h*b;
            if(!first)line(px,py,xx,yy,h*weight,color);
            first=false;px=xx;py=yy;
        }
    }
}
// Rows drive drawing, keyboard navigation and pointer hit testing together.
enum Action {GARAGE,LOG,MODEL,PAINT,TRAIL,UPGRADE,FLY,COURSE,DIFFICULTY,SETTINGS,GUIDE,QUIT,RESUME,RESTART,HOME,
             TOUCH_LAYOUT,SENSITIVITY,VOLUME,PACE,BRIGHTNESS,FULLSCREEN,DEFAULTS,BACK,NEXT};
struct Item {Action action;const char* text;};
const Item homeRows[]={{FLY,"START FLIGHT"},{COURSE,"MODE"},{DIFFICULTY,"DIFFICULTY"},
                       {GARAGE,"HANGAR"},{LOG,"PILOT LOG"},
                       {SETTINGS,"SETTINGS"},{GUIDE,"CONTROLS"},
#ifndef __EMSCRIPTEN__
                        {QUIT,"QUIT GAME"},
#endif
};
const Item pauseRows[]={{RESUME,"RESUME"},{RESTART,"RESTART"},{SETTINGS,"SETTINGS"},
                        {GUIDE,"CONTROLS"},{HOME,"MAIN MENU"},
#ifndef __EMSCRIPTEN__
                        {QUIT,"QUIT GAME"},
#endif
};
const Item optionRows[]={{TOUCH_LAYOUT,"STEERING"},{SENSITIVITY,"SENSITIVITY"},
                         {VOLUME,"SOUND"},{PACE,"SPEED"},{BRIGHTNESS,"BRIGHTNESS"},
                         {FULLSCREEN,"FULLSCREEN"},
                         {DEFAULTS,"RESTORE DEFAULTS"},{BACK,"BACK"}};
const Item resultRows[]={{NEXT,"NEXT LEVEL"},{RESTART,"RETRY"},{HOME,"MAIN MENU"}};
const Item garageRows[]={{MODEL,"JET"},{PAINT,"PAINT"},{TRAIL,"TRAIL"},{UPGRADE,"BOOST UPGRADE"},{BACK,"BACK"}};
const Item backRow[]={{BACK,"BACK"}};
bool nextLevel(){return game.cleared&&opt.level>0&&opt.level<3;}
const Item* rows(){
    if(nav.page==HELP||nav.page==LOGBOOK)return backRow;
    if(nav.page==HANGAR)return garageRows;
    if(nav.page==OPTIONS)return optionRows+(touchControls?0:2);
    if(game.mode==RESULT)return resultRows+(nextLevel()?0:1);
    return game.mode==TITLE?homeRows:pauseRows;
}
int rowCount(){
    if(nav.page==HELP||nav.page==LOGBOOK)return 1;
    if(nav.page==HANGAR)return 5;
    if(nav.page==OPTIONS)return int(std::size(optionRows))-(touchControls?0:2);
    if(game.mode==TITLE)return std::size(homeRows);
    if(game.mode==RESULT)return nextLevel()?3:2;
    return std::size(pauseRows);
}
bool adjustable(Action a){
    return a==TOUCH_LAYOUT||a==SENSITIVITY||a==MODEL||a==PAINT||a==TRAIL||a==COURSE||a==DIFFICULTY||a==VOLUME||a==PACE||a==BRIGHTNESS||a==FULLSCREEN;
}
float leftSide(){return -low(aspect*.5f-.048f,1.03f);}
const float panelWidth=.56f;
float rowY(int i){
    if(game.mode==RESULT)return .314f-.078f*i;
    if(nav.page==HELP||nav.page==LOGBOOK)return .216f;
    if(nav.page==HANGAR)return .575f-.075f*i;
    if(nav.page==OPTIONS&&touchControls)return .64f-.061f*i;
    if(game.mode==TITLE&&nav.page==ROOT)return .64f-.061f*i;
    return .629f-.079f*i;
}
void arrow(float x,float y,float dir,V color){
    for(int k=-1;k<=1;k+=2)line(x-dir*.004f,y+.008f*k,x+dir*.004f,y,.003f,color);
}
void drawMenu(){
    const V cyan(.3f,1,.91f),yellow(1,.84f,.5f),soft(.74f,.81f,1),navy(.026f,.028f,.112f);
    char buf[100],time[32];
    game.clockText(time,sizeof time);
    bool results=game.mode==RESULT;
    float l=results?-panelWidth*.5f:leftSide(),r=l+panelWidth;
    if(results){
        label(game.cleared?"RUN CLEAR":opt.discipline==TIME_ATTACK&&game.remaining<=0?"TIME UP":"RUN OVER",0,.744f,.064f,white,.16f,.17f);
        if(game.newRecord)label("NEW HIGH SCORE",0,.66f,.023f,yellow,.145f,.11f,1.22f);
        std::snprintf(buf,sizeof buf,"%06lld",game.score);
        label(buf,0,.531f,low(.078f,1.f/float(std::strlen(buf))),yellow,.15f,.11f);
        std::snprintf(buf,sizeof buf,"%d %s    BEST %06lld",game.gates,game.gates==1?"GATE":"GATES",game.best);
        label(buf,0,.457f,.019f,cyan);
        std::snprintf(buf,sizeof buf,"%s    %.2f KM",time,game.dist/1000.);
        label(buf,0,.403f,.018f,white);
        std::snprintf(buf,sizeof buf,"%d COINS   +%d BONUS   %d BEST CHAIN   %d CLOSE CALLS",game.coins,flight.payout,game.maxChain,game.nearMisses);
        label(buf,0,.629f,.015f,white);
    }else{
        const char* title=nav.page==HANGAR?"HANGAR":nav.page==LOGBOOK?"PILOT LOG":nav.page==OPTIONS?"SETTINGS":nav.page==HELP?"CONTROLS":
                          game.mode==PAUSED?"PAUSED":"SOLAR WAKE";
        float h=game.mode==TITLE&&nav.page==ROOT?.095f:.079f;
        label(title,0,.806f,h,V(.059f,.012f,.134f),.208f,.235f,1.019f);
        label(title,0,.816f,h,V(.88f,.099f,.28f),.178f,.235f,1.019f);
        label(title,0,.822f,h,white,.155f,.235f,1.019f);
        rect(l,.108f,r,.757f,navy,.88f);
        rect(l,.753f,r,.757f,cyan);
        if(game.mode==TITLE)std::snprintf(buf,sizeof buf,"BEST %06lld    %d COINS",game.best,profile.bank);
        else std::snprintf(buf,sizeof buf,"%s    %lld PTS",time,game.score);
        label(buf,l+.025f,.702f,.017f,yellow,.132f,.065f,1.09f,-1);
        if(nav.page==HELP){
            const char* binding[]={"A / D","W / UP","S / DOWN","SHIFT","SPACE","J / LMB","K / RMB","P / ESC","R","F11"};
            const char* touchBinding[]={opt.buttons?"LEFT / RIGHT":"STICK",opt.buttons?"UP":"DRAG UP",opt.buttons?"DOWN":"DRAG DOWN","ROLL","BOOST","FIRE","MISSILE","II","PAUSE MENU","SETTINGS"};
            const char* use[]={"STEER","JUMP","DIVE","ROLL DODGE","BOOST / SMASH MINES","CANNON",aimAssist()?"GUIDED MISSILE":"MANUAL MISSILE","PAUSE","RESTART","FULLSCREEN"};
            for(int i=0;i<10;i++){
                float y=.629f-i*.037f;
                label(touchControls?touchBinding[i]:binding[i],l+.028f,y,.016f,cyan,.135f,0,1,-1);
                label(use[i],r-.028f,y,.016f,white,.135f,0,1,1);
            }
        }else if(nav.page==LOGBOOK){
            auto& p=profile;
            auto entry=[&](float y,const char* text,V col){
                label(text,l+.026f,y,low(.016f,.50f/std::strlen(text)),col,.13f,0,1,-1);
            };
            std::snprintf(buf,sizeof buf,"DAILY   %s  %d/%d",dailyNames[p.day%4],p.daily,p.dailyTarget());
            entry(.637f,buf,p.daily>=p.dailyTarget()?yellow:cyan);
            int prog=p.mission==4?((p.clears&1)+((p.clears>>1)&1)+((p.clears>>2)&1)):p.progress;
            if(p.mission<5)std::snprintf(buf,sizeof buf,"M%d  %s   %d",p.mission+1,missionNames[p.mission],prog);
            else std::snprintf(buf,sizeof buf,"ALL MISSIONS COMPLETE");
            entry(.589f,buf,white);
            std::snprintf(buf,sizeof buf,"%s   BEST %lld",courses[selection()],p.records[selection()]);
            entry(.533f,buf,yellow);
            std::snprintf(buf,sizeof buf,"%.1f KM   %lld COINS   %d CHAIN",p.meters/1000.,p.earned,p.topChain);
            entry(.49f,buf,soft);
            for(int i=0;i<6;++i){
                float x=l+.024f+(i%2)*.262f,y=.412f-(i/2)*.053f;
                bool unlocked=p.medals&(1<<i);
                rect(x,y,x+.013f,y+.013f,unlocked?yellow:soft,unlocked?1:.23f);
                label(badges[i],x+.028f,y,.014f,unlocked?yellow:soft,.13f,0,1,-1);
            }
        }else if(nav.page==HANGAR){
            int row=nav.row;
            if(row<4){
                int cost=profile.price(row,row==3?0:preview[row]);
                const char* note=row==3?"BOOST EFFICIENCY":jetTraits[preview[0]];
                if(cost)std::snprintf(buf,sizeof buf,"%s   /   %d COINS",note,cost);
                else{
                    int equipped=row==0?profile.jet:row==1?profile.paint:profile.trail;
                    const char* status=row==3?"MAX":preview[row]==equipped?"EQUIPPED":"OWNED";
                    std::snprintf(buf,sizeof buf,"%s   /   %s",note,status);
                }
                label(buf,l+.025f,.639f,.015f,cost>profile.bank?pink:cyan,.13f,0,1,-1);
            }
        }
    }
    float halfRow=rowCount()>6?.026f:.034f;
    for(int i=0;i<rowCount();i++){
        const Item& item=rows()[i];
        bool on=nav.row==i;
        V ink=on?navy:white,accent=on?navy:cyan;
        float y=rowY(i);
        rect(l+.012f,y-halfRow,r-.012f,y+halfRow,on?cyan:V(.11f,.103f,.245f),on?.97f:.72f);
        if(on)rect(l+.012f,y-halfRow,l+.018f,y+halfRow,white);
        bool tweak=adjustable(item.action);
        float font=tweak?.0175f:.021f;
        label(item.text,l+.036f,y-font*.5f,font,ink,on?.155f:.13f,.07f,1.04f,-1);
        if(item.action==UPGRADE){
            std::snprintf(buf,sizeof buf,"%d / 3",profile.upgrade);
            label(buf,r-.144f,y-.008f,.016f,accent);
        }
        if(!tweak){arrow(r-.04f,y,1,accent);continue;}
        const char* value=nullptr;
        int percent=0;
        switch(item.action){
            case MODEL:value=jetNames[preview[0]];break;
            case PAINT:value=paintNames[preview[1]];break;
            case TRAIL:value=trailNames[preview[2]];break;
            case COURSE:value=courses[selection()];break;
            case DIFFICULTY:value=difficultyNames[opt.difficulty];break;
            case TOUCH_LAYOUT:value=opt.buttons?"BUTTONS":"JOYSTICK";break;
            case SENSITIVITY:percent=opt.sensitivity;break;
            case FULLSCREEN:value=opt.fullscreen?"ON":"OFF";break;
            case VOLUME:percent=opt.volume;break;
            case PACE:percent=opt.pace;break;
            case BRIGHTNESS:percent=opt.brightness;break;
            default:break;
        }
        if(!value){
            if(item.action==VOLUME&&!percent)value="MUTE";
            else{std::snprintf(buf,sizeof buf,"%d%%",percent);value=buf;}
        }
        if(item.action==SENSITIVITY||item.action==VOLUME||item.action==BRIGHTNESS||item.action==PACE){
            float fill=(item.action==VOLUME||item.action==SENSITIVITY)?percent*.01f:item.action==PACE?(percent-75)/50.f:(percent-50)/100.f;
            rect(r-.245f,y-.003f,r-.153f,y+.003f,accent,.24f);
            rect(r-.245f,y-.003f,r-.245f+.092f*fill,y+.003f,accent);
            label(value,r-.097f,y-.008f,.016f,accent,.145f);
        }else label(value,r-.148f,y-.0085f,low(.017f,.192f/std::strlen(value)),accent,.142f,.035f);
        arrow(r-.26f,y,-1,accent);arrow(r-.036f,y,1,accent);
    }
    if(!results){
        if(nav.page==OPTIONS){
#if defined(_WIN32) || defined(__EMSCRIPTEN__)
            const char* tip=audio.failed?"AUDIO DEVICE UNAVAILABLE":"CHANGES SAVE AUTOMATICALLY";
#else
            const char* tip="SOUND REQUIRES WINDOWS";
#endif
            label(tip,l+.025f,.145f,.015f,soft,.126f,0,1,-1);
        }else if(nav.page==HELP){
            label("FLY THROUGH GATES TO REFILL BOOST",l+.025f,.145f,.014f,soft,.126f,0,1,-1);
        }else{
            const char* tip=nav.page==HANGAR?(touchControls?"TAP ARROWS TO PREVIEW":"ARROWS PREVIEW  /  ENTER EQUIPS"):
                nav.page==LOGBOOK?"DAILY +75    MISSIONS +50    BADGES +20":
                game.mode==PAUSED?courses[selection()]:objectives[selection()];
            label(tip,l+.025f,.13f,low(.0155f,.503f/float(std::strlen(tip))),soft,.13f,0,1,-1);
        }
    }
    rect(-aspect*.5f,0,aspect*.5f,.066f,navy,.91f);
    const char* footer=profile.file.failed?"CHECK PILOT SAVE":scores.failed?"BEST NOT SAVED":opt.storage.failed?"SETTINGS NOT SAVED":
        touchControls?(nav.page==HANGAR?"TAP ITEM TO BUY OR EQUIP":opt.buttons?"LEFT / RIGHT TO STEER     UP TO JUMP     DOWN TO DIVE":"DRAG STICK TO STEER     UP TO JUMP     DOWN TO DIVE"):
        nav.page==HANGAR?"LEFT / RIGHT    BROWSE      ENTER    BUY OR EQUIP      ESC    BACK":
        "UP / DOWN    SELECT      LEFT / RIGHT    CHANGE      ENTER    CONFIRM";
    label(footer,0,.025f,.0145f,(scores.failed||opt.storage.failed)?yellow:soft,.125f,0,1.04f);
}

void drawShots(){
    using namespace hazardArt;
    for(const auto& s:game.shots){
        V dir=unit(s.velocity);
        if(s.missile){
            missileBody(s.p,dir,unit(cross(V(0,1,0),dir)),gold,true);
        }else{
            V tail=s.p-dir*3.1f;
            ribbon(world,s.p,tail,.073f,white*3);
            ribbon(fx,s.p,tail,.18f,ice*2,.82f);
        }
    }
    if(game.gunCooldown>.068f){
        for(int side:{-1,1}){
            V p=game.ship(V(side*.82f,.1f,.95f));
            fx.gem(p,.19f,.23f,ice*3,game.t*29);
        }
    }
}

void gunsight(V eye,float lens,float edge){
    const Gate* lock=game.lockOn();
    V target=lock?Game::targetPoint(*lock):V(0,0,32);
    // Match the camera and the bend used by the world vertex shader.
    float scale=lens/(target.z-eye.z);
    auto project=[&](float x,float y){
        return V((x+bend(target.z)-eye.x)*scale,.552f+(y-eye.y)*scale);
    };
    V aim=project(game.x,game.altitude());
    bool ready=game.missileCooldown<=0;
    bool aligned=lock&&game.linedUp(target);
    V color=aligned?mint:white;
    if(lock){
        V t=project(target.x,target.y);
        float size=clamp(scale*(lock->kind==FIGHTER?2.22f:1.65f),.028f,.102f);
        if(lock->kind==FIGHTER||lock->kind==TURRET){
            int count=lock->fighter.capacity;
            float step=low(.021f,.15f/count);
            for(int i=0;i<count;i++){
                float x=t.x+(i-count*.5f)*step;
                rect(x,t.y+size+.008f,x+step-.002f,t.y+size+.015f,dark);
                if(i<lock->fighter.hull)rect(x,t.y+size+.009f,x+step-.002f,t.y+size+.014f,pink);
            }
        }
        for(int i:{-1,1})for(int j:{-1,1}){
            float x=t.x+i*size,y=t.y+j*size;
            V c=aligned?mint:gold;
            line(x,y,x-i*.013f,y,.003f,c);
            line(x,y,x,y-j*.013f,.003f,c);
        }
    }
    for(int i:{-1,1}){
        line(aim.x+i*.008f,aim.y,aim.x+i*.019f,aim.y,.0026f,color);
        line(aim.x,aim.y+i*.008f,aim.x,aim.y+i*.015f,.0026f,color);
        if(game.hitMarker>0)for(int j:{-1,1})
            line(-.008f*i,.47f-.008f*j,-.018f*i,.47f-.018f*j,.003f,gold);
    }
    if(touchControls){
        float x=low(edge-.34f,.55f);
        label(!ready?"RELOADING":!aimAssist()?"MANUAL":lock?"LOCKED":"NO LOCK",x,.072f,.017f,
              !ready?ice:lock?gold:white,.13f);
        rect(x-.083f,.053f,x+.083f,.059f,white,.23f);
        rect(x-.083f,.053f,x+.083f-.166f*game.missileCooldown/Game::reload,.059f,ready?mint:ice);
        return;
    }
    rect(edge-.241f,.119f,edge+.008f,.193f,dark,.74f);
    label("J  CANNON",edge,.17f,.013f,game.gunCooldown>0?mint:white,.13f,0,1,1);
    label(!ready?"K  RELOADING":!aimAssist()?"K  MANUAL":lock?"K  LOCKED":"K  NO LOCK",edge,.145f,.014f,
          !ready?ice:lock?gold:white,.13f,0,1,1);
    rect(edge-.226f,.129f,edge,.133f,white,.23f);
    rect(edge-.226f,.129f,edge-.226f*game.missileCooldown/Game::reload,.133f,ready?mint:ice);
}

#include "arena_hud.inl"
void drawInterface(V eye,float lens){
    Game& g=game;
    if(g.mode!=PLAY){drawMenu();return;}
    char buf[96],clock[32];
    g.clockText(clock,sizeof clock);
    float edge=low(aspect*.5f-.054f,1.1f);
    if(!g.inBoss())gunsight(eye,lens,edge);
    V aqua(.29f,1,.91f),coral(1,.34f,.39f),cream(1,.84f,.48f);
    rect(-aspect*.5f,.848f,aspect*.5f,1,V(.013f,.01f,.07f),.44f);
    label("SCORE",-edge,.935f,.014f,aqua,.128f,0,1.3f,-1);
    std::snprintf(buf,sizeof buf,"BEST %06lld",g.best);
    float recordSize=low(.016f,.265f/float(std::strlen(buf)));
    label(buf,-edge+.12f,.935f,recordSize,cream,.137f,0,1,-1);
    std::snprintf(buf,sizeof buf,"%06lld",g.score);
    float digit=low(.038f,.23f/float(std::strlen(buf)));
    label(buf,-edge,.879f,digit,white,.153f,.14f,1,-1);
    std::snprintf(buf,sizeof buf,"X%d",g.mult()*(g.powers[DOUBLE_SCORE]>0?2:1));
    label(buf,-edge+.27f,.883f,.025f,cream,.15f,.14f);
    label("HULL",edge,.935f,.014f,aqua,.128f,0,1.3f,1);
    std::snprintf(buf,sizeof buf,"%d COINS",g.coins);
    label(buf,edge-.117f,.935f,.014f,cream,.14f,0,1,1);
    for(int j=0;j<g.maxHull();j++){
        float x=edge-j*.059f;
        hud.quad(screen(x-.057f,.889f),screen(x-.012f,.889f),screen(x,.914f),screen(x-.045f,.914f),
                 j<g.hull?coral:V(.32f,.19f,.35f));
    }
    if(opt.discipline==TIME_ATTACK)std::snprintf(clock,sizeof clock,"%.1f S",g.remaining);
    label(clock,0,.914f,.032f,opt.discipline==TIME_ATTACK&&g.remaining<5?coral:white,.14f,.1f);
    if(g.inBoss()&&opt.discipline==TIME_ATTACK)std::snprintf(buf,sizeof buf,"TIME HELD");
    else if(g.inBoss()&&opt.discipline==BOSS_RUSH)std::snprintf(buf,sizeof buf,"BOSS %d / 3",g.arena.kind+1);
    else std::snprintf(buf,sizeof buf,"%.2f KM",g.dist/1000.);
    label(buf,0,.875f,.017f,aqua,.13f,.08f,1.07f);
    rect(-edge,.848f,edge,.851f,white,.22f);
    rect(-aspect*.5f,.786f,aspect*.5f,.848f,dark,.62f);
    if(g.inBoss()){arenaHud(eye,lens,edge);return;}
    if(g.goal()){
        rect(-edge,.848f,mix(-edge,edge,low(1,float(g.progress())/g.goal())),.852f,aqua);
        const char* target=opt.discipline==BOSS_RUSH?"BOSSES":opt.level==2?"COINS":"GATES";
        std::snprintf(buf,sizeof buf,"%s  %d / %d",target,g.progress(),g.goal());
    }else if(opt.discipline==TIME_ATTACK)std::snprintf(buf,sizeof buf,"CHECKPOINT  %d M",g.nextCheckpoint-int(g.dist));
    else std::snprintf(buf,sizeof buf,"%s  /  %d GATES",courses[selection()],g.gates);
    label(buf,-edge,.806f,.015f,white,.13f,.05f,1,-1);
    label(difficultyNames[g.tier()],edge,.806f,.015f,white,.13f,.05f,1,1);
    label(zoneNames[g.zone(g.dist)],0,.805f,.016f,aqua,.14f,.05f,1.08f);
    int slot=0;
    for(int i=0;i<POWER_COUNT;++i)if(g.powers[i]>0){
        float y=.738f-.038f*slot++;
        rect(-edge-.01f,y-.009f,-edge+.222f,y+.025f,dark,.84f);
        std::snprintf(buf,sizeof buf,"%s %.0f",powerNames[i],std::ceil(g.powers[i]));
        label(buf,-edge,y,.013f,cream,.14f,0,1,-1);
    }
    if(g.pursuit>0){
        rect(edge-.214f,.704f,edge+.008f,.761f,dark,.85f);
        label("LEVIATHAN",edge,.733f,.014f,white,.14f,0,1,1);
        rect(edge-.2f,.714f,edge,.721f,white,.24f);
        rect(edge-.2f,.714f,edge-.2f+.2f*g.pursuit,.721f,coral);
    }
    // Lateral guidance stays readable when a bend hides the next marker.
    if(auto target=g.upcoming()){
        float aim=target->x*.012f,ship=g.x*.012f;
        rect(-.133f,.084f,.133f,.11f,dark,.83f);
        rect(-.12f,.096f,.12f,.099f,white,.28f);
        rect(aim-.021f,.092f,aim+.021f,.103f,aqua);
        if(target->kind==SPLIT){
            float side=target->danger*.012f;
            rect(side-.013f,.092f,side+.013f,.103f,cream);
        }
        rect(ship-.003f,.086f,ship+.003f,.109f,white);
    }
    const char* action=g.hint(touchControls);
    if(*action){
        rect(-.156f,.115f,.156f,.164f,dark,.84f);
        label(action,0,.13f,.017f,cream,.144f,.08f);
    }
    rect(-.124f,.053f,.124f,.082f,dark,.77f);
    label(g.rollCooldown>0?"ROLL CHARGING":touchControls?"ROLL READY":"SHIFT / ROLL",0,.061f,.014f,g.rollCooldown>0?coral:aqua);
    label(g.boost>.35f?"BURN":"BOOST",-edge,.096f,.015f,aqua,.126f,0,1.17f,-1);
    for(int j=0;j<15;j++){
        float x=-edge+j*.019f;
        rect(x,.056f,x+.015f,.077f,dark,.8f);
        if(g.energy*15>j)rect(x,.056f,x+.015f*low(1,g.energy*15-j),.077f,g.boost>.35f?coral:aqua);
    }
    std::snprintf(buf,sizeof buf,"%03d KM/H",int(g.speed*3.6f+.5f));
    label(buf,edge,.063f,.025f,white,.148f,.155f,1,1);
    rect(edge-.226f,.044f,edge,.049f,dark,.92f);
    rect(edge-.226f,.044f,edge-.226f+.226f*low(1,g.speed/110.f),.049f,g.boost>.35f?coral:aqua);
    auto next=g.upcoming();
    if(next&&next->kind==TURRET&&!next->fighter.resolved&&(!next->disabled||next->fighter.fired)){
        rect(-.22f,.704f,.22f,.756f,dark,.88f);
        label(next->locked?"CLIMB OR DIVE":"SEA TURRET",0,.724f,.017f,next->locked?coral:cream);
    }else if(g.incoming()>0||(g.fighting()&&g.rival.locked)){
        rect(-.22f,.704f,.22f,.756f,dark,.88f);
        float left=g.incoming()>0?g.incoming():g.rival.fighter.volley+g.bulletTime();
        std::snprintf(buf,sizeof buf,"SPREAD   %.1f S",left);
        label(buf,0,.724f,.017f,coral);
        float width=.22f*clamp(left/(Interceptor::warning+g.bulletTime()),0,1);
        rect(-width,.704f,width,.709f,coral);
    }else if(next&&next->kind==BARRIER&&!next->disabled){
        rect(-.22f,.709f,.22f,.756f,dark,.88f);
        label(touchControls?"BARRIER   HOLD FIRE":"BREAK BARRIER   HOLD J",0,.724f,.017f,cream);
    }else if(g.fighting()&&g.notice<=0){
        rect(-.22f,.704f,.22f,.756f,dark,.88f);
        label("ENEMY FIGHTER",0,.724f,.017f,cream);
    }else if(g.notice>0) {
        V col=g.flash>0?cream:g.hit>0?coral:white;
        float y=.721f+.045f*(.75f-g.notice);
        float half=.0117f*std::strlen(g.message)+.017f;
        rect(-half,y-.014f,half,y+.037f,dark,.8f);
        label(g.message,0,y-.003f,.023f,dark,.19f,.14f);
        label(g.message,0,y,.023f,col,.145f,.14f);
    }else if(g.t<1.2){
        rect(-.214f,.709f,.214f,.756f,dark,.8f);
        label(touchControls?"HOLD FIRE TO SHOOT":"J  CANNON     K  MISSILE",0,.724f,.017f,white);
    }
}

// Render a reflected copy of the meshes first. The water shader refracts this
// texture, then the normal geometry, additive effects and two bloom scales follow.
GLuint program(const char* vs,const char* fs){
    GLuint pr=glCreateProgram();
    for(int i=0;i<2;i++){
        GLuint shader=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);
        const char* source=i?fs:vs;
#ifdef __EMSCRIPTEN__
        const char* parts[]={"#version 300 es\nprecision highp float;\nprecision highp int;\n",std::strchr(source,'\n')};
        glShaderSource(shader,2,parts,nullptr);
#else
        glShaderSource(shader,1,&source,nullptr);
#endif
        glCompileShader(shader);
        GLint ok=0;glGetShaderiv(shader,GL_COMPILE_STATUS,&ok);
        if(!ok){
            char log[4096]={};glGetShaderInfoLog(shader,sizeof log,nullptr,log);
            std::cerr<<"Shader error: "<<log<<'\n';glDeleteShader(shader);glDeleteProgram(pr);return 0;
        }
        glAttachShader(pr,shader);glDeleteShader(shader);
    }
    glLinkProgram(pr);
    GLint ok=0;glGetProgramiv(pr,GL_LINK_STATUS,&ok);
    if(!ok){
        char log[4096]={};glGetProgramInfoLog(pr,sizeof log,nullptr,log);
        std::cerr<<"Link error: "<<log<<'\n';glDeleteProgram(pr);return 0;
    }
    return pr;
}
struct Target {
    GLuint fbo=0,texture=0,depth=0;
    int w=0,h=0;
    void release(){
        glDeleteTextures(1,&texture);glDeleteFramebuffers(1,&fbo);glDeleteRenderbuffers(1,&depth);
        fbo=texture=depth=0;
    }
    void bind(){
        glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);
    }
    bool allocate(int width,int height,bool z){
        release();w=width;h=height;
        glGenFramebuffers(1,&fbo);bind();
        glGenTextures(1,&texture);glBindTexture(GL_TEXTURE_2D,texture);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,w,h,0,GL_RGBA,GL_FLOAT,nullptr);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,texture,0);
        if(z){
            glGenRenderbuffers(1,&depth);glBindRenderbuffer(GL_RENDERBUFFER,depth);
            glRenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT24,w,h);
            glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        }
        return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    }
};
struct Renderer {
    Target mirror,scene,a,b;
    GLuint vao=0,vbo=0,geo=0,ocean=0,blur=0,finish=0;
    bool init(){
        glGenVertexArrays(1,&vao);glBindVertexArray(vao);
        glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,sizeof(Vertex),nullptr);
        glVertexAttribPointer(1,4,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)sizeof(V));
        glEnableVertexAttribArray(0);glEnableVertexAttribArray(1);
        geo=program(geoVS,geoFS);ocean=program(quadVS,oceanFS);
        blur=program(quadVS,blurFS);finish=program(quadVS,finishFS);
        if(!geo||!ocean||!blur||!finish)return false;
        glUseProgram(finish);glUniform1i(glGetUniformLocation(finish,"glow"),1);
        return true;
    }
    void release(){
        mirror.release();scene.release();a.release();b.release();
        glDeleteProgram(geo);glDeleteProgram(ocean);glDeleteProgram(blur);glDeleteProgram(finish);
        glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);
    }
    void quad(GLuint texture){
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
        glDrawArrays(GL_TRIANGLES,0,3);
    }
    bool frame(int width,int height){
        // Preserve the play field in portrait windows, and limit the HDR buffer at 4K.
        int h=int(low(float(height),width/1.28f)),w=int(low(float(width),h*2.45f));
        if(h<16||w<16)return true;
        float scale=low(1,low(1920.f/w,1080.f/h));
#ifdef __EMSCRIPTEN__
        scale=low(scale,browser.heightLimit/float(h));
        browser.renderHeight=int(h*scale);
#endif
        int rw=int(w*scale),rh=int(h*scale);
        aspect=float(w)/h;
        if(rw!=scene.w||rh!=scene.h){
            if(!mirror.allocate(rw/2,rh/2,true)||!scene.allocate(rw,rh,true)||
               !a.allocate(rw/4,rh/4,false)||!b.allocate(rw/4,rh/4,false)){
                std::cerr<<"Unable to allocate HDR framebuffer.\n";return false;
            }
        }
        Game& g=game;
        world.v.clear();fx.v.clear();hud.v.clear();
        if(g.inBoss())drawArena();
        else {scenery();gates();drawHazards();}
        if(!g.blinkOff())jet();
        particles();drawShots();
        float shake=g.hit*g.hit*.18f;
        V eye(g.x*.79f+shake*std::sin(g.t*71),3.96f+(g.lift<0?1.f:.69f)*g.lift+shake*std::cos(g.t*60),-8.65f);
        float lens=(g.mode==TITLE?.868f:.945f-.045f*(g.cruise()-25.f)/35.f)-.096f*g.boost;
        if(g.inBoss()){eye.y=g.arena.player.y+2.85f;lens=.84f-g.boost*.07f;}
        drawInterface(eye,lens);
        float curveS[3],curveC[3];
        const float amp[]={8.6f,3.8f,1.3f},offset[]={.4f,1.7f,-.9f},period[]={168,105,60};
        for(int i=0;i<3;i++){
            float phase=float(std::fmod(g.dist,8400.))*(TAU/period[i])+offset[i];
            curveS[i]=g.inBoss()?0:amp[i]*std::sin(phase);
            curveC[i]=g.inBoss()?0:amp[i]*std::cos(phase);
        }
        auto camera=[&](GLuint pr){
            glUseProgram(pr);
            glUniform3fv(glGetUniformLocation(pr,"curveSin"),1,curveS);
            glUniform3fv(glGetUniformLocation(pr,"curveCos"),1,curveC);
            glUniform4f(glGetUniformLocation(pr,"view"),aspect,lens,.552f,g.t);
            glUniform3f(glGetUniformLocation(pr,"eye"),eye.x,eye.y,eye.z);
        };
        mirror.bind();glClearColor(0,0,0,0);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        camera(geo);
        glUniform1i(glGetUniformLocation(geo,"overlay"),0);
        glUniform1f(glGetUniformLocation(geo,"flip"),-1);
        world.upload();
        world.draw();
        scene.bind();glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glUniform1f(glGetUniformLocation(geo,"flip"),1);
        world.draw();
        // Shade only uncovered pixels, keeping opaque depth for particles.
        glDepthMask(GL_FALSE);glDepthFunc(GL_LEQUAL);
        camera(ocean);
        const V skies[]={white,V(.7f,1,1.25f),V(.79f,.83f,1.6f),V(.64f,.45f,1.32f),
                         V(.22f,.54f,.9f),white,V(1.36f,.54f,.37f),V(.35f,1.37f,1.1f),white};
        int from=g.zone(g.dist-45),to=g.zone(g.dist+45);
        float fade=zoneBlend();
        V tint=lerp(skies[from],skies[to],fade);
        int special=(from==5||from==8)?from:to;
        if(g.inBoss()){
            special=g.arena.kind==1?5:g.arena.kind==2?8:0;fade=1;
            tint=g.arena.kind==0?V(.74f,.86f,.98f):g.arena.kind==1?V(.77f,.95f,1.1f):V(.71f,.62f,.91f);
        }
        glUniform4f(glGetUniformLocation(ocean,"arenaView"),g.arena.player.x,g.arena.player.z,g.arena.heading,g.inBoss()?1.f:0.f);
        glUniform3f(glGetUniformLocation(ocean,"tint"),tint.x,tint.y,tint.z);
        glUniform1f(glGetUniformLocation(ocean,"dive"),smooth(-g.lift*.5f));
        glUniform1i(glGetUniformLocation(ocean,"theme"),special==5?1:special==8?2:0);
        glUniform1f(glGetUniformLocation(ocean,"blend"),g.inBoss()||from==to?1:special==from?1-fade:fade);
        glUniform1f(glGetUniformLocation(ocean,"travel"),g.inBoss()?0.f:float(std::fmod(g.dist,8192.)));
        quad(mirror.texture);
        glDepthFunc(GL_LESS);glUseProgram(geo);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE);
        fx.upload();
        fx.draw();
        glDisable(GL_BLEND);glDepthMask(GL_TRUE);glDisable(GL_DEPTH_TEST);
        glUseProgram(blur);
        GLint step=glGetUniformLocation(blur,"stepUV"),first=glGetUniformLocation(blur,"first");
        a.bind();glUniform1i(first,1);glUniform2f(step,1.f/rw,1.f/rh);quad(scene.texture);
        glUniform1i(first,0);
        for(int i=0;i<2;i++){
            float r=i?2.2f:1.f;
            b.bind();glUniform2f(step,r/a.w,0);quad(a.texture);
            a.bind();glUniform2f(step,0,r/b.h);quad(b.texture);
        }
        glBindFramebuffer(GL_FRAMEBUFFER,0);glClear(GL_COLOR_BUFFER_BIT);
        glViewport((width-w)/2,(height-h)/2,w,h);
        glUseProgram(finish);
        glUniform1f(glGetUniformLocation(finish,"brightness"),opt.brightness*.01f);
        glUniform4f(glGetUniformLocation(finish,"effect"),g.boost,g.mode==PLAY?g.hit:0.f,
                    g.mode==RESULT?.60f:g.mode==PAUSED?.29f:0.f,g.t);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,a.texture);
        quad(scene.texture);
        glUseProgram(geo);glUniform1i(glGetUniformLocation(geo,"overlay"),1);
        glEnable(GL_BLEND);glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        hud.upload();hud.draw();glDisable(GL_BLEND);
        return true;
    }
};

void toggleFullscreen(GLFWwindow* window){
#ifdef __EMSCRIPTEN__
    EM_ASM({
        if(!document.fullscreenEnabled)return;
        const request=document.fullscreenElement ? document.exitFullscreen() : document.documentElement.requestFullscreen();
        request.catch(console.warn);
    });
#else
    static int x=64,y=64,w=1280,h=720;
    if(glfwGetWindowMonitor(window))glfwSetWindowMonitor(window,nullptr,x,y,w,h,GLFW_DONT_CARE);
    else{
        GLFWmonitor* mon=glfwGetPrimaryMonitor();
        const GLFWvidmode* m=mon?glfwGetVideoMode(mon):nullptr;
        if(!m)return;
        glfwGetWindowPos(window,&x,&y);glfwGetWindowSize(window,&w,&h);
        glfwSetWindowMonitor(window,mon,0,0,m->width,m->height,m->refreshRate);
    }
    opt.fullscreen=glfwGetWindowMonitor(window)!=nullptr;
    opt.save();
    glfwSwapInterval(1);
#endif
}
void go(Mode mode){
    page();
    if(mode==PAUSED)flight.flush();
    if(mode==PAUSED||(mode==PLAY&&game.mode==PAUSED))game.mode=mode;
    else startRun(mode);
}
void change(GLFWwindow* window,Action a,int d){
    switch(a){
        case MODEL:case PAINT:case TRAIL:
            preview[nav.row]=(preview[nav.row]+d+4)%4;audio.play(MOVE);return;
        case COURSE:{
            int pick=(selection()+d+8)%8;
            opt.level=pick<=3?pick:0;
            opt.discipline=opt.level?CAMPAIGN:pick?pick-2:ENDLESS;
            game.reset(TITLE);break;
        }
        case DIFFICULTY:opt.difficulty=(opt.difficulty+d+6)%6;game.reset(TITLE);break;
        case TOUCH_LAYOUT:opt.buttons=!opt.buttons;break;
        case SENSITIVITY:opt.sensitivity=int(clamp(opt.sensitivity+10*d,0,100));break;
        case VOLUME:opt.volume=int(clamp(opt.volume+10*d,0,100));break;
        case BRIGHTNESS:opt.brightness=int(clamp(opt.brightness+10*d,50,150));break;
        case PACE:opt.pace=int(clamp(opt.pace+5*d,75,125));break;
        case DEFAULTS:opt.defaults();if(opt.fullscreen)toggleFullscreen(window);break;
        case FULLSCREEN:toggleFullscreen(window);audio.play(MOVE);return;
        default:return;
    }
    opt.save();
    audio.play(MOVE);
}
void back(){
    if(nav.page==ROOT)return;
    int row=nav.page==OPTIONS?0:1;
    page(ROOT,nav.page==HANGAR?3:nav.page==LOGBOOK?4:(game.mode==TITLE?5:2)+row);
}
void activate(GLFWwindow* window,int d=1){
    Action a=rows()[nav.row].action;
    if(nav.page==HANGAR&&nav.row<4){
        bool ok=profile.equip(nav.row,nav.row==3?0:preview[nav.row]);
        audio.play(ok?PERFECT:IMPACT);
        if(ok)game.reset(TITLE);
        return;
    }
    if(adjustable(a)||a==DEFAULTS){change(window,a,d);return;}
    audio.play(ACCEPT);
    switch(a){
        case GARAGE:
            preview[0]=profile.jet;preview[1]=profile.paint;preview[2]=profile.trail;
            page(HANGAR);break;
        case LOG:profile.refresh();page(LOGBOOK);break;
        case NEXT:++opt.level;opt.save();startRun(PLAY);break;
        case RESTART:case FLY:startRun(PLAY);break;
        case RESUME:go(PLAY);break;
        case SETTINGS:page(OPTIONS);break;
        case GUIDE:page(HELP);break;
        case BACK:back();break;
        case HOME:go(TITLE);break;
#ifndef __EMSCRIPTEN__
        case QUIT:glfwSetWindowShouldClose(window,GLFW_TRUE);break;
#endif
        default:break;
    }
}
void key(GLFWwindow* window,int k,int,int action,int){
    if(action!=GLFW_PRESS&&action!=GLFW_REPEAT)return;
#ifdef __EMSCRIPTEN__
    browser.redraw=true;
#endif
    bool press=action==GLFW_PRESS;
    if(press&&k==GLFW_KEY_F11){toggleFullscreen(window);return;}
    if(press&&k==GLFW_KEY_ESCAPE){
        if(nav.page!=ROOT)back();
        else if(game.mode==PLAY)go(PAUSED);
        else if(game.mode==PAUSED)go(PLAY);
        else if(game.mode==RESULT)go(TITLE);
#ifndef __EMSCRIPTEN__
        else nav.row=rowCount()-1;
#endif
        audio.play(MOVE);return;
    }
    if(press&&k==GLFW_KEY_P&&nav.page==ROOT&&(game.mode==PLAY||game.mode==PAUSED)){
        go(game.mode==PLAY?PAUSED:PLAY);audio.play(MOVE);return;
    }
    if(press&&k==GLFW_KEY_R&&game.mode!=TITLE&&nav.page==ROOT){
        startRun(PLAY);audio.play(ACCEPT);return;
    }
    if(game.mode==PLAY)return;
    if(k==GLFW_KEY_UP||k==GLFW_KEY_DOWN){
        nav.row=(nav.row+(k==GLFW_KEY_UP?-1:1)+rowCount())%rowCount();audio.play(MOVE);
    }else if(k==GLFW_KEY_LEFT||k==GLFW_KEY_RIGHT){
        Action a=rows()[nav.row].action;
        if(adjustable(a)&&(press||a!=FULLSCREEN))change(window,a,k==GLFW_KEY_LEFT?-1:1);
    }else if(press&&(k==GLFW_KEY_ENTER||k==GLFW_KEY_KP_ENTER))activate(window);
}
void pointer(GLFWwindow* window,double x,double y,bool click){
    if(game.mode==PLAY)return;
#ifdef __EMSCRIPTEN__
    browser.redraw=true;
#endif
    int w,h;glfwGetWindowSize(window,&w,&h);
    if(w<=0||h<=0)return;
    float unitHeight=low(float(h),w/1.28f);
    float px=float(x-.5*w)/unitHeight,py=.5f-float(y-.5*h)/unitHeight;
    float l=game.mode==RESULT?-panelWidth*.5f:leftSide();
    if(px<l+.012f||px>l+panelWidth-.012f)return;
    for(int i=0;i<rowCount();++i){
        if(std::fabs(py-rowY(i))>(rowCount()>6?.03f:.034f))continue;
        nav.row=i;
        if(!click)return;
        Action a=rows()[i].action;
        if(nav.page==HANGAR&&adjustable(a)&&px>l+panelWidth-.30f){
            change(window,a,px<l+panelWidth-.148f?-1:1);return;
        }
        float track=(px-(l+panelWidth-.245f))/.092f;
        if((a==SENSITIVITY||a==VOLUME||a==BRIGHTNESS||a==PACE)&&track>=0&&track<=1){
            int notch=int(10.f*track+.5f);
            if(a==SENSITIVITY)opt.sensitivity=notch*10;
            if(a==VOLUME)opt.volume=notch*10;
            if(a==BRIGHTNESS)opt.brightness=50+notch*10;
            if(a==PACE)opt.pace=75+notch*5;
            opt.save();audio.play(MOVE);
        }else activate(window,px<l+panelWidth-.148f&&px>l+.232f?-1:1);
        return;
    }
}
void hover(GLFWwindow* window,double x,double y){pointer(window,x,y,false);}
bool gunMouse=false,missileMouse=false;
void mouse(GLFWwindow* window,int button,int action,int){
    if(button==GLFW_MOUSE_BUTTON_LEFT)gunMouse=game.mode==PLAY&&action==GLFW_PRESS;
    if(button==GLFW_MOUSE_BUTTON_RIGHT)missileMouse=game.mode==PLAY&&action==GLFW_PRESS;
    if(button!=GLFW_MOUSE_BUTTON_LEFT||action!=GLFW_PRESS)return;
    double x,y;glfwGetCursorPos(window,&x,&y);pointer(window,x,y,true);
}
void focus(GLFWwindow*,int focused){
    if(!focused)gunMouse=missileMouse=false;
    if(!focused&&game.mode==PLAY){go(PAUSED);audio.stop();}
}

#ifdef __EMSCRIPTEN__
extern "C" EMSCRIPTEN_KEEPALIVE void touchMenu(int action,int x,int y){
    if(action==0)pointer(glfwGetCurrentContext(),x,y,true);
    else{
        const int keys[]={0,GLFW_KEY_P,GLFW_KEY_ESCAPE,GLFW_KEY_ENTER,GLFW_KEY_LEFT,
                          GLFW_KEY_RIGHT,GLFW_KEY_UP,GLFW_KEY_DOWN};
        if(action>0&&action<9)key(glfwGetCurrentContext(),keys[action],0,GLFW_PRESS,0);
    }
}
#endif
void error(int,const char* msg){std::cerr<<"GLFW: "<<msg<<'\n';}
} // namespace wake

int main(int argc,char** argv){
    using namespace wake;
    glfwSetErrorCallback(error);
    if(!glfwInit())return 1;
#ifndef __EMSCRIPTEN__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT,GLFW_TRUE);
#endif
    glfwWindowHint(GLFW_SAMPLES,4);
    static GLFWwindow* window=glfwCreateWindow(1280,720,"Solar Wake",nullptr,nullptr);
    if(!window){glfwTerminate();return 1;}
    glfwMakeContextCurrent(window);
#ifdef __EMSCRIPTEN__
    if(!emscripten_webgl_enable_extension(emscripten_webgl_get_current_context(),"EXT_color_buffer_float")){
        EM_ASM({ Module.fail("This GPU needs WebGL 2 with HDR support. Check browser hardware acceleration."); });
        return 1;
    }
#else
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cerr<<"Failed to load OpenGL 3.3.\n";glfwDestroyWindow(window);glfwTerminate();return 1;
    }
    glfwSwapInterval(1);
#endif
    glfwSetCursorPosCallback(window,hover);glfwSetMouseButtonCallback(window,mouse);
    glfwSetKeyCallback(window,key);
#ifdef __EMSCRIPTEN__
    // Emscripten GLFW releases keys on blur but doesn't forward focus changes.
    emscripten_set_blur_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW,nullptr,false,
        [](int,const EmscriptenFocusEvent*,void*)->bool{focus(nullptr,0);return false;});
#else
    glfwSetWindowFocusCallback(window,focus);
#endif
    static Renderer renderer;
    static bool ok=renderer.init();
    opt.load(argc>0?argv[0]:"");opt.applyTouchSettings();
    audio.prepare();
#ifdef __EMSCRIPTEN__
    opt.fullscreen=false;
#else
    if(opt.fullscreen)toggleFullscreen(window);
#endif
    game.best=scores.load(argc>0?argv[0]:"");
    profile.load(argv[0]);flight.savedBest=game.best;
    startRun(TITLE);
    static double last=glfwGetTime(),accum=0;
    static constexpr double step=1./120.;
    static auto frame=[](){
#ifdef __EMSCRIPTEN__
        touchControls=EM_ASM_INT({return !!Module.touchEnabled;});
        browser.resize(window,touchControls);
        // Keep short taps until at least one simulation step has consumed them.
        static int taps=0;
        if(touchControls)taps|=EM_ASM_INT({return Module.readTouch($0);},int(game.mode==PLAY));
        if(game.mode!=PLAY)taps=0;
        bool fullscreen=EM_ASM_INT({ return !!document.fullscreenElement; });
        if(opt.fullscreen!=fullscreen)browser.redraw=true;
        opt.fullscreen=fullscreen;
        if(!browser.redraw&&(game.mode==PAUSED||game.mode==RESULT)){
            last=glfwGetTime();
            return;
        }
#endif
        glfwPollEvents();
        int w=0,h=0;glfwGetFramebufferSize(window,&w,&h);
        if(w<=0||h<=0){glfwWaitEvents();last=glfwGetTime();return;}
        double now=glfwGetTime();
#ifdef __EMSCRIPTEN__
        browser.sample(now-last,game.mode==PLAY,touchControls);
        browser.redraw=game.mode==PLAY||game.mode==TITLE;
#endif
        accum+=clamp(float(now-last),0,.2f);last=now;
        auto held=[&](int k){
#ifdef __EMSCRIPTEN__
            if(taps){
                const int buttons[]={GLFW_KEY_LEFT,GLFW_KEY_RIGHT,GLFW_KEY_UP,GLFW_KEY_DOWN,
                                     GLFW_KEY_SPACE,GLFW_KEY_LEFT_SHIFT,GLFW_KEY_J,GLFW_KEY_K};
                for(int i=0;i<8;i++)if(k==buttons[i]&&(taps&(1<<i)))return true;
            }
#endif
            return glfwGetKey(window,k)==GLFW_PRESS;
        };
        float steer=int(held(GLFW_KEY_RIGHT)||held(GLFW_KEY_D))-int(held(GLFW_KEY_LEFT)||held(GLFW_KEY_A));
#ifdef __EMSCRIPTEN__
        if(touchControls&&game.mode==PLAY&&steer==0)
            steer=float(EM_ASM_DOUBLE({return Module.steerAxis;}));
#endif
        while(accum>=step){
            bool racing=game.mode==PLAY;
            game.tick(float(step),steer,held(GLFW_KEY_SPACE),held(GLFW_KEY_W)||held(GLFW_KEY_UP),
                      held(GLFW_KEY_S)||held(GLFW_KEY_DOWN),held(GLFW_KEY_LEFT_SHIFT)||held(GLFW_KEY_RIGHT_SHIFT),
                      held(GLFW_KEY_J)||gunMouse,held(GLFW_KEY_K)||missileMouse);
            if(racing)flight.update();
            accum-=step;
#ifdef __EMSCRIPTEN__
            if(accum<step)taps=0;
#endif
        }
        ok=renderer.frame(w,h);
        glfwSwapBuffers(window);
#ifndef __EMSCRIPTEN__
        // The paused and results screens change only in response to input.
        if(ok&&(game.mode==PAUSED||game.mode==RESULT)&&!glfwWindowShouldClose(window)){
            glfwWaitEvents();
            last=glfwGetTime();
        }
#endif
    };
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop([](){
        if(ok)frame();
        else{
            emscripten_cancel_main_loop();
            flight.flush();audio.stop();renderer.release();
            EM_ASM({ Module.fail("Could not render Solar Wake on this GPU."); });
        }
    },0,true);
#else
    while(ok&&!glfwWindowShouldClose(window))frame();
    flight.flush();audio.stop();renderer.release();glfwDestroyWindow(window);glfwTerminate();
#endif
    return ok?0:1;
}
