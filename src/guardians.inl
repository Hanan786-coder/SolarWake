// Guardian parts use the same player-relative coordinate system as the arena shots.
namespace guardianArt {
using namespace hazardArt;

struct Model {
    V center,right,up,front;
    float time,charge;
    V point(float x,float y,float z)const{return center+right*x+up*y+front*z;}
    V radial(float angle)const{return right*std::cos(angle)+up*std::sin(angle);}

    // A tapered collar with a faceted metallic finish. The two ends can be
    // offset laterally to join sections of neck or limb without opening gaps.
    void collar(V from,V to,float r,float end,V paint,int n=10)const{
        V a=right;
        for(int i=1;i<=n;i++){
            float angle=TAU*i/n;
            V b=radial(angle);
            world.quad(from+a*r,from+b*r,to+b*end,to+a*end,
                       paint*(.72f+.3f*std::sin(angle)+.09f*std::cos(angle)));
            a=b;
        }
    }
    void arc(V p,float r,float width,float start,float sweep,V color,int n=6)const{
        V a=radial(start);
        for(int i=1;i<=n;i++){
            V b=radial(start+sweep*i/n);
            world.quad(p+a*r,p+b*r,p+b*(r+width),p+a*(r+width),color);
            a=b;
        }
    }
    void reactor(bool exposed)const{
        V signal=exposed?gold*1.65f:ice*.75f;
        if(exposed)signal=lerp(signal,white*3,smooth(game.arena.impactFlash*10));
        V cap=center+front*1.65f;
        collar(center-front*3,center,2.7f,3.63f,titanium,16);
        collar(center,cap,3.63f,2.84f,armor*2,16);
        collar(cap,center,2.84f,2.28f,titanium,16);
        for(int i=0;i<8;i++){
            arc(cap+front*.04f,2.76f,.28f,i*PI/4,.61f,titanium*2,3);
            arc(cap+front*.08f,2.78f,.15f,i*PI/4,.42f,signal,3);
        }
        // Round convex lens with a white-hot nucleus when the shell retracts.
        V body=exposed?V(1.52f,.32f,.04f):glass;
        collar(center-front*2.35f,center,0,2.37f,body,16);
        collar(center,cap,2.37f,1.69f,body,16);
        collar(cap,center+front*2.25f,1.69f,.81f,exposed?gold*2:glass*.7f,16);
        collar(center+front*2.25f,center+front*2.44f,.81f,0,exposed?white*3:armor,16);
        for(int i=0;i<3;i++)
            arc(center+front*2.18f,1.92f,.14f,i*TAU/3+time*1.7f,1.63f,signal);
        if(!exposed){
            for(int i=0;i<6;i++){
                V a=radial(i*TAU/6),b=radial((i+1)*TAU/6);
                V apex=center+front*2.85f;
                world.tri(apex,cap+a*2.62f,cap+b*2.62f,glass*(i%2?.91f:.53f));
                world.beam(apex,cap+a*2.62f,.086f,ice);
            }
        }
    }

