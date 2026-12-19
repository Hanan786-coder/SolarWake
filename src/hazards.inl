namespace hazardArt {

const V armor(.032f,.046f,.092f), titanium(.19f,.26f,.37f), glass(.041f,.19f,.28f);
const V dangerLight(2.25f,.18f,.10f), warningLight(2.2f,.77f,.11f);

void block(V center,V size,V color){
    V a=center+V(-size.x,-size.y,-size.z), b=center+V(size.x,-size.y,-size.z);
    V c=center+V(size.x,size.y,-size.z), d=center+V(-size.x,size.y,-size.z);
    V back(0,0,2*size.z);
    world.quad(a,b,c,d,color*.75f);
    world.quad(a,b,b+back,a+back,color*.45f);
    world.quad(d,c,c+back,d+back,color*1.18f);
    world.quad(a,d,d+back,a+back,color*.85f);
    world.quad(b,c,c+back,b+back,color*.58f);
    world.quad(a+back,b+back,c+back,d+back,color*.69f);
}

void ribbon(Batch& batch,V a,V b,float width,V color,float alpha=1){
    V normal=unit(cross(b-a,V(0,1,0)))*(width*.5f);
    batch.quad(a-normal,b-normal,b+normal,a+normal,color,alpha);
}

void rim(Batch& batch,V center,V radius,V width,float angle,float sweep,int segments,V color,float alpha=1){
    V a(std::cos(angle),std::sin(angle),0);
    for(int i=1;i<=segments;++i){
        float next=angle+sweep*float(i)/segments;
        V b(std::cos(next),std::sin(next),0);
        V p(a.x*radius.x,a.y*radius.y,a.y*radius.z);
        V q(b.x*radius.x,b.y*radius.y,b.y*radius.z);
        V da(a.x*width.x,a.y*width.y,a.y*width.z);
        V db(b.x*width.x,b.y*width.y,b.y*width.z);
        batch.quad(center+p,center+q,center+q+db,center+p+da,color,alpha);
        a=b;
    }
}

void signal(V center,float w,float h,V color){
    block(center,V(w,h,.12f),armor);
    V face=center-V(0,0,.125f);
    for(int i=-1;i<=1;++i){
        V p=face+V(i*w*.51f,0,0);
        world.beam(p-V(.09f,h*.42f),p+V(.09f,h*.42f),.095f,color);
    }
}

void marker(V center,float half,V c,int direction){
    for(int s=-1;s<=1;s+=2){
        V post=center+V(s*half,0,0);
        world.beam(post-V(0,.44f),post+V(0,.44f),.12f,c*1.2f);
        world.beam(post+V(0,.44f),post+V(-s*.4f,.64f),.10f,c*1.2f);
        world.beam(post-V(0,.44f),post+V(-s*.4f,-.64f),.10f,c*1.2f);
    }
    if(direction==0)return;
    for(int i=0;i<2;++i){
        V tip=center+V(0,direction*(.50f+i*.36f),-.04f);
        world.beam(tip+V(-.38f,-direction*.23f),tip,.092f,c*1.25f);
        world.beam(tip,tip+V(.38f,-direction*.23f),.092f,c*1.25f);
    }
}

void wakeRing(V center,float r,V c,float t){
    for(int i=0;i<3;++i)
        rim(fx,center,V(r,0,r),V(.12f,0,.12f),t+i*TAU/3,1.65f,7,c,.57f);
}

void pylon(V p,float h,V color){
    block(p+V(0,h*.47f),V(.41f,h*.53f,.47f),titanium*.51f);
    block(p+V(0,h*.96f),V(.56f,.19f,.57f),armor);
    block(p+V(0,.24f),V(.57f,.25f,.68f),armor);
    world.beam(p+V(0,.52f,-.476f),p+V(0,h-.24f,-.476f),.10f,color*.76f);
    world.gem(p+V(0,h+.17f),.17f,.21f,color,PI/6);
}

void laser(const Gate& g,float time){
    V color=g.disabled?ice*.29f:dangerLight;
    float h=g.top-g.bottom;
    for(int s=-1;s<=1;s+=2){
        V foot(s*10.15f,0,g.z);
        pylon(foot,high(1.6f,g.top+.52f),color);
        block(V(foot.x,(g.top+g.bottom)*.5f,g.z),V(.65f,h*.5f+.13f,.33f),armor);
        signal(V(foot.x,g.top+.48f,g.z-.33f),.43f,.20f,color);
    }
    if(g.disabled)return;
    for(int i=0;i<4;++i){
        float k=i==0?0:i==3?1:std::fmod(time*.65f+i*.34f,1.f);
        float y=mix(g.bottom+.05f,g.top-.05f,k);
        V a(-9.55f,y,g.z),b(9.55f,y,g.z);
        world.beam(a,b,i==0||i==3?.095f:.038f,color);
    }
    fx.quad(V(-9.55f,g.bottom,g.z),V(9.55f,g.bottom,g.z),V(9.55f,g.top,g.z),
            V(-9.55f,g.top,g.z),color,.13f);
}

void wave(const Gate& g,float time){
    for(int i=0;i<16;++i){
        float x=-10.8f+i*1.35f;
        auto crest=[&](float u){return V(u,g.top-.15f*(1+std::sin(u*1.4f+time*4)),
                                               g.z-.54f+.31f*std::sin(u*.89f-time*2));};
        V a=crest(x),b=crest(x+1.35f);
        V footA(a.x,g.bottom,g.z+2.2f),footB(b.x,g.bottom,g.z+2.2f);
        V lipA=a+V(0,-.44f,-.77f),lipB=b+V(0,-.44f,-.77f);
        V c=lerp(glass,ice,.35f+noise(g.id*47u+i)*.25f);
        world.tri(footA,footB,a,c*.57f);
        world.tri(a,footB,b,c*.84f);
        world.quad(a,b,lipB,lipA,c*1.15f);
        world.beam(a,b,.13f,ice*1.7f);
        fx.beam(lipA,lipB,.16f,mint,.48f);
        float drift=std::fmod(time*.71f+noise(g.id*32u+i),1.f);
        V foam=lerp(a,b,.52f)+V(0,drift*.64f,-drift*1.36f);
        fx.beam(foam,foam+V(.14f,-.08f,-.4f),.06f,ice*1.15f,1-drift);
    }
}

void bridge(const Gate& g){
    float y=(g.top+g.bottom)*.5f,h=(g.top-g.bottom)*.5f;
    for(int s=-1;s<=1;s+=2){
        pylon(V(s*10.77f,0,g.z),g.top+.31f,warningLight);
        world.beam(V(s*10.15f,g.top+.08f,g.z-1.62f),V(s*6.1f,g.top+1.43f,g.z-1.60f),.19f,titanium);
    }
    for(int i=0;i<8;++i){
        float x=(i-3.5f)*2.56f;
        block(V(x,y,g.z),V(1.27f,h,1.55f),i%2?titanium:glass*.76f);
        world.beam(V(x-1.1f,g.bottom+.10f,g.z-1.57f),V(x+1.1f,g.bottom+.10f,g.z-1.57f),
                   .096f,warningLight);
        signal(V(x,y,g.z-1.61f),.48f,low(.27f,h*.67f),warningLight);
        world.beam(V(x-1.18f,g.top,g.z-1.5f),V(x+1.18f,g.top,g.z-1.5f),.095f,ice);
    }
}

void electricField(const Gate& g,float time){
    V color=g.disabled?ice*.26f:V(1.03f,.27f,2.9f);
    for(int s=-1;s<=1;s+=2){
        V p(s*10.1f,0,g.z);
        pylon(p,g.top+.47f,color);
        for(int k=0;k<3;++k){
            float y=mix(g.bottom,g.top,(k+.5f)/3);
            rim(world,V(p.x,y,g.z-.56f),V(.39f,.25f,0),V(.1f,.08f,0),0,TAU,8,color);
        }
    }
    if(g.disabled)return;
    unsigned strike=unsigned(std::fmod(time*12,65536.f))+g.id*31u;
    for(int strand=0;strand<3;++strand){
        V a(-9.72f,mix(g.bottom,g.top,(strand+.5f)/3),g.z);
        for(int i=1;i<=14;++i){
            float x=mix(-9.72f,9.72f,float(i)/14);
            float k=(strand+.15f+noise(strike*73u+i*17u+strand*29u)*.72f)/3;
            V b(x,mix(g.bottom,g.top,k),g.z);
            world.beam(a,b,.071f,color);
            fx.beam(a,b,.36f,color,.23f);
            a=b;
        }
    }
}

void freight(const Gate& g,float time){
    float w=g.half,front=g.z-4.4f,back=g.z+5.8f;
    float keel=high(.26f,g.top*.27f);
    V point(g.danger,keel*.77f,front), stern(g.danger,keel,back);
    for(int s=-1;s<=1;s+=2){
        V a(g.danger+s*w,keel,g.z-2.45f),b(g.danger+s*w,keel,g.z+4.3f);
        V drop(0,keel+.10f,0);
        world.tri(point,a,stern,titanium*.92f);
        world.tri(a,b,stern,titanium*.83f);
        world.quad(point,a,a-drop,point-drop,glass);
        world.quad(a,b,b-drop,a-drop,armor*1.6f);
        world.quad(b,stern,stern-drop,b-drop,glass*.64f);
        world.beam(point+V(0,.03f),a+V(0,.03f),.10f,warningLight);
        ribbon(world,a+V(0,.04f),b+V(0,.04f),.105f,warningLight*.62f);
        ribbon(fx,point+V(0,-keel+.11f,0),b+V(.24f*s,-keel+.12f,-1.4f),.18f,ice,.53f);
    }
    for(int i=0;i<3;++i){
        float z=g.z-.7f+i*1.48f;
        float h=(g.top-keel)*(i==2?.48f:.34f);
        V cargo=V(g.danger,keel+h,z);
        V color=i==1?glass:V(.25f,.066f,.045f);
        block(cargo,V(w*.8f,h,.67f),color);
        for(int k=-2;k<=2;++k){
            V p=cargo+V(k*w*.25f,0,-.676f);
            world.beam(p-V(0,h*.79f),p+V(0,h*.79f),.069f,color*2.55f);
        }
    }
    float tower=keel+(g.top-keel)*.68f;
    V bridgeTop(g.danger,tower,g.z+3.5f);
    block(bridgeTop,V(w*.6f,g.top-tower,.68f),titanium*.78f);
    world.beam(bridgeTop+V(-w*.52f,0,-.687f),bridgeTop+V(w*.52f,0,-.687f),.16f,ice*1.85f);
    world.gem(V(g.danger,g.top+.18f,g.z+3.5f),.16f,.20f,warningLight*(.75f+.25f*std::sin(time*3)),.6f);
}

void mine(float x,float y,float z,float size,float time){
    V p(x,y,z);
    float bob=.11f*std::sin(time*3);
    V center=p+V(0,bob);
    world.gem(center,size*.56f,size*.52f,titanium*.87f,time*.61f);
    for(int i=0;i<6;++i){
        float angle=i*TAU/6+time*.3f;
        V d(std::cos(angle),.28f,std::sin(angle));
        V arm=center+d*size*.63f;
        world.gem(arm,size*.135f,size*.19f,armor*2.2f,angle);
        world.gem(arm+d*size*.17f,size*.090f,size*.11f,dangerLight,angle);
    }
    V face=center-V(0,0,size*.48f);
    rim(world,face,V(size*.205f,size*.185f,0),V(size*.07f,size*.07f,0),0,TAU,9,warningLight);
    world.gem(face-V(0,0,.06f),size*.10f,size*.13f,dangerLight*1.25f,time);
    wakeRing(V(x,.09f,z),size*.89f,dangerLight,time*.58f);
}

void vortex(const Gate& g,float time){
    V p(g.danger,.07f,g.z);
    float r=g.half;
    rim(world,p,V(r*.76f,0,r*.90f),V(.10f,0,.12f),0,TAU,20,glass*.67f);
    for(int strand=0;strand<4;++strand){
        float start=time*1.55f+strand*TAU/4;
        V prev;
        for(int j=0;j<=18;++j){
            float k=j/18.f,a=start+k*4.5f;
            float r0=r*mix(.18f,1.f,k);
            V q=p+V(std::cos(a)*r0,k*.045f,std::sin(a)*r0*1.25f);
            if(j)ribbon(world,prev,q,.06f+.155f*k,lerp(ice*.48f,mint,k)*(.61f+.35f*noise(strand*101u+j)));
            prev=q;
        }
    }
    world.gem(p-V(0,.015f),r*.29f,.14f,glass*.52f,time);
}

void fallingRock(const Gate& g,float time){
    float y=(g.bottom+g.top)*.5f,r=g.half,h=(g.top-g.bottom)*.5f;
    V p(g.danger,y,g.z), base=p-V(0,h+.04f);
    V peak=p+V(.12f*r,h,-.24f*r);
    int facets=7;
    for(int i=0;i<facets;++i){
        auto point=[&](int k){
            float a=time*.79f+(k%facets)*TAU/facets;
            float cr=r*(.75f+.25f*noise(g.id*83u+k%facets));
            return p+V(cr*std::cos(a),h*.34f*std::sin(a*2),cr*std::sin(a));
        };
        V a=point(i),b=point(i+1);
        V color=V(.11f,.065f,.14f)*(1+.83f*noise(g.id*71u+i));
        world.tri(peak,a,b,color);
        world.tri(a,b,base,color*.7f);
        world.beam(lerp(peak,a,.29f)-V(0,0,.04f),lerp(a,b,.33f)-V(0,0,.04f),.044f,warningLight*.45f);
    }
    for(int i=0;i<9;++i){
        float k=std::fmod(time*1.4f+noise(g.id*101u+i),1.f);
        float x=(noise(i*61u+g.id)*2-1)*r*.91f;
        V a=p+V(x,h+k*3.8f,-.22f);
        fx.beam(a,a+V(.065f,.5f+k*.58f,0),.054f,warningLight,(1-k)*.53f);
    }
    wakeRing(V(g.danger,.08f,g.z),r,dangerLight,-time*.75f);
}

// Revolve the body profile around the flight axis, from seeker to nozzle.
void missileBody(V tip,V forward,V right,V accent,bool burning){
    V up=cross(forward,right);
    auto radial=[&](float a){return right*std::cos(a)+up*std::sin(a);};
    auto axis=[&](float z){return tip-forward*z;};
    const V shell(.85f,.91f,1.08f);
    struct Ring {float z,r;V color;};
    const Ring profile[]={{.32f,.115f,titanium},{.55f,.157f,shell},{.68f,.157f,accent},
        {1.76f,.157f,shell},{1.91f,.157f,accent},{2.38f,.157f,shell},
        {2.56f,.14f,titanium},{2.56f,.099f,shell}};
    for(int j=0;j<12;j++){
        V a=radial(TAU*j/12),b=radial(TAU*(j+1)/12);
        float light=.67f+.3f*a.y+.13f*a.x;
        V l=tip,r=tip;
        for(auto& ring:profile){
            V u=axis(ring.z)+a*ring.r,v=axis(ring.z)+b*ring.r;
            world.quad(l,r,v,u,ring.color*light);
            l=u;r=v;
        }
        world.tri(l,r,axis(2.56f),burning?white*3:armor);
        if(burning){
            fx.tri(l,r,axis(3.39f),gold*1.9f,.85f);
            fx.tri(l,r,axis(4.13f+.15f*std::sin(game.t*63)),V(2,.26f,.04f),.52f);
        }
    }
    for(int i=0;i<4;i++){
        V fin=radial(PI*.25f+i*PI*.5f);
        world.tri(axis(.72f)+fin*.14f,axis(1.18f)+fin*.32f,axis(1.11f)+fin*.14f,titanium);
        V a=axis(1.66f)+fin*.14f,b=axis(2.25f)+fin*.52f;
        V c=axis(2.54f)+fin*.52f,d=axis(2.41f)+fin*.14f;
        world.quad(a,lerp(a,b,.7f),lerp(d,c,.7f),d,shell*.82f);
        world.quad(lerp(a,b,.7f),b,c,lerp(d,c,.7f),accent);
        world.beam(d,c,.043f,titanium);
    }
    if(burning)ribbon(fx,axis(3.4f),axis(7.2f),.16f,V(.79f,.7f,.55f),.32f);
}

void projectile(const Gate& g,float time,bool missile){
    V c=g.kind==OPEN?gold:g.disabled?ice*.32f:g.locked?dangerLight:warningLight;
    float y=(g.bottom+g.top)*.5f;
    V p(g.danger,y,g.z);
    if(!g.disabled&&g.kind!=OPEN){
        wakeRing(V(g.danger,.08f,g.z),g.half, c,-time*.85f);
        for(int s=-1;s<=1;s+=2){
            V a=p+V(s*g.half,-.51f,-.17f);
            world.beam(a,a+V(0,.31f),.064f,c);
            fx.beam(a,a+V(-s*.28f,0),.064f,c,.58f);
            a.y+=1.01f;
            world.beam(a,a-V(0,.31f),.064f,c);
            fx.beam(a,a+V(-s*.28f,0),.064f,c,.58f);
        }
    }
    if(missile){
        V nose=p-V(0,0,1.28f);
        missileBody(nose,V(0,0,-1),V(-1,0,0),c,!g.disabled);
        world.gem(nose,.095f,.095f,c*1.6f,0);
        return;
    }
    V drone=g.kind==OPEN?Game::targetPoint(g):p+V(0,2.7f,3.2f);
    block(drone,V(.57f,.27f,.32f),titanium);
    V face=drone-V(0,.04f,.37f);
    world.gem(face,.2f,.14f,c,time*1.8f);
    for(int s=-1;s<=1;s+=2){
        V rotor=drone+V(s*1.06f,.07f,.24f);
        world.quad(drone+V(s*.46f,.18f,-.14f),drone+V(s*.44f,.18f,.32f),
                   rotor+V(0,.08f,.42f),rotor+V(0,.08f,-.42f),armor*2.2f);
        rim(world,rotor,V(.51f,0,.51f),V(.074f,0,.074f),0,TAU,12,glass*1.38f);
        rim(world,rotor+V(0,.02f),V(.49f,0,.49f),V(.12f,0,.12f),s*time*12,2.4f,6,c);
        world.gem(rotor,.13f,.19f,c,0);
    }
    if(!g.disabled&&g.kind!=OPEN){
        world.gem(p,.28f,.21f,c*1.2f,time*4.9f);
        V wake=p+V(0,.13f,1.96f);
        ribbon(fx,p,wake,.36f,c,.61f);
        fx.beam(face,p,.046f,c,g.locked?.47f:.24f);
    }
}

void tornado(const Gate& g,float time){
    V root(g.danger,g.bottom,g.z);
    wakeRing(V(root.x,.12f,root.z),g.half*.95f,ice,time);
    for(int s=0;s<5;++s){
        V prev;
        for(int i=0;i<=23;++i){
            float k=i/23.f;
            float r=g.half*(.31f+.63f*k);
            float a=s*TAU/5+time*2.15f+k*10.2f;
            V p=root+V(r*std::cos(a),k*(g.top-g.bottom),r*std::sin(a)*1.14f);
            if(i){
                float width=(.13f+k*.22f)*(i%6==0?.5f:1.f);
                fx.beam(prev,p,width,lerp(mint,ice,k),.29f+.42f*k);
                if(i%5==0)fx.beam(p,p+V(.28f,.05f,-.37f),.07f,white,.56f);
            }
            prev=p;
        }
    }
}

void blades(const Gate& g,float time){
    float h=(g.top-g.bottom)*.5f;
    V p(g.danger,g.bottom+h,g.z);
    V c=g.disabled?ice*.32f:warningLight;
    if(g.disabled)time=g.phase*.15f;
    pylon(V(p.x,0,g.z+.48f),high(1,p.y),c);
    world.gem(p,.35f,.33f,titanium*1.62f,time);
    for(int i=0;i<3;++i){
        float a=time*3.22f+i*TAU/3;
        V v(std::cos(a)*g.half,std::sin(a)*h,0);
        V tangent(-std::sin(a)*.29f,std::cos(a)*.29f,0);
        V front=p-V(0,0,.14f);
        V l=front+v*.22f-tangent*.42f,r=front+v*.42f+tangent;
        V sharp=front+v, trailing=front+v*.7f-tangent*.67f;
        world.quad(l,r,sharp,trailing,titanium*(.98f+std::sin(a)*.25f));
        V back(0,0,.31f);
        world.quad(r,sharp,sharp+back,r+back,glass);
        world.quad(l,trailing,trailing+back,l+back,armor*1.85f);
        world.beam(r,sharp,.079f,c);
        world.beam(sharp,trailing,.055f,g.disabled?c:dangerLight);
    }
    V rimCenter=p+V(0,0,.095f);
    rim(fx,rimCenter,V(g.half,h,0),V(.08f,.07f,0),0,TAU,21,c,.39f);
}

void breach(const Gate& g,float time){
    float h=g.top-g.bottom,w=g.half;
    V p(g.danger,g.bottom,g.z);
    V chest=p+V(0,h*.48f,.66f), head=p+V(.12f*w,h*.89f,-.5f), snout=p+V(.19f*w,h*.78f,-1.48f);
    V tail=p+V(-w*.31f,h*.23f,2.9f);
    V back=p+V(0,h*.93f,1.12f), belly=p+V(0,h*.32f,-.45f);
    V skin(.053f,.27f,.30f), pearl(.32f,.57f,.56f);
    for(int s=-1;s<=1;s+=2){
        V shoulder=chest+V(s*w*.54f,h*.08f,0), cheek=head+V(s*w*.36f,-h*.12f,-.17f);
        world.tri(back,tail,shoulder,skin*.75f);
        world.quad(back,shoulder,cheek,head,skin*(s>0?1.1f:.82f));
        world.tri(head,cheek,snout,skin*1.57f);
        world.tri(cheek,snout,belly,pearl*.83f);
        world.tri(shoulder,cheek,belly,pearl*.53f);
        world.tri(shoulder,tail,belly,skin*.73f);
        V fin=chest+V(s*w,h*.26f,1.5f),joint=shoulder+V(0,-.3f,1.15f);
        world.tri(shoulder,fin,joint,skin*1.3f);
        world.beam(shoulder,fin,.058f,mint*.65f);
        world.gem(lerp(cheek,snout,.28f)-V(0,-.05f,.08f),.13f,.14f,ice*1.9f,1);
        V wake=p+V(s*w*.48f,.15f,.44f);
        fx.beam(wake,wake+V(s*w*.53f,h*.44f,-1.1f),.22f,mint,.55f);
    }
    world.tri(back,back+V(-w*.08f,h*.09f,.74f),tail,skin*1.22f);
    wakeRing(V(p.x,.10f,p.z),g.half,ice,time*.74f);
}

void fork(const Gate& g,float time){
    // A high ribbon, a surface line and a submerged chute reconverge after the fork.
    for(int lane:{-1,1}){
        float height=lane<0?-.95f:4.45f;
        V light=lane<0?ice*1.35f:gold;
        V center(g.x,height,g.z);
        marker(center,1.85f,light,lane);
        for(int i=-3;i<=1;i++){
            V at=center+V(0,0,i*3.f);
            for(int side:{-1,1}){
                V anchor=at+V(side*1.85f,-.73f,0);
                ribbon(world,anchor,anchor+V(0,0,2.68f),.115f,light);
            }
            if(lane<0)rim(world,at,V(2.f,1.04f,0),V(.08f,.08f,0),0,TAU,16,light*.62f);
        }
    }
    for(int route=0;route<2;++route){
        float x=route?g.danger:g.x;
        float w=route?1.35f:g.gap;
        V c=route?warningLight:mint*1.45f;
        if(!g.live)c=c*.46f;
        V p(x,g.gy(),g.z);
        marker(p,w,c,0);
        for(int s=-1;s<=1;s+=2){
            V foot(x+s*w,.09f,g.z);
            block(foot+V(0,.26f,.42f),V(.24f,.32f,.59f),armor*1.8f);
            for(int i=0;i<5;++i){
                float d=(4-i)*1.05f;
                V a=foot+V(s*d*.11f,0,-d-.65f);
                ribbon(world,a,a+V(-s*.06f,0,.58f),.1f,c*.76f);
            }
            if(route)mine(x+s*2.45f,.74f,g.z,.72f,time);
        }
    }
}

void ramp(const Gate& g){
    float width=g.gap*.87f;
    V surface(g.x,.055f,g.z-10.2f),lip(g.x,1.01f,g.z-3.05f);
    for(int i=0;i<7;++i){
        V a=lerp(surface,lip,i/7.f),b=lerp(surface,lip,(i+1)/7.f);
        V side(width,0,0);
        world.quad(a-side,a+side,b+side,b-side,i%2?glass*.98f:armor*1.5f);
        for(int s=-1;s<=1;s+=2){
            V u(s*width,0,0);
            world.quad(a+u,b+u,b+u+V(0,-.28f),a+u+V(0,-.21f),titanium*.58f);
            V c=a+V(s*width*.86f,.02f,.13f),d=b+V(s*width*.86f,.02f,-.09f);
            ribbon(world,c,d,.093f,mint*1.51f);
        }
    }
    for(int i=0;i<3;++i){
        V p=lerp(surface,lip,.35f+i*.21f)+V(0,.024f,0);
        ribbon(world,p+V(-.44f,-.05f,-.37f),p,.12f,mint*1.27f);
        ribbon(world,p,p+V(.44f,-.05f,-.37f),.12f,mint*1.27f);
    }
    ribbon(world,lip+V(-width,.024f,0),lip+V(width,.024f,0),.13f,mint*1.67f);
}

void tunnel(const Gate& g,float time){
    V c=g.live?V(.59f,.31f,2.4f):ice*.44f;
    for(int section=0;section<4;++section){
        float k=section/3.f;
        float w=g.gap*mix(1.20f,1.f,k);
        V p(g.x,mix(-.52f,g.gy(),k),g.z-5.7f+section*2.8f);
        rim(world,p,V(w,1.50f,0),V(.19f,.20f,0),0,TAU,14,titanium*.84f);
        rim(world,p-V(0,0,.02f),V(w+.05f,1.55f,0),V(.071f,.07f,0),0,TAU,14,c*.64f);
        if(section!=3){
            V q=p+V(0,(g.gy()+.52f)/3,2.8f);
            for(int s=-1;s<=1;s+=2){
                V edge(s*w,0,0);
                ribbon(world,p+edge,q+edge*.95f,.24f,glass*.75f);
                ribbon(fx,p+edge+V(0,.03f),q+edge*.95f+V(0,.03f),.084f,c,.64f);
            }
        }
    }
    V entry(g.x,.7f,g.z-5.73f);
    marker(entry,g.gap*1.09f,c,-1);
    rim(fx,V(g.x,g.gy(),g.z),V(g.gap,.96f,0),V(.11f,.11f,0),time*.49f,1.54f,7,c,.61f);
}

// The armor opens under the creature's visor. The two fins frame the target.
void guardian(const Gate& g,float time){
    const int variant=game.bosses%3;
    const V colors[]={pink*1.55f,ice*1.85f,V(1.65f,.29f,2.22f)};
    V c=colors[variant];
    V head(g.x,8.8f+.31f*std::sin(time*2),g.z);
    V beak=head+V(0,-2.04f,-2.08f),crest=head+V(0,2.15f,-1.05f);
    for(int s=-1;s<=1;s+=2){
        V eye=head+V(s*2.9f,.72f,-1.02f),jaw=head+V(s*2.14f,-1.16f,-.82f);
        V brow=head+V(0,.22f,-2.32f);
        world.tri(crest,brow,eye,titanium);
        world.tri(brow,beak,eye,armor);
        world.tri(eye,beak,jaw,titanium*.67f);
        world.beam(brow+V(s*.32f,-.35f,-.11f),eye+V(-s*.75f,-.23f,-.38f),.24f,c);
        world.beam(beak,jaw,.087f,c);
        V tip=head+V(s*(10.9f+variant),3+std::sin(time*2.3f)*1.28f,1.45f);
        V elbow=head+V(s*6.4f,-2.95f,0);
        world.tri(eye,tip,elbow,titanium*.75f);
        world.tri(jaw,eye,elbow,armor*1.8f);
        world.beam(eye,tip,.17f,c);
        for(int i=0;i<=variant+1;i++){
            V anchor=lerp(eye,tip,.19f+i*.19f);
            V spike=anchor+V(s*(1.6f+.24f*i),2.5f+.37f*i,.9f);
            world.tri(anchor,spike,anchor+V(s*1.08f,.21f),armor*2.55f);
            world.beam(anchor,spike,.105f,c);
        }
        for(int i=0;i<3;i++){
            V claw=lerp(elbow,tip,.23f*i);
            V hook=claw+V(s*(.5f+.65f*std::cos(time+i)), -2.f-.35f*i,-.81f);
            world.tri(claw,claw+V(s*.8f,.4f),hook,glass);
            world.beam(claw,hook,.09f,c);
        }
    }
    for(int i=0;i<game.bossHP;i++)
        world.gem(head+V((i-1)*.62f,.89f,-2.07f),.22f,.36f,c,time);
}

void interceptor(const Gate& g){
    const auto& f=g.fighter;
    if(f.fired&&!f.resolved){
        float t=clamp((f.progress-f.launch)/(f.impact-f.launch),0,1);
        V head=lerp(f.origin,f.aim,t),tail=lerp(f.origin,f.aim,high(0,t-.22f));
        for(int s:{-1,1}){
            V offset(s*mix(1.35f,.4f,t),0,0);
            ribbon(world,head+offset,tail+offset,.11f,warningLight*2);
            ribbon(fx,head+offset,tail+offset,.34f,dangerLight*2,.7f);
            world.gem(head+offset,.15f,.15f,white*3,0);
        }
    }
    if(g.disabled||f.progress<=0)return;
    float bank=(g.x>0?-1:1)*(.76f*(1-smooth(f.progress/.26f))+
               .19f*std::cos(f.progress*11)+.94f*smooth((f.progress-.74f)/.18f));
    V right(std::cos(bank),std::sin(bank)),up(-right.y,right.x);
    V paint(.92f,.039f,.071f),edge(1.9f,.21f,.035f);
    for(int s:{-1,1}){
        auto p=[&](float x,float y,float z){return f.position+right*(s*x)+up*y+V(0,0,z);};
        V nose=p(0,0,-2.3f),back=p(0,.35f,1.7f),keel=p(0,-.49f,.82f);
        V cheek=p(.71f,.03f,-.26f),tip=p(3.26f,.16f,.94f),tail=p(1.26f,0,1.62f);
        V joint=p(1.32f,.29f,.16f),lip=p(.65f,.09f,-1.01f);
        world.tri(nose,cheek,back,paint);
        world.tri(nose,cheek,keel,armor);
        world.tri(cheek,back,joint,titanium);
        world.tri(lip,tip,joint,paint);
        world.tri(tip,joint,tail,armor);
        world.tri(lip,tip,p(1.2f,-.24f,.31f),titanium);
        world.tri(cheek,lip,joint,armor);
        world.quad(cheek,joint,tail,keel,armor);
        world.beam(lip,tip,.088f,edge);
        world.beam(lerp(lip,tip,.73f),lerp(lip,tip,.91f),.106f,white*2);
        V fin=p(1.88f,1.17f,1.72f);
        world.tri(joint,fin,tail,paint);
        world.beam(joint,fin,.083f,edge);
        V glassTop=p(0,.74f,-.12f),rim=p(.41f,.28f,-.47f);
        world.tri(p(0,.16f,-1.63f),glassTop,rim,glass);
        world.tri(glassTop,rim,back,armor);
        world.beam(glassTop,rim,.065f,warningLight);
        V muzzle=p(1.35f,-.07f,-.95f);
        world.beam(joint,muzzle,.27f,armor);
        world.gem(muzzle,.134f,.134f,g.locked?warningLight*2:dangerLight,0);
        ribbon(fx,tail,tail+V(0,0,3.6f),.31f,pink,.72f);
        if(g.locked&&!f.fired){
            V aim=f.aim+V(s*.4f,0,1);
            ribbon(fx,muzzle,aim,.065f,dangerLight,.88f);
        }
    }
}

void barrier(const Gate& g,float time){
    V core(g.x,1.25f,g.z);
    V signal=g.destroyed?mint*1.8f:dangerLight;
    float slide=smooth(g.opening);
    for(int side:{-1,1}){
        // Both halves retract beyond the track. The illuminated inner edges
        // turn green immediately when the lock breaks.
        V inner=core+V(side*slide*19,0,0);
        float width=11.5f-side*g.x;
        V center=inner+V(side*width*.5f,.9f,.52f);
        block(center,V(width*.5f,5.9f,.45f),armor);
        for(float offset=.15f;offset<width;offset+=2.2f){
            V plate=inner+V(side*(offset+1),.9f,0);
            block(plate,V(1.04f,5.75f,.12f),titanium*.47f);
            for(int h:{-1,1}){
                V rail=plate+V(0,h*2.26f-.9f,-.16f);
                block(rail,V(1.05f,.12f,.08f),armor);
                world.beam(rail+V(-.82f,0,-.1f),rail+V(.82f,0,-.1f),.06f,signal);
            }
            if(offset>0.2f){
                V arrow=plate+V(-side*.46f,-.9f,-.18f);
                for(int h:{-1,1})
                    world.beam(arrow,arrow+V(side*.72f,h*.85f,0),.21f,signal);
            }
        }
        V edge=inner+V(side*.08f,0,-.24f);
        world.beam(edge-V(0,4),edge+V(0,6.7f),.13f,signal);
    }
    if(g.destroyed)return;
    core.z-=.45f;
    rim(world,core,V(1.53f,1.53f),V(.84f,.84f),0,TAU,24,armor);
    rim(world,core,V(1.14f,1.14f),V(.095f,.095f),0,TAU,24,warningLight);
    for(int i=0;i<6;i++)
        rim(world,core-V(0,0,.04f),V(1.48f,1.48f),V(.16f,.16f),time+i*TAU/6,.72f,5,gold);
    world.gem(core,.88f,.95f,gold*(1.4f+.4f*std::sin(time*6)),time*2);
    world.gem(core-V(0,0,.77f),.33f,.37f,white*3,-time);
}

void wall(const Gate& g,bool boss,float time){
    if(boss&&g.live)guardian(g,time);
    V c=g.disabled?glass*1.8f:boss?pink*1.26f:warningLight;
    for(int s=-1;s<=1;s+=2){
        float edge=g.x+s*g.gap, outer=s*10.53f;
        float w=std::fabs(outer-edge)*.5f;
        if(w<.12f)continue;
        V center((edge+outer)*.5f,0,g.z);
        float h=boss?3.44f:2.04f;
        V slab=center+V(0,h);
        block(slab,V(w,h,.86f),boss?armor*1.78f:titanium*.66f);
        float neck=low(.49f,w*.66f);
        V front(g.x+s*(g.gap+neck),h,g.z-.89f);
        block(front,V(neck,h*.88f,.16f),armor*1.67f);
        world.beam(front+V(0,-h*.84f,-.17f),front+V(0,h*.85f,-.17f),.12f,c);
        for(int i=0;i<5;++i){
            float x=mix(edge,outer,(i+.5f)/5);
            V base(x,h*.5f,g.z-.868f),tip=base+V(-s*w*.13f,h*.22f,0);
            world.beam(base,tip,.079f,c*.57f);
        }
        if(boss){
            V eye(slab.x,h*1.56f,g.z-.95f);
            float r=low(.69f,w*.5f);
            rim(world,eye,V(r,r,0),V(.11f,.11f,0),0,TAU,12,titanium*1.29f);
            world.gem(eye,r*.76f,r*.69f,c,time*1.6f);
            V top(slab.x,h*2,g.z);
            world.tri(top+V(-s*w*.65f,0,-.46f),top+V(s*w*.48f,1.9f,.91f),top+V(s*w*.73f,0,.64f),titanium*.72f);
            world.beam(top+V(-s*w*.65f,0,-.47f),top+V(s*w*.48f,1.9f,.89f),.10f,c*.69f);
        }else{
            world.beam(V(edge,h*2,g.z-.89f),V(outer,h*2,g.z-.89f),.086f,c*.69f);
        }
    }
    if(boss&&g.live&&!g.disabled){
        V target(g.x,g.gy(),g.z-.22f);
        V core=lerp(gold,mint,.35f+.23f*std::sin(time*5));
        for(int s=-1;s<=1;s+=2){
            V a=target+V(-g.gap,s*1.45f),b=target+V(g.gap,s*1.45f);
            world.beam(a,b,.11f,pink*1.33f);
            V far(s*.33f,s*.77f,.03f);
            fx.quad(a,b,b+far,a+far,pink,.19f);
        }
        world.gem(target,.40f,.55f,core*2,time*1.9f);
        for(int i=0;i<3;++i)
            rim(world,target,V(.69f,.69f,0),V(.11f,.11f,0),time*.92f+i*TAU/3,1.28f,6,
                core*(i<game.bossHP?1.f:.34f));
        marker(target,low(g.gap,2.36f),mint*1.52f,g.lane);
    }
}

void stalker(float pressure,float time){
    V p(game.x*.79f-4.9f+(pressure*.94f),.29f,-2.23f+(pressure*.71f));
    p.y+=std::sin(time*2.2f)*.11f;
    V hot=lerp(pink*.73f,dangerLight*1.37f,pressure);
    V apex=p+V(-.36f,1.41f,-.41f),nose=p+V(.38f,.5f,1.74f),chin=p+V(.30f,.12f,1.30f);
    for(int s=-1;s<=1;s+=2){
        V temple=p+V(s*.83f,.62f,.17f),side=p+V(s*1.19f,.38f,-1.25f);
        V neck=p+V(s*.71f,.91f,-1.43f);
        world.tri(apex,temple,nose,titanium*.68f);
        world.tri(apex,temple,neck,titanium*.77f);
        world.quad(temple,neck,side,chin,armor*1.5f);
        world.tri(temple,nose,chin,glass*.79f);
        V eye=lerp(temple,nose,.34f)+V(s*.033f,.075f,-.01f);
        world.beam(eye+V(-.22f,.095f),eye+V(.24f,-.055f),.12f,hot);
        world.beam(lerp(chin,temple,.21f),lerp(chin,side,.83f),.064f,hot*.71f);
        V tip=side+V(.77f*s,.27f,-.31f);
        world.tri(temple,tip,side,titanium*.61f);
        world.beam(temple,tip,.034f,hot*.79f);
    }
    for(int i=0;i<3;++i){
        float fall=1.f-i*.15f;
        V segment=p+V(-.45f-i*.28f,.32f-i*.13f,-2.1f-i*.93f);
        block(segment,V(fall*.65f,fall*.34f,.53f),armor*1.8f);
        world.gem(segment+V(0,.35f*fall,0),.30f*fall,.56f*fall,titanium*.78f,.6f);
        world.beam(segment+V(-fall*.54f,.33f*fall,-.52f),segment+V(fall*.54f,.33f*fall,-.52f),.053f,hot*.88f);
    }
    wakeRing(V(p.x,.06f,p.z),1.4f,mint,-time*1.1f);
}

void coin(const Pickup& pickup,float time){
    V center(pickup.x,pickup.y+.055f*std::sin(time*3+pickup.z*.10f),pickup.z);
    float spin=.84f*std::sin(time*2.45f+pickup.z*.12f);
    V u(std::cos(spin),0,std::sin(spin)),v(0,1,0), thickness(.089f*std::sin(spin),0,-.089f*std::cos(spin));
    for(int i=0;i<8;++i){
        auto radial=[&](int j){return u*std::cos(j*TAU/8)+v*std::sin(j*TAU/8);};
        V a=radial(i),b=radial(i+1);
        V p=center+a*.34f,q=center+b*.34f;
        world.quad(p,q,q+thickness,p+thickness,gold*.98f);
        world.quad(p+thickness,q+thickness,center+b*.23f+thickness,center+a*.23f+thickness,gold*1.76f);
        world.tri(center+thickness,p+thickness,q+thickness,V(.18f,.074f,.044f));
    }
    V face=center+thickness*1.11f;
    world.beam(face-v*.13f,face+v*.13f,.068f,gold*1.83f);
    world.beam(face-u*.105f,face+u*.105f,.058f,gold*1.55f);
}

void power(const Gate& g,float time){
    static const V colors[]={V(.17f,1.17f,1.52f),ice*1.61f,gold*1.31f,V(.31f,1.55f,2.1f),
                            V(1.1f,.27f,2.5f),V(1.81f,1.17f,.26f),mint*1.62f,pink*1.52f};
    V c=colors[g.power];
    V p(g.x,g.gy()+.07f*std::sin(time*4),g.z);
    world.gem(p,.49f,.69f,armor*1.76f,time*1.44f);
    for(int i=0;i<3;++i){
        float a=time*1.62f+i*TAU/3;
        rim(world,p-V(0,0,.55f),V(.58f,.58f,0),V(.105f,.105f,0),a,1.55f,6,c);
        V bead=p+V(std::cos(a)*.77f,std::sin(a)*.77f,-.34f);
        world.gem(bead,.079f,.11f,c,a);
    }
    V face=p-V(0,0,.604f);
    auto stroke=[&](V a,V b){world.beam(face+a,face+b,.064f,c*1.43f);};
    switch(g.power){
        case MAGNET:
            rim(world,face,V(.23f,.23f,0),V(.08f,.08f,0),PI,PI,8,c*1.37f);
            for(int s=-1;s<=1;s+=2)stroke(V(s*.27f,0),V(s*.27f,.22f));
            break;
        case SHIELD:
            for(int s=-1;s<=1;s+=2){
                stroke(V(0,.27f),V(s*.25f,.16f));stroke(V(s*.25f,.16f),V(s*.19f,-.10f));
                stroke(V(s*.19f,-.10f),V(0,-.26f));
            }
            break;
        case TURBO:
            for(int i=0;i<2;++i){
                float y=-.1f+i*.2f;
                stroke(V(-.22f,y-.11f),V(0,y+.09f));stroke(V(0,y+.09f),V(.22f,y-.11f));
            }
            break;
        case FREEZE:
        case EMP:
            for(int i=0;i<3;++i){
                float a=i*PI/3+(g.power==EMP?time*.9f:PI/2);
                V d(std::cos(a)*.26f,std::sin(a)*.26f,0);
                stroke(d*-1,d);
            }
            break;
        case GHOST:
            rim(world,face,V(.23f,.23f,0),V(.06f,.06f,0),-.4f,TAU,10,c*1.22f);
            stroke(V(-.11f,.04f),V(.11f,.04f));
            break;
        case DOUBLE_SCORE:
            stroke(V(-.23f,-.18f),V(-.06f,.18f));stroke(V(.06f,-.18f),V(.23f,.18f));
            break;
        case PILOT:
            stroke(V(-.25f,-.06f),V(0,.18f));stroke(V(0,.18f),V(.25f,-.06f));
            stroke(V(0,.18f),V(0,-.24f));
            break;
        default:break;
    }
}

} // namespace hazardArt

