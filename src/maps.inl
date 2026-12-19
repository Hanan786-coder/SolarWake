float bend(float z){
    const float distance=float(std::fmod(game.dist,8400.));
    const float tangent=z/(1.f+.032f*std::fabs(z));
    const float rates[]={TAU/168.f,TAU/105.f,TAU/60.f};
    const float amplitudes[]={8.6f,3.8f,1.3f};
    const float offsets[]={.4f,1.7f,-.9f};
    float x=0;
    for(int i=0;i<3;i++){
        const float a=distance*rates[i]+offsets[i];
        x+=amplitudes[i]*(std::sin(a+z*rates[i])-std::sin(a)-rates[i]*std::cos(a)*tangent);
    }
    return x;
}

float zoneBlend(double meters=game.dist,double reach=45.){
    // Campaign offsets and endless zone switches lie on 500-meter boundaries.
    const double boundary=std::floor((meters+250.)/500.)*500.;
    return smooth(float((meters-boundary+reach)/(2.*reach)));
}

namespace map {
struct Palette {V ground,face,light,accent;};
const Palette colors[]={
    {{.045f,.019f,.105f},{.24f,.067f,.24f},{1.4f,.27f,.14f},{1.65f,.75f,.36f}},
    {{.035f,.044f,.087f},{.12f,.14f,.24f},{.10f,.96f,1.45f},{1.55f,.24f,.27f}},
    {{.062f,.035f,.16f},{.26f,.13f,.46f},{.30f,.97f,1.75f},{1.30f,.32f,1.62f}},
    {{.026f,.025f,.096f},{.10f,.075f,.25f},{1.45f,.11f,.76f},{.14f,.81f,1.45f}},
    {{.018f,.045f,.088f},{.09f,.16f,.27f},{.38f,.76f,1.35f},{.70f,.84f,1.85f}},
    {{.045f,.12f,.21f},{.17f,.42f,.65f},{.24f,1.17f,1.55f},{.75f,1.29f,1.58f}},
    {{.080f,.021f,.055f},{.24f,.047f,.104f},{1.65f,.19f,.07f},{1.85f,.72f,.10f}},
    {{.036f,.079f,.11f},{.11f,.24f,.24f},{.37f,1.30f,.65f},{.11f,.89f,1.48f}},
    {{.049f,.032f,.113f},{.18f,.11f,.37f},{.73f,.32f,1.65f},{.17f,.99f,1.57f}}
};

void box(V p,V size,V c){
    const V a=p-V(size.x,0,size.z),b=p+V(size.x,0,-size.z);
    const V d=p+V(-size.x,0,size.z),e=p+V(size.x,0,size.z),up(0,size.y,0);
    world.quad(a,b,b+up,a+up,c*.82f);
    world.quad(a,d,d+up,a+up,c*.63f);
    world.quad(b,e,e+up,b+up,c*.55f);
    world.quad(d,e,e+up,d+up,c*.67f);
    world.quad(a+up,b+up,e+up,d+up,c*1.22f);
}

void line(Batch& batch,V a,V b,float w,V c,float alpha=1){
    const V d=b-a;
    const V n=unit(V(-d.z,0,d.x))*(w*.5f);
    batch.quad(a-n,a+n,b+n,b-n,c,alpha);
}

void crystal(V base,float radius,float h,float skew,float angle,V face,V light){
    const V shoulder=base+V(skew*.68f,h*.72f,0),tip=base+V(skew,h,radius*.18f);
    for(int i=0;i<5;i++){
        const float a=angle+i*(TAU/5),b=a+TAU/5;
        const V left(radius*std::cos(a),0,radius*std::sin(a));
        const V right(radius*std::cos(b),0,radius*std::sin(b));
        const V l=shoulder+left*.78f,r=shoulder+right*.78f;
        world.quad(base+left,base+right,r,l,face*(.63f+i*.14f));
        world.tri(l,r,tip,lerp(face,light,.10f+i*.055f));
        world.beam(l,tip,.045f,light*.82f);
    }
}

void ridge(V center,float w,float d,float h,V ground,V face,unsigned key){
    const V peak=center+V((noise(key)-.5f)*w*.8f,h,(noise(key+1)-.5f)*d);
    const V shoulder=lerp(center,peak,.48f)+V(w*.13f,0,-d*.23f);
    for(int i=0;i<5;i++){
        const float a=i*(TAU/5),b=a+TAU/5;
        const V l=center+V(w*std::cos(a),0,d*std::sin(a));
        const V r=center+V(w*std::cos(b),0,d*std::sin(b));
        const V m=shoulder+(l-center)*.75f,n=shoulder+(r-center)*.72f;
        world.tri(l,r,m,ground*(.75f+.55f*noise(key+7+i)));
        world.tri(m,r,n,lerp(ground,face,.18f+.16f*noise(key+3+i)));
        world.tri(m,n,peak,face*(.43f+.57f*noise(key+9+i)));
    }
}

V laneColor(double meters){
    const int back=game.zone(meters-28.),next=game.zone(meters+28.);
    if(back==next)return colors[back].light;
    return lerp(colors[back].light,colors[next].light,zoneBlend(meters,28.));
}

void lane(double meters,float z){
    const V light=laneColor(meters);
    for(int side=-1;side<=1;side+=2){
        const float x=side*10.7f;
        line(world,V(x,.025f,z),V(x,.025f,z+5.5f),.062f,light*.71f);
        line(world,V(x,.018f,z+5.5f),V(x,.018f,z+10.f),.038f,light*.21f);
        const V foot(x+side*.18f,.01f,z),head(x+side*.55f,.64f,z+.26f);
        world.beam(foot,head,.23f,V(.057f,.052f,.14f));
        world.beam(foot+V(0,0,-.04f),head+V(0,0,-.04f),.073f,light*1.38f);
        world.gem(head,.12f,.11f,light*1.32f,0);
    }
}

void palms(V base,float side,const Palette& c,unsigned key){
    for(int tree=0;tree<2;tree++){
        const float h=3.1f+noise(key+tree)*1.8f;
        const V foot=base+V(side*tree*1.65f,0,tree*2.3f);
        const V knot=foot+V(-side*.37f,h*.57f,-.20f);
        const V crown=knot+V(-side*.68f,h*.43f,-.31f);
        world.beam(foot,knot,.25f,c.face*.64f);
        world.beam(knot,crown,.17f,c.face*.68f);
        for(int j=0;j<7;j++){
            const float a=j*TAU/7+noise(key+33+tree)*TAU;
            const V along(std::cos(a),0,std::sin(a)),crosswise(-along.z,0,along.x);
            const V arch=crown+along*.93f+V(0,.45f,0);
            const V tip=crown+along*(1.42f+noise(key+9+j)*.82f)-V(0,.39f,0);
            world.quad(crown,arch+crosswise*.22f,tip,arch-crosswise*.22f,c.face*(.63f+j*.079f));
            world.beam(crown,arch,.056f,c.light*.24f);
        }
    }
}

void coast(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    ridge(p+V(side*19,-.20f,0),15,17,7+noise(key)*9,c.ground,c.face,key);
    ridge(p+V(side*36,-.45f,7),17,22,12+noise(key+21)*13,c.ground*.95f,c.face*.53f,key+41);
    const float w=4+noise(key+11)*2;
    for(int i=0;i<3;i++){
        const V a=p+V(side*(2+i*.9f),.045f,-w+i*2.4f);
        line(world,a,a+V(side*(1.8f+i*.46f),.025f,w*1.47f),.06f,c.light*(.44f-i*.10f));
    }
    if(key%3==1){
        const V foot=p+V(side*7,.02f,1),tail=foot+V(side*.36f,3.45f,0);
        box(foot,V(.7f,.4f,.65f),c.ground);
        world.beam(foot,tail,.21f,c.face);
        world.beam(tail+V(-.78f,0,0),tail+V(.78f,0,0),.13f,c.accent);
        world.gem(tail,.28f,.24f,c.accent*1.35f,0);
    }
    if(key%3==2)palms(p+V(side*4.1f,.25f,-3.3f),side,c,key);
}

void harbor(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    const V quay=p+V(side*8,-.38f,0);
    box(quay,V(7,.82f,8),c.face*.53f);
    line(world,V(p.x+side,.46f,p.z-8),V(p.x+side,.46f,p.z+8),.12f,c.light*.87f);
    for(int i=0;i<3;i++){
        const float depth=-5.1f+i*4.2f;
        const V container=quay+V(side*2,.44f+float((key+i)%2)*1.9f,depth);
        const V hull=lerp(c.face,c.accent,.10f+float(i)*.09f);
        box(container,V(2.42f,1.79f,1.22f),hull);
        if(container.y>1)box(container-V(0,1.9f,0),V(2.42f,1.79f,1.22f),c.face*.76f);
        for(int j=0;j<5;j++){
            const V rib=container+V(-1.98f+j*.97f,.14f,-1.23f);
            world.beam(rib,rib+V(0,1.46f,0),.06f,hull*1.75f);
        }
    }
    if(key%3!=0)return;
    const V mast=quay+V(side*3,.43f,-1),tip=mast+V(0,12,0),boom=tip+V(-side*10,0,-.2f);
    box(mast,V(.59f,12,.69f),c.face);
    box(tip-V(side*4.55f,0,0),V(5.6f,.62f,.57f),c.face*1.2f);
    world.beam(mast+V(0,4.8f,-.72f),boom,.12f,c.accent*.88f);
    world.beam(tip+V(side*.5f,.55f,-.59f),boom+V(0,.55f,-.59f),.13f,c.accent*1.22f);
    const V hook=boom+V(0,-5.4f+std::sin(float(game.t)*.8f+noise(key)*TAU)*1.1f,-.14f);
    world.beam(boom,hook,.059f,c.light*.31f);
    box(hook,V(.61f,.85f,.38f),c.face);
    world.beam(hook-V(.37f,0,.39f),hook+V(.37f,0,-.39f),.10f,c.accent);
}

void waterfall(V p,float side,float height,const Palette& c,unsigned key){
    const V a=p+V(side*.8f,.04f,-1.1f),b=p+V(side*.8f,.04f,1.65f),rise(side*2.4f,height,0);
    fx.quad(a,b,b+rise,a+rise,c.light,.18f);
    fx.quad(a,a+V(-side*.48f,0,0),a+V(-side*.48f,0,0)+rise,a+rise,c.light,.25f);
    for(int i=0;i<9;i++){
        const float offset=noise(key+unsigned(i)*19u);
        const float flow=1.f-float(std::fmod(game.t*(1.12+offset*.35)+offset*3.,1.));
        const V u=lerp(a,b,i/8.f)+rise*flow;
        const V v=u-rise*low(flow,.18f+offset*.07f);
        fx.beam(u,v,.065f,c.light,.40f+offset*.32f);
    }
    for(int i=0;i<4;i++){
        const float s=float(std::fmod(game.t*.61+i*.25,1.));
        const V u=p+V(-side*s*2.4f,.08f,-1.7f-s*1.8f);
        line(fx,u,u+V(0,0,3.8f+3.6f*s),.17f,c.light,(1-s)*.52f);
    }
}

void canyon(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    ridge(p+V(side*12,-.4f,1),12,11,12+noise(key)*10,c.ground,c.face,key);
    ridge(p+V(side*29,-.5f,5),15,20,18+noise(key+5)*13,c.ground,c.face*.63f,key+67);
    for(int i=0;i<3;i++){
        const float slope=1.f+noise(key+7+i)*2.6f;
        crystal(p+V(side*(1.9f+i*2.8f),-.27f,-4.5f+i*3.1f),.76f+slope*.28f,
            2.5f+slope*2.05f,-side*slope*.54f,noise(key+61+i)*TAU,c.face,c.light);
    }
    if(key%3==2)waterfall(p+V(side*2.4f,0,2.2f),side,8.6f,c,key);
}

void tower(V p,float width,float h,float depth,const Palette& c,unsigned key,bool windows){
    box(p,V(width,h,depth),c.face*(.54f+noise(key)*.42f));
    box(p+V(0,h,0),V(width*.74f,h*.12f,depth*.65f),c.face*.55f);
    const V edge=p+V(-width,.08f,-depth-.025f);
    world.beam(edge,edge+V(0,h,0),.082f,c.light*.67f);
    const V roof=p+V(0,h*1.12f,-depth*.65f);
    world.beam(roof,roof+V(0,1.9f+noise(key+3)*2,0),.08f,c.accent*.92f);
    if(!windows)return;
    for(int y=0;y<5;y++){
        const float level=h*(.15f+y*.157f);
        const V start=p+V(-width*.72f,level,-depth-.03f);
        for(int k=0;k<3;k++){
            const V a=start+V(k*width*.51f,0,0);
            if(noise(key+unsigned(3*y+k)*67u)>.21f)
                world.quad(a,a+V(width*.35f,0,0),a+V(width*.35f,.21f,0),a+V(0,.21f,0),c.accent*.8f);
        }
    }
}

V archPoint(float angle,float z,float xRadius,float yRadius){
    return V(xRadius*std::cos(angle),1+yRadius*std::sin(angle),z);
}

void tunnel(float z,const Palette& c,unsigned key){
    const float depth=3.4f;
    for(int i=0;i<12;i++){
        const float a=i*PI/12,b=a+PI/12;
        const V p=archPoint(a,z,14.4f,10.6f),q=archPoint(b,z,14.4f,10.6f);
        const V r=archPoint(a,z,15.1f,11.5f),s=archPoint(b,z,15.1f,11.5f),back(0,0,depth);
        world.quad(p,q,s,r,c.face*.8f);
        world.quad(p,q,q+back,p+back,c.ground*1.45f);
        world.beam(p,q,.105f,i%4==0?c.light*1.4f:c.accent*.92f);
    }
    for(int strand=0;strand<3;strand++){
        const float phase=(key%10u-4u)*1.55f+strand*(TAU/3);
        for(int j=0;j<8;j++){
            const float angle=phase+j*(1.55f/8);
            const V a=archPoint(angle,z+j*2.f,14.39f,10.59f);
            const V b=archPoint(angle+1.55f/8,z+(j+1)*2.f,14.39f,10.59f);
            if(a.y>.32f&&b.y>.32f){
                const float pulse=.77f+.23f*std::sin(float(game.t)*3.3f-angle*3.f);
                world.beam(a,b,.19f,c.light*pulse*1.7f);
            }
        }
    }
}

void city(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    box(p+V(side*8,-.62f,0),V(7,.94f,8),c.ground*1.3f);
    tower(p+V(side*4,.32f,-3.8f),1.96f,9+noise(key)*14,2.6f,c,key,true);
    tower(p+V(side*10,.32f,4.3f),2.7f,14+noise(key+3)*17,3.1f,c,key+83,true);
    tower(p+V(side*23,-.26f,2.8f),3.9f,21+noise(key+7)*16,4.8f,c,key+56,false);
    if(key%4==0){
        const V sign=p+V(side*2.1f,5.1f,-5.2f);
        world.quad(sign+V(-1,0,0),sign+V(1,0,0),sign+V(1,2.3f,0),sign+V(-1,2.3f,0),c.light*.28f);
        world.beam(sign+V(-.62f,.49f,-.02f),sign+V(0,1.86f,-.02f),.13f,c.accent*1.7f);
        world.beam(sign+V(0,1.86f,-.02f),sign+V(.62f,.49f,-.02f),.13f,c.accent*1.7f);
        world.beam(sign+V(-.47f,.79f,-.02f),sign+V(.47f,.79f,-.02f),.10f,c.accent*1.7f);
    }
}

void storm(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    if(key%3==2)ridge(p+V(side*13,-.23f,2),8,11,4+noise(key)*7,c.ground,c.face,key);
    const V buoy=p+V(side*4,.25f+.18f*std::sin(float(game.t)*2.1f+float(key%11)),3);
    world.gem(buoy,.75f,.67f,c.face,.7f);
    world.beam(buoy,buoy+V(side*.48f,2.05f,0),.19f,c.face*1.35f);
    world.gem(buoy+V(side*.48f,2.05f,0),.24f,.24f,c.light*(1.5f+.44f*std::sin(float(game.t)*5.f)),.7f);
    for(int i=0;i<4;i++){
        const float surge=std::sin(float(game.t)*1.67f+noise(key+i)*TAU);
        const V a=p+V(side*(.15f+i*3.2f),.035f+.02f*surge,-4.5f+i*2.8f+surge*1.3f);
        line(fx,a,a+V(side*3.1f,.01f,-1.4f),.22f,c.light,.22f+surge*.13f);
    }
    const double pulse=std::fmod(game.t*.85+noise(key+12)*2.,2.);
    if(key%7!=0||pulse>.19)return;
    const float fade=float(1.-pulse/.19);
    V a=p+V(side*13,29,5);
    for(int i=0;i<6;i++){
        const V b=a+V((noise(key+23+i)-.52f)*6.f,-4.65f,0);
        fx.beam(a,b,.22f,c.accent*2.4f,fade);
        if(i==2||i==3)fx.beam(a,a+V(side*4,-6,.54f),.081f,c.light*2.f,fade*.83f);
        a=b;
    }
}

void frozen(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    ridge(p+V(side*16,.02f,1),13,13,12+noise(key)*10,c.ground,c.face,key);
    ridge(p+V(side*30,.15f,6),16,18,17+noise(key+27)*12,c.ground*.8f,c.face*.76f,key+21);
    for(int i=0;i<3;i++){
        const V base=p+V(side*(2.7f+i*4.1f),-.14f,-5+i*4.f);
        crystal(base,1.9f+i*.37f,3.2f+noise(key+7+i)*4+i*1.7f,-side*2.6f,
                .54f+noise(key+51+i),c.face,c.light);
    }
    const V shelf=p+V(-side*.41f,.024f,-.7f);
    world.quad(shelf,shelf+V(side*4,0,-2.6f),shelf+V(side*6,0,.8f),shelf+V(side*1.3f,0,3.6f),c.ground*1.7f);
    line(world,shelf,shelf+V(side*1.3f,0,3.6f),.081f,c.light*.87f);
}

void volcano(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    const V base=p+V(side*11,-.16f,1.1f);
    const float h=8.f+noise(key)*7.7f;
    const V crater=base+V(side*5,h,0);
    for(int i=0;i<7;i++){
        const float a=i*(TAU/7),b=a+TAU/7;
        const V u=base+V(10*std::cos(a),0,9.5f*std::sin(a));
        const V v=base+V(10*std::cos(b),0,9.5f*std::sin(b));
        const V l=crater+V(2.1f*std::cos(a),0,2.05f*std::sin(a));
        const V r=crater+V(2.1f*std::cos(b),0,2.05f*std::sin(b));
        world.tri(u,v,l,c.ground*(.68f+noise(key+i)*.79f));
        world.tri(l,v,r,c.face*(.73f+noise(key+i+4)*.34f));
        world.tri(l,r,crater+V(0,-.35f,0),c.light*1.3f);
        if(i%3==0)world.beam(l,u,.33f,c.accent*(.48f+.5f*noise(key+i+11)));
    }
    const V pool=base+V(-side*9,.23f,0);
    line(world,pool+V(0,0,-7),pool+V(-side*1.2f,.005f,5.4f),1.3f,c.light*.72f);
    line(world,pool+V(0,.018f,-7.1f),pool+V(-side*.93f,.018f,5.42f),.24f,c.accent*.91f);
    if(key%3!=0)return;
    for(int i=0;i<12;i++){
        const float r=noise(key+19+unsigned(i)*11u);
        const float age=float(std::fmod(game.t*.62+i*.093f+r*1.73f,1.));
        const V a=crater+V((r-.5f)*11*age,age*(1-age)*(13+r*21),std::sin(r*TAU)*5*age);
        const V tail=a-V((r-.5f)*.52f,.48f-age*.86f,0);
        fx.beam(tail,a,.095f+r*.075f,c.accent*2.1f,(1-age)*.91f);
    }
}

void halo(V p,float radius,float angle,float tilt,V light,float alpha){
    for(int i=0;i<14;i++){
        const float a=angle+i*(TAU/14),b=a+TAU*.053f;
        const V l=p+V(radius*std::cos(a),radius*std::sin(a)*tilt,radius*std::sin(a)*.42f);
        const V r=p+V(radius*std::cos(b),radius*std::sin(b)*tilt,radius*std::sin(b)*.42f);
        fx.beam(l,r,.094f,light,alpha);
    }
}

void ruins(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f,t=float(game.t);
    const float slide=std::sin(t*.76f+noise(key)*TAU);
    box(p+V(side*5,-.25f,0),V(4,.78f,5.8f),c.ground*1.48f);
    crystal(p+V(side*3.8f,.48f,-1.3f),1.62f,7.5f,-side*1.6f,.17f,c.face,c.light*.57f);
    crystal(p+V(side*9.2f,.4f,5.2f),2.4f,12.5f,-side*3.f,.87f,c.face*.91f,c.accent*.75f);
    const V core=p+V(side*(4.6f+slide*1.15f),7.f+slide*.79f,-1.25f);
    world.gem(core,.73f,1.34f,c.light*1.6f,t*.78f+noise(key+44)*TAU);
    halo(core,2.15f,t*.51f,.62f,c.accent*1.55f,.81f);
    for(int i=0;i<3;i++){
        const V foot=p+V(side*(1.5f+i*1.44f),.57f,-2.6f);
        line(world,foot,foot+V(side*.35f,0,2.5f),.12f,c.light*.76f);
    }
    if(key%3==1){
        const V top=p+V(side*10,9+slide*1.6f,5.3f);
        fx.beam(core,top,.095f,c.light,.71f);
        halo(top,1.45f,-t*.65f,1.f,c.light,.84f);
        const V crown=top+V(side*(1.7f+slide*.73f),3.8f,0);
        const V left=crown+V(-1.96f,.27f,-.15f),right=crown+V(1.76f,.61f,-.15f);
        const V point=crown+V(.12f,-1.21f,-.31f),back=crown+V(0,.07f,1.2f);
        world.tri(left,right,point,c.face*1.54f);
        world.tri(left,right,back,c.face*2.17f);
        world.tri(right,point,back,c.face*.81f);
        world.beam(left,point,.086f,c.light*1.8f);
        world.beam(point,right,.086f,c.accent*1.67f);
    }
}

void island(V p,const Palette& c,unsigned key){
    const float side=p.x<0?-1.f:1.f;
    const V center=p+V(side*(8.f+noise(key)*4),3+noise(key+1)*7,std::sin(float(game.t)*.42f+noise(key+7)*TAU)*.63f);
    const V tip=center+V(side*1.3f,-3.8f,1.5f),crown=center+V(0,1.7f,0);
    for(int i=0;i<5;i++){
        const float a=i*(TAU/5),b=a+TAU/5;
        const V l=center+V(4.7f*std::cos(a),0,5.6f*std::sin(a));
        const V r=center+V(4.7f*std::cos(b),0,5.6f*std::sin(b));
        world.tri(l,r,tip,c.ground*(.76f+i*.18f));
        world.tri(l,r,crown,c.face*(.76f+i*.14f));
        world.beam(l,r,.084f,c.light*.82f);
    }
    const V node=crown+V(0,1.51f,0);
    world.gem(node,.47f,.95f,c.accent*1.35f,float(game.t)*.8f+noise(key+9));
    halo(node,1.37f,float(game.t)*.4f,.41f,c.light*1.28f,.66f);
    for(int i=0;i<2;i++){
        const V chip=center+V(-side*(3.7f+i*2.05f),-3.4f-i*1.25f,-3.8f+i*4.1f);
        world.gem(chip,.57f+i*.19f,.65f,c.face,.83f);
    }
}

void portal(float z,const Palette& c){
    const float time=float(game.t);
    const V core(0,2.35f,z);
    for(int band=0;band<2;band++){
        const float radius=13.2f+band*1.36f;
        const float phase=time*(band?.31f:-.46f);
        for(int i=0;i<26;i++){
            const float a=phase+i*(TAU/26),b=a+TAU*.031f;
            const V l=core+V(radius*std::cos(a),radius*.75f*std::sin(a),0);
            const V r=core+V(radius*std::cos(b),radius*.75f*std::sin(b),0);
            if(l.y>.15f&&r.y>.15f)world.beam(l,r,.19f+band*.06f,(i%4?c.light:c.accent)*(1.46f-band*.19f));
            if(l.y<-1.55f&&r.y<-1.55f)line(fx,V(l.x,.04f,l.z),V(r.x,.04f,r.z+.22f),.14f,c.accent,.57f);
        }
    }
}

void weather(int biome,float intensity){
    if(intensity<=.005f)return;
    const bool rain=biome==4;
    const int count=rain?104:49;
    const V light=colors[biome].light;
    for(int i=0;i<count;i++){
        const unsigned key=1777u+unsigned(i)*173u;
        const float r=noise(key),depth=1.5f+noise(key+1)*85.f;
        const double offset=std::fmod(game.t*(rain?2.15+r: .26+r*.29)+noise(key+3)*3.,1.);
        const float y=static_cast<float>(1.-offset)*19.5f;
        const V a((noise(key+2)*2-1)*(12+depth*.49f)+r*y*.29f,y,depth);
        const V d=rain?V(-.23f-r*.25f,-.69f-r*.63f,0):V(.028f,-.08f-r*.025f,0);
        fx.beam(a,a+d,rain?.032f:.063f,light,intensity*(.18f+r*.35f)*smooth(y*.9f));
    }
}
}

