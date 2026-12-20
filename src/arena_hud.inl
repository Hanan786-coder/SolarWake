// Included in namespace wake after gunsight(). The course camera bend is off here.
void arenaHud(V eye,float lens,float edge){
    const auto& a=game.arena;
    const V coral(1,.33f,.39f),amber(1,.84f,.42f),muted(.68f,.72f,.87f);
    char buf[80];
    auto banner=[](const char* text,float y,float h,V ink){
        float half=.5f*h*std::strlen(text)+.025f;
        rect(-half,y-.012f,half,y+h+.012f,dark,.87f);
        label(text,0,y,h,ink,.14f,.06f);
    };
    if(a.dying>0){
        banner("GUARDIAN DOWN",.72f,.034f,mint);
        return;
    }

    bool shield=a.shielded(),open=shield||a.exposed;
    bool aimed=a.aimed(),locked=a.locked();
    V cue=!open?muted:aimed?mint:amber;
    rect(-.397f,.762f,.397f,.848f,dark,.83f);
    label(game.enemy(),-.374f,.80f,.027f,white,.15f,.16f,1.08f,-1);
    if(shield)std::snprintf(buf,sizeof buf,"BREAK TURRETS   %d",(a.turrets[0]>0)+(a.turrets[1]>0));
    else std::snprintf(buf,sizeof buf,"%s",open?"CORE OPEN":"CORE SHIELDED");
    label(buf,0,.802f,.018f,shield?amber:open?mint:muted,.14f);
    std::snprintf(buf,sizeof buf,"%d / %d",game.bossHP,a.maxHP);
    label(buf,.374f,.802f,.019f,white,.14f,0,1,1);
    rect(-.374f,.774f,.374f,.786f,white,.19f);
    rect(-.374f,.774f,-.374f+.748f*game.bossHP/a.maxHP,.786f,game.hitMarker>0?white:coral);

    // Replace the short flight lesson with the next action as soon as danger appears.
    float until=a.period-a.phase;
    const char* beamDodge=a.beamStart.y>20?"DIVE OR ROLL":"CLIMB OR ROLL";
    if(a.laser>0){
        std::snprintf(buf,sizeof buf,"LASER   %s",beamDodge);
        banner(buf,.707f,.023f,coral);
    }else if(until<=1.3f){
        const char* attack=shield?"BARRAGE":a.kind==1?"MISSILES":"LASER";
        const char* evade=shield||a.kind==1?"ROLL OR BOOST":beamDodge;
        std::snprintf(buf,sizeof buf,"%s  %.1f S   /   %s",attack,until,evade);
        banner(buf,.707f,.021f,coral);
        float w=.27f*clamp(until/1.3f,0,1);
        rect(-w,.691f,w,.697f,coral);
    }else if(a.incoming>0){
        std::snprintf(buf,sizeof buf,"%d INCOMING   /   ROLL OR BOOST",a.incoming);
        banner(buf,.707f,.021f,coral);
    }else if(a.time<4){
        banner(touchControls?opt.buttons?"ARROWS TO TURN AND CLIMB   /   HOLD FIRE":"DRAG TO TURN AND CLIMB   /   HOLD FIRE":
              "A/D TURN   W/S HEIGHT   HOLD J TO FIRE",.707f,.017f,white);
    }

    V p=a.local(a.target());
    float scale=lens/high(.1f,p.z-eye.z);
    float x=(p.x-eye.x)*scale,y=.552f+(p.y-eye.y)*scale;
    float half=clamp(scale*(shield?1.65f:2.25f),.032f,.066f);
    bool behind=p.z<=0;
    bool side=behind||std::fabs(x)+half>edge;
    bool vertical=y+half>.682f||y-half<.155f;
    // A rear target needs a turn cue even when it is directly on the tail.
    if(side||vertical){
        float turn=p.x<0?-1.f:1.f;
        float up=p.y>a.player.y?1.f:-1.f;
        V dir=side?V(turn,0):V(0,up);
        V tip=side?V(turn*(edge-(touchControls?.13f:.03f)),.526f):
                   V(clamp(x,-.25f,.25f),up>0?.663f:.205f);
        V center=tip-dir*.109f;
        rect(center.x-.081f,center.y-.023f,center.x+.081f,center.y+.023f,dark,.87f);
        label(side?(behind?"BEHIND":"TURN"):(up>0?"CLIMB":"DIVE"),center.x,center.y-.009f,.018f,amber,.14f);
        for(int i:{-1,1}){
            V end=tip-dir*.022f+V(-dir.y,dir.x)*(.017f*i);
            line(tip.x,tip.y,end.x,end.y,.011f,dark,.84f);
            line(tip.x,tip.y,end.x,end.y,.005f,amber);
        }
    }else{
        if(shield){
            float hp=a.turrets[a.selected()]/14.f;
            rect(x-half,y-half-.012f,x+half,y-half-.005f,dark);
            rect(x-half,y-half-.011f,x-half+2*half*hp,y-half-.006f,amber);
        }
        for(int i:{-1,1})for(int j:{-1,1}){
            float u=x+i*half,v=y+j*half;
            line(u,v,u-i*.017f,v,.007f,dark,.8f);
            line(u,v,u,v-j*.017f,.007f,dark,.8f);
            line(u,v,u-i*.017f,v,.0035f,cue);
            line(u,v,u,v-j*.017f,.0035f,cue);
            if(game.hitMarker>0)
                line(x+i*.009f,y+j*.009f,x+i*.021f,y+j*.021f,.004f,white);
        }
        if(!aimed&&std::fabs(p.y-a.player.y)>(aimAssist()?3.5f+.17f*p.z:2.65f)){
            float h=y>.54f?y-half-.045f:y+half+.019f;
            float u=clamp(x,-edge+.062f,edge-.062f);
            rect(u-.062f,h-.008f,u+.062f,h+.025f,dark,.85f);
            label(p.y>a.player.y?"CLIMB":"DIVE",u,h,.017f,amber,.14f);
        }
    }
    float depth=clamp(p.z,12,110);
    float ax=-eye.x*lens/(depth-eye.z),ay=.552f+(a.player.y-eye.y)*lens/(depth-eye.z);
    for(int i:{-1,1}){
        line(ax+i*.009f,ay,ax+i*.021f,ay,.003f,aimed?cue:white);
        line(ax,ay+i*.009f,ax,ay+i*.016f,.003f,aimed?cue:white);
    }

    // Keep all four gauges below the touch stick and action buttons.
    auto gauge=[](float x,const char* text,float fill,V color){
        label(text,x,.062f,.017f,color,.14f);
        rect(x-.09f,.042f,x+.09f,.049f,white,.21f);
        rect(x-.09f,.042f,x-.09f+.18f*clamp(fill,0,1),.049f,color);
    };
    rect(-.436f,.027f,.436f,.095f,dark,.82f);
    gauge(-.315f,touchControls?"BOOST":"SPACE BOOST",game.energy,game.boost>.35f?amber:mint);
    gauge(-.105f,game.rollCooldown>0?"CHARGING":touchControls?"ROLL READY":"SHIFT ROLL",
          1-game.rollCooldown/1.32f,game.rollCooldown>0?muted:mint);
    gauge(.105f,touchControls?"CANNON":"J CANNON",1-game.gunCooldown/.125f,aimed?cue:white);
    if(game.missileCooldown>0)std::snprintf(buf,sizeof buf,"RELOAD %.1f",game.missileCooldown);
    else std::snprintf(buf,sizeof buf,"%s%s",touchControls?"":"K ",!aimAssist()?"MANUAL":locked?"LOCKED":"NO LOCK");
    gauge(.315f,buf,1-game.missileCooldown/Game::reload,game.missileCooldown>0?ice:locked?amber:muted);
    if(opt.discipline==ZEN){
        banner("HOLD BOOST + ROLL TO SKIP",.119f,.016f,white);
        if(a.skip>0)rect(-.2f,.104f,-.2f+.4f*a.skip/.45f,.11f,mint);
    }
}