    void manta()const{
        const V enamel(.09f,.32f,.54f),pearl(.58f,.88f,1.14f);
        V light=lerp(mint*1.75f,dangerLight*2,charge);
        for(int side:{-1,1}){
            auto p=[&](float x,float y,float z){return point(x*side,y,z);};
            V crest=p(0,3.26f,-1),spike=p(0,5.14f,-5),ridge=p(4,2,-1);
            world.tri(crest,spike,ridge,pearl*.72f);
            world.tri(crest,ridge,p(2,.4f,1),enamel);
            // Four flexible sections. Their shared leading edges carry charge
            // from the outer extremities towards the emitter.
            V lead=p(2.24f,.25f,1.13f),highEdge=crest,lowEdge=p(0,-3.3f,-1);
            V back=p(0,-.76f,-9);
            for(int i=1;i<=4;i++){
                float u=i*.25f,x=2.24f+u*13.5f;
                float y=std::sin(PI*u)*2.07f+u*3.7f*std::sin(time*1.75f-2*u);
                V nose=p(x,y,1.13f+3.1f*std::sin(PI*u)-u*4.5f);
                V top=p(x,y+(1-u)*2.16f,-3.37f*u);
                V bottom=p(x,y-(1-u)*2.42f,-3.37f*u);
                V aft=p(x,y-.84f*(1-u),mix(-9,-3.37f,u));
                world.quad(lead,nose,top,highEdge,i%2?pearl:enamel*1.5f);
                world.quad(lead,nose,bottom,lowEdge,i%2?enamel:glass);
                world.quad(highEdge,top,aft,back,enamel);
                world.quad(lowEdge,bottom,aft,back,armor);
                world.beam(lead,nose,.25f,light);
                world.beam(lead,lowEdge,.11f,titanium*2);
                world.beam(lerp(lead,lowEdge,.47f),lerp(nose,bottom,.47f),.09f,light);
                lead=nose;highEdge=top;lowEdge=bottom;back=aft;
            }
            V horn=p(5.4f,-2.45f,6.7f);
            world.tri(p(2.38f,-1.34f,0),p(5,.56f,2),horn,pearl);
            world.tri(p(2.38f,-1.34f,0),p(4,-2,1),horn,enamel);
            world.beam(horn,p(5,.56f,2),.15f,light);
            world.gem(horn,.31f+charge*.22f,.3f+charge*.22f,light,time);
        }
    }

    void hydra()const{
        V brass(.99f,.4f,.12f),hot=lerp(gold,dangerLight*2,charge);
        for(int side=-1;side<=1;side++){
            float phase=time*1.5f+side*2;
            V head=point(side*(9+std::sin(phase)),(side?1.4f:6.7f)+.53f*std::cos(phase),1);
            V root=point(side*2,side?-1.8f:1.3f,-3.5f),base=root;
            V elbow=point(side*7,side?-3.3f:4.8f,-5);
            for(int i=1;i<=7;i++){
                float u=i/7.f;
                V joint=lerp(elbow,head-front*2,u);
                V next=lerp(lerp(root,elbow,u),joint,u);
                collar(base,next,1.22f,1.05f,armor*2,8);
                world.gem(next,1.31f,1.32f,i%2?brass:titanium,.44f);
                base=next;
            }
            // Each neck terminates in a three-cell rotary launcher.
            collar(base,head,1.6f,2.76f,brass,8);
            collar(head,head+front*.8f,2.76f,2.31f,titanium,8);
            collar(head+front*.8f,head+front*.8f,2.31f,0,armor,8);
            for(int k:{-1,1}){
                V horn=head+right*(k*2.9f)+up*3.4f-front*1.53f;
                world.tri(horn,head+right*(k*2.7f),head+up*2.7f,brass*1.2f);
                world.beam(horn,head+right*(k*2.7f),.18f,hot);
            }
            for(int j=0;j<3;j++){
                V port=head+front*.88f+radial(j*TAU/3+phase*.35f)*1.17f;
                collar(port,port+front*.58f,.89f,.78f,titanium,8);
                arc(port+front*.6f,.54f,.24f,0,TAU,hot,8);
                collar(port+front*.6f,port+front*(1.26f+charge*.55f),.52f,0,
                       lerp(brass,white*2,charge),8);
            }
        }
    }