void scenery(){
    const double laneRow=std::floor(game.dist/10.);
    for(int j=-2;j<15;j++){
        const double at=(laneRow+j)*10.;
        map::lane(at,float(at-game.dist));
    }

    // Keep the changing part of each map in stable world-space cells.
    const double base=std::floor(game.dist/16.);
    const unsigned wrapped=static_cast<unsigned>(std::fmod(base,4294967296.));
    for(int j=-2;j<11;j++){
        const double at=(base+j)*16.+8.;
        const float z=float(at-game.dist);
        const unsigned cell=wrapped+unsigned(j);
        const int biome=game.zone(at);
        const map::Palette& c=map::colors[biome];
        for(int side=-1;side<=1;side+=2){
            const unsigned key=cell*173u+(side<0?49u:89u);
            const V p(side*12.6f,0,z);
            switch(biome){
                case 0: map::coast(p,c,key); break;
                case 1: map::harbor(p,c,key); break;
                case 2: map::canyon(p,c,key); break;
                case 3: map::city(p,c,key); break;
                case 4: map::storm(p,c,key); break;
                case 5: map::frozen(p,c,key); break;
                case 6: map::volcano(p,c,key); break;
                case 7: map::ruins(p,c,key); break;
                case 8: map::island(p,c,key); break;
            }
        }
        if(biome==3&&cell%10u>=4u&&cell%10u<=7u)map::tunnel(z,c,cell);
        if(biome==8&&cell%5u==3u)map::portal(z,c);
    }
    const int back=game.zone(game.dist-45.),next=game.zone(game.dist+45.);
    const float t=zoneBlend();
    map::weather(4,mix(back==4?1.f:0.f,next==4?1.f:0.f,t));
    map::weather(5,mix(back==5?1.f:0.f,next==5?1.f:0.f,t));
}