void drawHazards(){
    using namespace hazardArt;
    float time=float(std::fmod(game.t,120.f));
    for(const Gate& g:game.course){
        if(g.kind==FIGHTER&&g.live&&!g.bypassed)interceptor(g);
        if(g.z< -5||g.z>132)continue;
        // Retire solid barriers once passed so they cannot obscure the chase camera.
        if(!g.live&&g.z<-.55f)continue;
        float phase=g.phase*.60f;
        if(g.kind==BARRIER&&!g.bypassed&&g.opening<1)barrier(g,phase);
        switch(g.bypassed||g.destroyed?OPEN:g.kind){
            case FIGHTER:case BARRIER:break;
            case OPEN:
                if(game.mode!=TITLE&&Game::shootable(g)&&Game::targetPoint(g).z>0)
                    projectile(g,phase,false);
                break;
            case LASER:laser(g,phase);break;
            case WAVE:wave(g,phase);break;
            case VORTEX:vortex(g,phase);break;
            case FREIGHT:freight(g,phase);break;
            case MINE:if(!g.disabled)mine(g.danger,(g.bottom+g.top)*.5f,g.z,g.half,phase);break;
            case BRIDGE:bridge(g);break;
            case ELECTRIC:electricField(g,phase);break;
            case ROCK:fallingRock(g,phase);break;
            case DRONE:projectile(g,phase,false);break;
            case TORNADO:tornado(g,phase);break;
            case BLADE:blades(g,phase);break;
            case SPLIT:fork(g,phase);break;
            case BREACH:breach(g,phase);break;
            case WALL:wall(g,false,phase);break;
            case MISSILE:projectile(g,phase,true);break;
            case RAMP:ramp(g);break;
            case SECRET:tunnel(g,phase);break;
            case BOSS:wall(g,true,phase);break;
        }
        if((g.lane||g.bypassed)&&g.kind!=BOSS){
            V center(g.x,g.gy(),g.z-.24f);
            V color=g.live?(g.lane>0?mint*1.55f:ice*1.73f):ice*.46f;
            marker(center,g.gap,color,g.lane);
        }
        if(g.live&&g.power>=0&&g.power<POWER_COUNT)power(g,time);
    }
    for(const Pickup& p:game.pickups)if(p.live&&p.z>=-2&&p.z<=110)coin(p,time);
    if(game.pursuit>.13f)stalker(game.pursuit,time);
}