    void kraken()const{
        V violet(.44f,.14f,.83f),light=lerp(V(1.29f,.2f,2.14f),dangerLight,charge);
        // Tapered mantle and a crown of backward-swept blades.
        V crown=point(0,4.13f,-2.8f);
        collar(point(0,0,-2),crown,4.25f,3.5f,violet,12);
        collar(crown,point(0,7.9f,-6),3.5f,.02f,titanium*1.36f,12);
        for(int side:{-1,1}){
            V horn=point(side*6.44f,7,-5.25f);
            world.tri(crown,horn,point(side*3.7f,.6f,-1),violet);
            world.beam(horn,point(side*3.7f,.6f,-1),.18f,light);
            // Each arm carries an undulation from the base to its hooked tip.
            for(int i=0;i<4;i++){
                V last=point(side*2,-1,-2);
                for(int j=1;j<=9;j++){
                    float u=j/9.f,phase=time*2.2f+side+i*1.86f-u*5;
                    float x=2+u*(3+3.05f*i)+u*1.7f*std::sin(phase);
                    float y=-1-u*(8.4f-i*2.07f)+u*std::cos(phase)*2.6f+u*u*u*i;
                    V next=point(side*x,y,-2+u*(i%2?4.f:9.f)+u*std::sin(phase)*2);
                    float r=1.04f-.86f*u;
                    collar(last,next,r+.16f,r,i%2?violet*.8f:titanium,6);
                    world.gem(next,r*1.18f,r*1.17f,violet,phase);
                    if(j%2)world.gem(next+front*r,r*.52f,r*.52f,light,phase);
                    last=next;
                }
            }
        }
        auto& a=game.arena;
        for(int i=0;i<2;i++){
            V pod=center+right*(i?-9.f:9.f)+front*2+up*2;
            V mount=pod-front*1.5f;
            collar(center-front*2,mount,1.68f,1.39f,titanium,8);
            collar(mount,pod,1.86f,1.98f,armor*2,10);
            collar(pod,pod,1.98f,0,armor,10);
            if(a.turrets[i]<=0){
                world.gem(pod,.86f,.63f,V(.47f,.062f,.017f),.2f);
                continue;
            }
            collar(pod,pod+front*.91f,1.98f,1.38f,violet,10);
            float hit=a.selected()==i?smooth(a.impactFlash*10):0;
            arc(pod+front*.94f,1.12f,.27f,0,TAU,lerp(gold*2,white*3,hit),16);
            world.gem(pod+front*.95f,1.12f,1.12f,gold*1.95f,time*2);
            for(int j=0;j<3;j++)
                arc(pod+front*.36f,2.14f,.18f,j*TAU/3-time*2,1.41f,warningLight);
        }
    }
    // Use deterministic shrapnel so paused frames and the gameplay RNG stay stable.
    void explosion(float t)const{
        float fade=1-smooth((t-.25f)/.85f);
        float radius=2+18*std::sqrt(t);
        V color=lerp(white*2.6f,gold*2,smooth(t*4));
        for(int i=0;i<12;i++){
            float a=i*TAU/12;
            V x=radial(a),y=radial(a+TAU/12);
            fx.quad(center+x*radius,center+y*radius,center+y*(radius+.45f),
                    center+x*(radius+.45f),color,fade*.68f);
            fx.tri(center,center+x*(radius*.75f),center+y*(radius*.75f),
                   color,fade*high(0,1-t*2.2f));
        }
        for(unsigned i=0;i<44;i++){
            V axis=radial(i*2.4f),edge=radial(i*2.4f+PI*.5f+t*7);
            V travel=axis*(4+noise(i+71)*14)+front*(noise(i+84)*10-4);
            V p=center+travel*(.23f+t)-up*(t*t*8);
            float r=fade*(.18f+.62f*noise(i+46));
            world.tri(p+axis*r,p+edge*r,p-axis*r,i%3?titanium:gold*fade);
            fx.beam(p,p-travel*.12f,.2f*fade,gold*2,fade);
        }
    }
};
}

void drawGuardian(){
    auto& a=game.arena;
    V facing=a.direction(a.toward()),vertical(0,1,0);
    guardianArt::Model model{a.local(a.boss),cross(facing,vertical),vertical,facing,
        a.time,smooth(1-(a.period-a.phase)/1.3f)};
    if(a.dying>0){
        model.explosion(a.dying);
        if(a.dying>.34f)return;
        float scale=1-smooth(a.dying/.34f);
        model.right=model.right*scale;
        model.up=model.up*scale;
        model.front=model.front*scale;
    }
    if(a.kind==0)model.manta();
    else if(a.kind==1)model.hydra();
    else model.kraken();
    model.reactor(a.exposed);
}
