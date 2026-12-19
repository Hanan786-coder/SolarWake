// Mirror the game's small text files into origin-local storage at checkpoints.
EM_JS(void, restoreFile, (const char* path), {
    try {
        const name=UTF8ToString(path);
        const data=localStorage.getItem(name);
        if(data!==null) FS.writeFile(name,data);
    } catch(e) { console.warn(e); }
});
EM_JS(int, persistFile, (const char* path), {
    try {
        const name=UTF8ToString(path);
        localStorage.setItem(name,FS.readFile(name,{encoding:'utf8'}));
        return 1;
    } catch(e) { return 0; }
});
EM_JS(int, playSamples, (int cue,int volume,const char* pcm,int count), {
    try {
        const ctx=Module.audio ||= new AudioContext();
        if(ctx.state==='suspended') ctx.resume();
        if(Module.volume!==volume){
            Module.clips=[];
            Module.volume=volume;
        }
        if(!Module.clips[cue]){
            const clip=ctx.createBuffer(1,count,22050);
            const samples=clip.getChannelData(0);
            for(let i=0;i<count;i++) samples[i]=HEAP16[(pcm>>1)+i]/32768;
            Module.clips[cue]=clip;
        }
        const voice=Module.voice=ctx.createBufferSource();
        voice.buffer=Module.clips[cue];
        voice.connect(ctx.destination);
        voice.start();
        return 1;
    } catch(e) { return 0; }
});

struct Browser {
    bool redraw=true;
    int heightLimit=1080,renderHeight=1080;
    int frames=0,slow=0,stable=0;
    double elapsed=0;
    void resize(GLFWwindow* window,bool touch){
        int w,h;
        glfwGetWindowSize(window,&w,&h);
        int width=EM_ASM_INT({return innerWidth;});
        int height=EM_ASM_INT({return innerHeight;});
        // In portrait, leave room for the controls outside the game canvas.
        if(touch&&width<=height)height=int(width/1.28f);
        if(width>0&&height>0&&(w!=width||h!=height)){
            glfwSetWindowSize(window,width,height);
            redraw=true;
        }
    }
    // Only scale the 3D passes. Leave the HUD and the simulation untouched.
    void sample(double dt,bool playing,bool touch){
        if(!playing||dt>.25){
            elapsed=0;frames=slow=stable=0;
            return;
        }
        elapsed+=dt;
        ++frames;
        if(dt>.022)++slow;
        if(elapsed<1.5)return;
        if(slow>frames/5){
            int floorHeight=touch?270:480;
            heightLimit=std::max(floorHeight,std::min(heightLimit,renderHeight)-(touch?90:120));
            stable=0;
        }else if(slow<=1&&elapsed/frames<.018){
            if(++stable>=6){
                heightLimit=std::min(1080,heightLimit+(touch?90:120));
                stable=0;
            }
        }else stable=0;
        elapsed=0;frames=slow=0;
    }
} browser;
