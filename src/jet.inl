// Aircraft coordinates are in metres, with +Z pointing towards the nose.
void jet(){
    const int model=nav.page==HANGAR?preview[0]:profile.jet;
    const int paint=nav.page==HANGAR?preview[1]:profile.paint;
    const int trail=nav.page==HANGAR?preview[2]:profile.trail;
    const V liveries[]={V(.76f,.83f,1),V(1,.21f,.06f),V(.07f,.92f,.56f),V(.66f,.16f,1)};
    const V accents[]={V(1.36f,.065f,.065f),gold,mint,pink};
    const V exhaust[]={V(.06f,.66f,1.8f),gold,mint,V(.86f,.15f,1.7f)};
    const V hull=liveries[paint],stripe=accents[paint],steel(.17f,.22f,.34f),ink(.017f,.028f,.067f);
    const auto pose=game.pose();
    const float power=game.boost;
    const V flame=lerp(exhaust[trail],trail?exhaust[trail]*1.6f:V(.35f,.39f,2.2f),power);
    const float span[]={2.35f,2.16f,2.47f,2.08f};
    const float tipZ[]={-.64f,-.34f,-.42f,-1.03f};
    for(int side:{-1,1}){
        auto p=[&](float x,float y,float z){return pose(V(side*x,y,z));};
        // Faceted nose, intake shoulders and raised spine between the engines.
        V nose=p(0,.04f,3.35f),chin=p(0,-.22f,1.12f),sill=p(.36f,.2f,1.13f);
        V ridge=p(0,.32f,1.4f),lip=p(.32f,-.09f,1.18f),back=p(0,.34f,-.68f);
        V waist=p(.43f,.25f,-.51f),keel=p(0,-.18f,-1.48f),stern=p(.21f,.1f,-1.49f);
        world.tri(nose,ridge,sill,hull);
        world.tri(nose,sill,lip,hull*.55f);
        world.tri(nose,lip,chin,steel);
        world.quad(sill,ridge,back,waist,hull*.84f);
        world.quad(sill,waist,stern,lip,steel);
        world.quad(chin,lip,stern,keel,ink);
        world.tri(waist,back,stern,hull*.59f);
        world.quad(back,stern,keel,p(0,.13f,-1.57f),steel*.63f);
        world.beam(p(0,.14f,-1.59f),p(0,-.13f,-1.52f),.042f,stripe);
        for(int i=0;i<4;i++){
            float z=-.39f-.082f*i;
            world.beam(p(.033f,.349f,z),p(.175f,.327f,z-.012f),.019f,steel);
        }
        // Smoked bubble canopy with a gold reflection and a dark rear frame.
        V screen=p(0,.31f,1.76f),crown=p(0,.64f,.76f),rim=p(.285f,.31f,.64f);
        V arch=p(0,.58f,.19f),corner=p(.24f,.31f,.08f),base=p(0,.34f,-.32f);
        world.tri(screen,crown,rim,side>0?gold*.93f:V(.44f,.13f,.045f));
        world.quad(crown,arch,corner,rim,side>0?V(.54f,.25f,.16f):steel);
        world.tri(arch,corner,base,ink);
        world.beam(arch,corner,.036f,hull);
        world.beam(corner,rim,.044f,ink);
        world.beam(rim,screen,.043f,ink);

        // Swept trapezoidal wings with separate hinged ailerons and tip rails.
        float w=span[model],z=tipZ[model];
        V root=p(.31f,.105f,1.69f),tip=p(w,.025f,z),end=p(w-.06f,.025f,z-.48f);
        V hinge=p(.76f,.105f,-.84f),lower=p(.78f,-.12f,-.82f);
        world.quad(root,tip,end,hinge,hull*.83f);
        world.quad(root,tip,end,lower,steel);
        world.tri(hinge,end,lower,ink);
        world.beam(root,tip,.037f,hull*1.4f);
        auto panel=[&](float a,float b,V color){
            V offset=pose.up*.013f;
            world.quad(lerp(root,tip,a)+offset,lerp(root,tip,b)+offset,
                       lerp(hinge,end,b)+offset,lerp(hinge,end,a)+offset,color);
        };
        panel(.51f,.523f,steel);
        panel(.74f,.775f,ink);
        panel(.8f,.94f,stripe);
        V joint=lerp(hinge,end,.29f),edge=lerp(hinge,end,.91f);
        V deflect=pose.up*(side*game.lean*.19f)-pose.forward*.21f;
        world.quad(joint,edge,edge+deflect,joint+deflect,hull*.51f);
        world.beam(joint,edge,.024f,ink);
        V rail=p(w,.026f,z+.25f),cap=p(w,.026f,z-.66f);
        world.beam(rail,cap,.084f,steel);
        world.beam(cap,lerp(cap,rail,.21f),.062f,side<0?pink*2:mint*2);

        // Swift has forward canards. Bastion has reinforced wing roots.
        if(model==1){
            V canard=p(1.24f,.185f,.54f);
            world.tri(p(.31f,.18f,1.88f),canard,p(.4f,.17f,.75f),hull);
            world.beam(canard,p(.4f,.17f,.75f),.055f,stripe);
        }else if(model==2){
            V front=p(.78f,.17f,.67f),outer=p(1.38f,.14f,-.45f),rear=p(1.02f,.28f,-1.05f);
            world.tri(front,outer,rear,hull*.49f);
            world.tri(outer,rear,p(.86f,0,-1.25f),steel);
            world.beam(outer,rear,.065f,stripe);
        }
        // Horizontal stabilators move together for pitch and split for roll.
        V a=p(.67f,.02f,-.76f),b=p(1.73f,-.03f,-1.56f);
        float elevator=-game.pitch*.53f+game.lean*side*.14f;
        V c=p(1.63f,elevator,-1.93f),d=p(.77f,elevator,-1.65f);
        world.quad(a,lerp(a,b,.78f),lerp(d,c,.78f),d,hull*.78f);
        world.quad(lerp(a,b,.78f),b,c,lerp(d,c,.78f),steel);
        world.beam(c,d,.035f,ink);
        // Canted twin fins, squadron markings and rudder seams.
        float rake=model==3?1.49f:1.14f,height=model==2?1.23f:1.11f;
        V foot=p(.65f,.24f,-.04f),heel=p(.74f,.15f,-1.51f);
        V peak=p(rake,height,-1.07f),tail=p(rake+.01f,height,-1.6f);
        V mid=lerp(foot,heel,.58f)+pose.right*(-side*.065f);
        V top=lerp(peak,tail,.58f);
        world.quad(foot,peak,top,mid,hull*.79f);
        world.quad(mid,top,tail,heel,steel);
        world.quad(foot,peak,tail,heel,hull*.42f);
        world.beam(heel,tail,.032f,ink);
        world.beam(peak,tail,.065f,stripe);
        for(float k:{.69f,.82f}){
            V off=pose.right*(-side*.028f);
            world.beam(lerp(foot,peak,k)+off,lerp(mid,top,k)+off,.051f,stripe);
        }

        // Tapered engine shrouds, segmented titanium petals and hot inner rings.
        V exit=pose(Game::nozzle(side));
        V shoulder=p(.69f,.16f,.94f),intake=p(.75f,-.23f,.82f);
        world.quad(sill,shoulder,intake,lip,ink);
        world.beam(shoulder,intake,.048f,hull);
        float flicker=.96f+.04f*std::sin(49*float(game.t)+side);
        float length=(.45f+power*1.17f)*flicker;
        constexpr int segments=16;
        for(int j=0;j<segments;j++){
            float angle=j*TAU/segments,next=(j+1)*TAU/segments;
            V u=pose.right*std::cos(angle)+pose.up*std::sin(angle);
            V v=pose.right*std::cos(next)+pose.up*std::sin(next);
            auto band=[&](float z0,float r0,float z1,float r1,V color){
                V start=exit+pose.forward*z0,finish=exit+pose.forward*z1;
                world.quad(start+u*r0,start+v*r0,finish+v*r1,finish+u*r1,color);
            };
            float shade=.6f+.32f*std::sin(angle)+.08f*std::cos(angle);
            band(2.64f,.19f,.72f,.36f,hull*shade);
            band(.72f,.36f,.43f,.315f,hull*(shade*.74f));
            band(.43f,.315f,.36f,.33f,ink);
            band(.36f,.33f,0,.285f,steel*(shade+(j%2?.54f:0)));
            band(0,.285f,0,.23f,ink);
            band(0,.23f,.04f,.19f,flame*(j%2?.82f:1.55f));
            band(.04f,.19f,.06f,.135f,flame*(.37f+power));
            world.tri(exit+u*.135f+pose.forward*.06f,exit+v*.135f+pose.forward*.06f,
                      exit+pose.forward*.06f,white*(1.15f+power));
            V neck=exit-pose.forward*(length*.42f);
            fx.quad(exit+u*.203f,exit+v*.203f,neck+v*.125f,neck+u*.125f,flame,.44f);
            fx.tri(neck+u*.125f,neck+v*.125f,exit-pose.forward*length,flame,.32f);
        }
        const auto& path=game.trail[side>0?1:0];
        V start=exit,off(.115f,0,0);
        for(auto it=path.rbegin();it!=path.rend();++it){
            float k=clamp(1-float(game.t-it->birth)*4.5f,0,1);
            if(k<=0)break;
            V width(.04f+.08f*k,0,0);
            V color=lerp(exhaust[trail],trail?exhaust[trail]*1.6f:pink,it->strength);
            fx.quad(start-off,start+off,it->p+width,it->p-width,color,k*(.26f+.44f*it->strength));
            start=it->p;off=width;
        }
    }
}
