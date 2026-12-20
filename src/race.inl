// Included inside namespace wake. Track generation uses a separate seed from visual effects.
struct Beat {int lane; Hazard kind;};
// Four beats per section. Lane changes are at most one step, including section joins.
// The first two sets introduce steering, then height. Later sets combine both axes.
constexpr Beat sections[][4]={
    {{0,OPEN},{1,MINE},{1,OPEN},{0,ROCK}},
    {{0,MINE},{-1,FREIGHT},{-2,ROCK},{-1,OPEN}},
    {{0,OPEN},{-1,VORTEX},{0,MINE},{1,SPLIT}},
    {{0,ROCK},{1,FREIGHT},{2,MINE},{1,WALL}},
    {{0,OPEN},{1,ROCK},{0,SPLIT},{-1,FREIGHT}},
    {{0,MINE},{-1,MINE},{-1,VORTEX},{0,WALL}},
    {{0,ROCK},{0,OPEN},{1,FREIGHT},{0,MINE}},
    {{0,SPLIT},{-1,ROCK},{-2,VORTEX},{-1,MINE}},

    {{0,RAMP},{0,WAVE},{1,OPEN},{0,MINE}},
    {{0,BRIDGE},{0,SECRET},{-1,OPEN},{0,ROCK}},
    {{0,WAVE},{-1,RAMP},{-1,ROCK},{0,WALL}},
    {{0,LASER},{1,OPEN},{1,WAVE},{0,FREIGHT}},
    {{0,BRIDGE},{1,SECRET},{2,VORTEX},{1,OPEN}},
    {{0,RAMP},{-1,ELECTRIC},{-2,ROCK},{-1,SPLIT}},
    {{0,VORTEX},{1,WAVE},{2,RAMP},{1,ROCK}},
    {{0,SECRET},{-1,BRIDGE},{0,OPEN},{1,WALL}},

    {{0,DRONE},{1,FREIGHT},{2,BLADE},{1,OPEN}},
    {{0,ROCK},{-1,MISSILE},{0,DRONE},{1,WALL}},
    {{0,WAVE},{0,BREACH},{1,TORNADO},{0,ROCK}},
    {{0,TORNADO},{-1,WALL},{-2,FREIGHT},{-1,VORTEX}},
    {{0,BLADE},{-1,BRIDGE},{-1,SECRET},{0,MINE}},
    {{0,MISSILE},{1,ROCK},{2,ELECTRIC},{1,RAMP}},
    {{0,DRONE},{-1,BREACH},{-2,WAVE},{-1,WALL}},
    {{0,BREACH},{1,LASER},{0,OPEN},{-1,SPLIT}},

    {{0,WALL},{1,BLADE},{0,WALL},{-1,DRONE}},
    {{0,SPLIT},{1,TORNADO},{2,BRIDGE},{1,SECRET}},
    {{0,BRIDGE},{-1,VORTEX},{-2,RAMP},{-1,LASER}},
    {{0,MISSILE},{-1,WAVE},{0,MINE},{1,BREACH}},
    {{0,RAMP},{0,WAVE},{-1,FREIGHT},{0,BRIDGE}},
    {{0,ELECTRIC},{1,BREACH},{1,VORTEX},{0,WALL}},
    {{0,MINE},{1,WALL},{2,TORNADO},{1,MISSILE}},
    {{0,FREIGHT},{-1,BLADE},{0,DRONE},{-1,ELECTRIC}},

    {{0,SECRET},{1,BLADE},{0,RAMP},{-1,MISSILE}},
    {{0,WALL},{-1,TORNADO},{-2,WALL},{-1,BRIDGE}},
    {{0,DRONE},{1,WAVE},{0,BREACH},{-1,BRIDGE}},
    {{0,SPLIT},{-1,ELECTRIC},{-2,MISSILE},{-1,WALL}},
    {{0,BRIDGE},{0,WAVE},{1,DRONE},{0,SECRET}},
    {{0,TORNADO},{-1,FREIGHT},{0,BLADE},{1,LASER}},
    {{0,BREACH},{-1,BRIDGE},{0,VORTEX},{-1,RAMP}},
    {{0,MISSILE},{1,WALL},{0,MINE},{-1,WALL}},

    {{0,LASER},{1,BRIDGE},{2,WAVE},{1,MISSILE}},
    {{0,WAVE},{-1,WALL},{0,ELECTRIC},{1,BRIDGE}},
    {{0,BRIDGE},{-1,RAMP},{-2,MISSILE},{-1,DRONE}},
    {{0,DRONE},{1,BLADE},{0,BRIDGE},{-1,LASER}},
    {{0,TORNADO},{1,BREACH},{2,MISSILE},{1,SECRET}},
    {{0,WALL},{-1,SECRET},{0,WAVE},{-1,BLADE}},
    {{0,BRIDGE},{1,ELECTRIC},{0,BRIDGE},{-1,WALL}},
    {{0,MISSILE},{-1,WALL},{-2,WAVE},{-1,BRIDGE}}
};

bool aimAssist(){return opt.difficulty<2;}

struct Shot {
    V p,velocity;
    bool missile;
    unsigned target;
};

#include "arena.h"
struct Game {
    Arena arena;
    int nextArena=5000;
    Mode mode=TITLE;
    double t=0,dist=0,protectedUntil=0;
    bool protectedNow()const{return t<protectedUntil;}
    bool blinkOff()const{
        return mode==PLAY&&protectedNow()&&int((protectedUntil-t)*10)%2==1;
    }
    float x=0,v=0,speed=25,energy=0,boost=0,hit=0,flash=0,notice=0;
    long long score=0,best=0;
    bool newRecord=false,cleared=false,burning=false;
    int hull=3,chain=0,gates=0,maxChain=0,coins=0,nearMisses=0,bosses=0,bossHP=0;
    int nextCheckpoint=500;
    float powers[POWER_COUNT]={},remaining=0,pursuit=0;
    float roll=0,rollCooldown=0,lift=0,climb=0,rollDir=1;
    float lean=0,pitch=0;
    bool rollHeld=false,jumpHeld=false;
    unsigned sequence=0,runSeed=0;
    unsigned nextBarrier=2;
    unsigned nextFighter=3;
    unsigned nextTurret=7;
    int currentSection=0;
    char message[48]={};
    std::vector<Gate> course;
    std::vector<Pickup> pickups;
    std::vector<Spark> sparks;
    std::vector<Wake> trail[2];
    std::vector<Shot> shots;
    // The gate only triggers the encounter. The jet and its rounds outlive that gate.
    Gate rival;
    std::vector<FighterBullet> bullets;
    bool fighting()const{return rival.kind==FIGHTER&&!rival.destroyed;}
    float bulletTime()const{return .76f-.035f*opt.difficulty;}
    float incoming()const{
        return bullets.empty()?0.f:bullets.front().remaining;
    }
    static constexpr float reload=1.8f;
    float gunCooldown=0,missileCooldown=0,hitMarker=0;

    int goal()const{return opt.discipline==BOSS_RUSH?3:targets[opt.level];}
    int progress()const{return opt.discipline==BOSS_RUSH?bosses:opt.level==2?coins:gates;}
    int maxHull()const{return opt.discipline==SURVIVAL?1:lives[opt.difficulty]+(profile.jet==2);}
    bool inBoss()const{return arena.active;}
    const char* enemy()const{
        const char* names[]={"MANTA","HYDRA","KRAKEN"};
        return names[arena.active?arena.kind:bosses%3];
    }
    int zone(double meters)const{
        meters+=opt.level==2?1000:opt.level==3?5000:0;
        if(meters<500)return 0;
        if(meters<8000)return 1+int(meters/1000.);
        return int(noise(runSeed+unsigned(meters/1000.)*337u)*9);
    }
    int theme()const{return zone(dist);}
    int tierAt(double meters)const{
        return int(low(5,float(opt.difficulty+int(meters/1000.))));
    }
    int tier()const{return tierAt(dist);}
    float baseSpeed(int rank)const{return 25.f*(1.f+rank*.25f)*opt.pace*.01f;}
    float cruise()const{return baseSpeed(tier());}
    float spacing()const{
        // Budget for the Comet under full boost, including a tier change before the next gate.
        int rank=tierAt(dist+(course.empty()?0:course.back().z)+100);
        return high(28,baseSpeed(rank)*1.55f*(.87f-.062f*rank));
    }
    void clockText(char* out,int size)const{
        long long sec=static_cast<long long>(t);
        if(sec<3600)std::snprintf(out,size,"%02lld:%02lld",sec/60,sec%60);
        else std::snprintf(out,size,"%lld:%02lld:%02lld",sec/3600,(sec/60)%60,sec%60);
    }
    int mult()const{return 1+int(low(4,float(chain/3)));}
    int award(int points){
        if(powers[DOUBLE_SCORE]>0)points*=2;
        score+=points;
        if(score>best){best=score;newRecord=true;}
        return points;
    }
    float bank()const{return lean+rollDir*TAU*smooth(roll/.42f);}
    float altitude()const{return 1.25f+lift+.046f*std::sin(float(t)*3.7f)+boost*.08f;}
    // One rigid basis for the airframe, control surfaces and both exhausts.
    struct Pose {
        V origin,right,up,forward;
        V operator()(V p)const{return origin+right*p.x+up*p.y+forward*p.z;}
    };
    Pose pose()const{
        V forward=unit(V(-lean*.48f,.025f+pitch,1));
        V right=unit(cross(V(0,1,0),forward)),up=cross(forward,right);
        float a=bank(),c=std::cos(a),s=std::sin(a);
        return {V(x,altitude(),0),right*c+up*s,up*c-right*s,forward};
    }
    V ship(V p)const{return pose()(p);}
    static V nozzle(int side){return V(.52f*side,0,-1.67f);}
    void burst(V p,V col,int amount){
        for(int j=0;j<amount;j++){
            V u(rnd()*2-1,rnd()*1.6f-.49f,rnd()*2-1);
            sparks.push_back({p,unit(u)*(2+10*rnd()),col*(.7f+1.3f*rnd()),.28f+.54f*rnd()});
        }
    }
    void announce(const char* label,int points=0){
        if(points)std::snprintf(message,sizeof message,"%s  +%d",label,points);
        else std::snprintf(message,sizeof message,"%s",label);
        notice=.75f;
    }
    const Gate* upcoming()const{
        for(const auto& g:course)if(g.live)return &g;
        return nullptr;
    }
    const char* hint(bool touch=false)const{
        auto g=upcoming();
        if(!g)return "";
        if(g->kind==TURRET){
            if(g->fighter.fired&&!g->fighter.resolved)return touch?"UP OR DOWN":"W OR S";
            if(g->disabled||g->fighter.resolved)return "CLEAR";
            return touch?"FIRE / MISSILE":"J FIRE / K MISSILE";
        }
        if(incoming()>0&&incoming()<.37f)return touch?"ROLL NOW":"SHIFT NOW";
        if(g->kind==FIGHTER&&!g->bypassed){
            if(!fighting())return "CLEAR";
            if(rival.locked||incoming()>0)return "MOVE OFF LINE";
            return touch?"FIRE / MISSILE":"J FIRE / K MISSILE";
        }
        if(g->kind==BARRIER)return g->disabled?"GATE OPEN":"FIRE AT CORE";
        if(g->disabled)return "CLEAR";
        if(g->kind==RAMP)return "LINE UP / RAMP";
        if(g->kind==SECRET)return (touch?"DOWN  SHORTCUT":"S  SHORTCUT");
        if(g->lane>0)return (touch?"UP  JUMP":"W  JUMP");
        if(g->lane<0)return (touch?"DOWN  DIVE":"S  DIVE");
        if(g->kind==SPLIT)return (touch?"UP COINS  DN TUNNEL":"W COINS  S TUNNEL");
        if(g->kind==MISSILE||g->kind==DRONE)return "FIRE OR DODGE";
        if(g->kind==MINE)return "FIRE OR BOOST";
        if(g->kind==WALL)return "FIND THE GAP";
        if(g->kind==TORNADO||g->kind==VORTEX)return "STRONG PULL";
        return "";
    }

    Beat route(unsigned i){
        // Authored lesson, salvage run and final assault. Loop for missed objectives.
        static constexpr int stages[][8]={
            {0,1,8,4,9,5,2,7},
            {3,12,14,7,15,20,13,25},
            {16,21,19,24,29,34,39,41}
        };
        unsigned block=i/4;
        if(opt.level)return sections[stages[opt.level-1][block%8]][i%4];
        if(block==0&&opt.discipline!=BOSS_RUSH)return sections[0][i%4];
        unsigned key=runSeed+block*193u;
        if(i%4==0){
            int rank=tierAt(dist+(course.empty()?0:course.back().z));
            int count=16+rank*6+(rank==5?2:0);
            currentSection=int(noise(key)*count);
            // Mix local landmarks with unpredictable sections as the route unfolds.
            const int local[][3]={{0,2,6},{1,3,9},{4,7,15},{12,13,20},{14,18,19},
                                   {8,25,30},{23,28,33},{24,31,35},{38,42,47}};
            if(block%3==0&&rank<5){
                int biome=zone(dist+(course.empty()?0:course.back().z));
                int pick=local[biome][int(noise(key+9)*3)];
                if(pick<count)currentSection=pick;
            }
            // Guarantee an early introduction to both vertical routes.
            if(block==1||block==2)currentSection=(block==1?8:9);
        }
        Beat beat=sections[currentSection][i%4];
        if(noise(key+1)<.5f)beat.lane=-beat.lane;
        return beat;
    }
    void addGate(float z){
        unsigned i=sequence++;
        Beat beat=route(i);
        Gate g;
        g.z=z;g.id=i;g.kind=beat.kind;g.x=beat.lane*3.7f;
        // Preserve authored lane changes and leave time to line up or climb.
        if(mode!=TITLE&&opt.discipline!=BOSS_RUSH&&!inBoss()&&i>=nextTurret&&
           (g.kind==OPEN||g.kind==ROCK||g.kind==MINE||g.kind==FREIGHT)){
            float approach=clamp(baseSpeed(tierAt(dist+z+150))*1.55f*2.f,79,124);
            float depth=course.back().z+approach;
            if(opt.level||dist+depth<nextArena){
                g.kind=TURRET;
                z=g.z=depth;
                nextTurret=i+14;
            }
        }
        // Replace occasional open gates, keeping the authored lane and giving
        // even the fastest boosted Comet time to line up after the prior gate.
        if(mode!=TITLE&&opt.discipline!=BOSS_RUSH&&!inBoss()&&g.kind==OPEN&&i>=nextBarrier){
            float approach=baseSpeed(tierAt(dist+z+150))*1.55f*1.45f;
            float depth=high(z,course.back().z+approach);
            if(opt.level||dist+depth<nextArena){
                g.kind=BARRIER;
                z=g.z=depth;
                nextBarrier=i+9;
            }
        }
        if(mode!=TITLE&&opt.discipline!=BOSS_RUSH&&!inBoss()&&i>=nextFighter&&
           (g.kind==ROCK||g.kind==DRONE||g.kind==MINE)){
            float approach=baseSpeed(tierAt(dist+z+400))*1.55f*3.f;
            float depth=course.back().z+approach;
            if(opt.level||dist+depth<nextArena){
                g.kind=FIGHTER;
                z=g.z=depth;
                nextFighter=i+12;
            }
        }
        float last=course.empty()?0:course.back().x;
        g.x=clamp(g.x,last-3.7f,last+3.7f);
        g.phase=noise(runSeed+i*137u)*TAU;
        configure(g);
        if(!inBoss()&&i%7==4)g.power=int(noise(runSeed+i*331u)*POWER_COUNT);
        course.push_back(g);
        pickups.push_back({g.x,g.gy(),z-3.f});
        if(g.kind==SPLIT){
            // Three levels share the safe branch. The narrow side passage is mine-lined.
            for(int j=1;j<=4;j++)pickups.push_back({g.x,4.45f,z-2.5f*j});
            pickups.push_back({g.x,-.95f,z-4});
        }
        if(g.kind==SPLIT||g.kind==SECRET||g.kind==RAMP){
            for(int j=g.kind==SPLIT?1:2;j<=3;j++)
                pickups.push_back({g.kind==SPLIT?g.danger:g.x,g.gy(),z-3.f*j});
        }
    }
    static void configure(Gate& g){
        float side=g.x>0?-1.f:1.f;
        g.danger=g.x+side*4.8f;
        g.half=1.1f;g.bottom=-2;g.top=7;
        switch(g.kind){
            case TURRET:case BARRIER:g.danger=g.x;g.bottom=.15f;g.top=2.35f;break;
            case WAVE:case LASER:case ELECTRIC:
                g.lane=1;g.danger=0;g.half=11;
                g.top=g.kind==WAVE?2.2f:1.92f;
                if(g.kind==LASER)g.bottom=.75f;
                break;
            case BRIDGE:g.lane=-1;g.danger=0;g.half=11;g.bottom=.17f;break;
            case FREIGHT:g.half=2.5f;g.danger=g.x+side*5.8f;break;
            case MINE:g.bottom=.24f;g.top=2.25f;break;
            case ROCK:g.half=1.7f;g.bottom=9;g.top=12.3f;break;
            case VORTEX:g.half=2;g.top=2.1f;break;
            case TORNADO:g.half=1.8f;break;
            case BLADE:g.half=1.65f;g.bottom=-.5f;g.top=3.3f;break;
            case BREACH:g.half=1.45f;g.top=4.1f;break;
            case DRONE:case MISSILE:g.half=.8f;g.bottom=.48f;g.top=2.1f;break;
            case SPLIT:g.danger=g.x+side*7.4f;g.half=.73f;g.bottom=0;g.top=2.6f;break;
            case RAMP:g.lane=1;break;
            case SECRET:g.lane=-1;break;
            default:break;
        }
    }
    void reset(Mode next,unsigned trackSeed=0){
        static unsigned nonce=unsigned(std::time(nullptr));
        long long record=best;
        *this=Game();
        best=record;mode=next;energy=.45f;speed=next==TITLE?18.f:cruise();
        runSeed=opt.level?unsigned(opt.level)*541u:trackSeed?trackSeed:++nonce;
        hull=maxHull();remaining=500.f/cruise()+3;
        if(next==PLAY&&opt.discipline==BOSS_RUSH){enterArena(0);return;}
        float z=next==TITLE?24.f:high(40,speed*1.5f);
        do{addGate(z);z=course.back().z+(next==TITLE?31.f:spacing());}while(z<190||course.size()<3);
    }
    void maneuver(float dt,float steer,bool jump,bool dive,bool dodge,bool demo){
        const Gate* target=upcoming();
        bool pilot=(demo||powers[PILOT]>0)&&target;
        if(pilot){jump=target->lane>0;dive=target->lane<0;}
        // Carry a centered jet up the ramp even at maximum speed.
        if(target&&target->kind==RAMP&&!dive&&std::fabs(target->x-x)<2.05f&&
           target->z<high(9.f,.225f*speed))jump=true;
        if(dodge&&!rollHeld&&rollCooldown<=0&&!demo){
            roll=.42f;rollCooldown=1.32f;rollDir=steer?(steer<0?-1.f:1.f):x>0?-1.f:1.f;
            burst(V(x,altitude(),0),ice,14);
        }
        rollHeld=dodge;
        float maxV=profile.jet==1?24.f:20.f;
        float intent=pilot?clamp((target->x-x)*9,-maxV,maxV):steer*maxV;
        v=damp(v,intent,profile.jet==1?23.f:18.f,dt);
        if(target&&(target->kind==TORNADO||target->kind==VORTEX)&&target->z<26){
            float dx=target->danger-x;
            float pull=(1-target->z/26)*clamp(1-std::fabs(dx)/9,0,1);
            if(target->kind==TORNADO||lift<1)v+=clamp(dx,-1,1)*95.f*pull*dt;
        }
        x+=v*dt;
        if(std::fabs(x)>9.6f){x=clamp(x,-9.6f,9.6f);v=0;}
        // A tap launches a ballistic hop. Holding W sustains the sky route.
        // S brakes an ascent immediately and keeps the ship below the bridge deck.
        float gravity=zone(dist)==8?27.f:42.f;
        if(dive){
            climb=damp(climb,-19,28,dt);
            lift+=climb*dt;
            if(lift<=-2.2f){lift=-2.2f;climb=0;}
        }else if(jump||(!jumpHeld&&lift<0)){
            if(jump&&!jumpHeld)climb=17;
            climb=damp(climb,jump?15.f:14.f,21,dt);
            lift+=climb*dt;
            float ceiling=jump?3.2f:0;
            if(lift>=ceiling){lift=ceiling;climb=0;}
        }else{
            climb-=gravity*dt;
            lift+=climb*dt;
            if(lift<=0){lift=0;climb=0;}
        }
        jumpHeld=jump&&!dive;
        lean=damp(lean,clamp(-v*.024f,-.51f,.51f),16,dt);
        pitch=damp(pitch,clamp(climb*.012f,-.23f,.21f),15,dt);
    }
    void updateFighter(float dt){
        // Each salvo commits to a lane. Sidestepping, changing height or rolling
        // remains effective even after the fighter has been destroyed.
        for(auto& b:bullets){
            b.position=b.position+b.velocity*low(dt,b.remaining);
            b.remaining-=dt;
            if(b.remaining<=0&&std::fabs(x-b.position.x)<.92f&&
               std::fabs(altitude()-b.position.y)<.8f)crash(rival);
        }
        bullets.erase(std::remove_if(bullets.begin(),bullets.end(),
            [](const FighterBullet& b){return b.remaining<=0;}),bullets.end());
        if(!fighting())return;
        auto& f=rival.fighter;
        f.age+=dt;
        float side=rival.x>0?-1.f:1.f;
        float entry=1-smooth(f.age/.7f);
        // Hold a firing line on entry, then strafe across the course.
        float chase=smooth((f.age-1.55f)/1.25f);
        float center=mix(rival.x,x,chase);
        float lane=center+side*(7*entry+(.55f+1.65f*chase)*std::sin(f.age*2.55f));
        f.position.x=damp(f.position.x,clamp(lane,-8.5f,8.5f),8,dt);
        f.position.y=1.45f+entry*3+.22f*std::sin(f.age*3);
        f.position.z=18+6*entry+1.3f*std::cos(f.age*1.55f);
        f.volley-=dt;
        if(!rival.locked&&f.volley<=Interceptor::warning){
            rival.locked=true;
            f.aim=V(x,altitude(),0);
        }
        if(f.volley>0)return;
        float flight=bulletTime();
        for(int i=-1;i<=1;i++){
            V muzzle=f.position+V(i*1.35f,-.07f,i?-.95f:-2.3f);
            V end=f.aim+V(i*3.1f,0,0);
            bullets.push_back({muzzle,(end-muzzle)*(1.f/flight),flight});
        }
        audio.play(LAUNCH);
        rival.locked=false;
        f.volley=2.45f-.1f*opt.difficulty;
    }
    void animate(Gate& g,float dt){
        if(g.kind==TURRET&&!g.bypassed&&upcoming()==&g){
            // A full-width surface pulse persists after its emitter is destroyed.
            auto& pulse=g.fighter;
            if(!g.disabled&&g.z<=64)g.locked=true;
            if(!g.disabled&&!pulse.fired&&g.z<=Gate::pulseLaunch){
                pulse.fired=true;audio.play(LAUNCH);
            }
            if(pulse.fired&&!pulse.resolved&&g.z<=Gate::pulseImpact){
                pulse.resolved=true;
                if(altitude()>=g.bottom&&altitude()<=g.top)crash(g);
                else announce("PULSE EVADED",award(150*mult()));
            }
        }
        if(g.kind==FIGHTER&&!g.disabled&&!g.bypassed&&!g.fighter.fired&&upcoming()==&g){
            g.fighter.fired=true;
            if(!fighting()){
                rival=g;
                auto& f=rival.fighter;
                f.hull=f.capacity=8+opt.difficulty/2;
                f.position=V(g.x+(g.x>0?-7:7),4.45f,25);
            }
        }
        if(g.kind==BARRIER&&g.destroyed)
            g.opening=low(1,g.opening+dt*high(4.5f,2*speed/high(g.z,.1f)));
        g.phase+=dt*2.25f*(powers[FREEZE]>0?.12f:1.f);
        float side=g.x>0?-1.f:1.f;
        if(g.kind==ELECTRIC&&!g.bypassed)g.disabled=std::sin(g.phase*1.7f)<-.35f;
        if(powers[EMP]>0&&g.z<100&&(g.kind==LASER||g.kind==DRONE||g.kind==ELECTRIC||
                g.kind==MINE||g.kind==MISSILE||g.kind==BLADE))g.disabled=true;
        switch(g.kind){
            case WALL:
                g.gap=mix(2.52f,6.f,smooth(g.z/55));break;
            case WAVE:g.top=2.36f+.5f*std::sin(g.phase);break;
            case BREACH:g.top=3.5f+1.62f*std::sin(g.phase);break;
            case ROCK:g.bottom=9*smooth((g.z-12)/32);g.top=g.bottom+3.3f;break;
            case LASER:
                g.bottom=1.05f+.42f*std::sin(g.phase);g.top=g.bottom+.52f;break;
            case FREIGHT:g.danger=g.x+side*(6+.72f*std::sin(g.phase*.5f));break;
            case TORNADO:case BLADE:g.danger=g.x+side*(5.7f+1.13f*std::sin(g.phase));break;
            case MISSILE:case DRONE:
                if(!g.locked){
                    // Track the jet but never fire through the marked escape lane.
                    float offset=x-g.x;
                    if(std::fabs(offset)<2.9f)offset=2.9f*side;
                    g.danger=clamp(g.x+offset,-9.6f,9.6f);
                    g.locked=g.z<=speed*.51f;
                }
                break;
            default:break;
        }
    }
    // Signed clearance of the jet's core. Resolve impact and near miss from one boundary.
    float clearance(const Gate& g)const{
        if(g.disabled||g.kind==OPEN||g.kind==RAMP||g.kind==SECRET||g.kind==FIGHTER||g.kind==TURRET)return 100;
        if(g.kind==BARRIER)return -1;
        if(g.kind==WALL){
            float horizontal=g.gap-std::fabs(x-g.x)-.45f;
            return high(horizontal,high(-altitude(),altitude()-4.08f)-.25f);
        }
        if(g.kind==BLADE){
            // Test the rotating spokes in the same frame as the rendered rotor.
            float u=x-g.danger,v=altitude()-(g.bottom+g.top)*.5f;
            float margin=std::sqrt(u*u+v*v)-.74f;
            for(int i=0;i<3;++i){
                float a=g.phase*.60f*3.22f+i*TAU/3;
                float sx=std::cos(a)*g.half,sy=std::sin(a)*(g.top-g.bottom)*.5f;
                float k=clamp((u*sx+v*sy)/(sx*sx+sy*sy),0,1);
                float dx=u-k*sx,dy=v-k*sy;
                margin=low(margin,std::sqrt(dx*dx+dy*dy)-.56f);
            }
            return margin;
        }
        float dx=std::fabs(x-g.danger);
        if(g.kind==SPLIT)dx=std::fabs(dx-2.45f);
        float y=altitude();
        return high(dx-g.half-.45f,high(g.bottom-y,y-g.top)-.25f);
    }
    void collect(float dz,float dt,bool demo){
        for(auto& p:pickups){
            p.z-=dz;
            if(p.z<24&&p.z>0&&powers[MAGNET]>0){
                p.x=damp(p.x,x,21,dt);p.y=damp(p.y,altitude(),21,dt);
            }
            if(p.z<=0&&p.live){
                p.live=false;
                if(!demo&&std::fabs(x-p.x)<1.55f&&std::fabs(altitude()-p.y)<1.17f){
                    ++coins;award(20*mult());burst(V(x,altitude(),0),gold,6);
                }
            }
        }
        pickups.erase(std::remove_if(pickups.begin(),pickups.end(),
                    [](const Pickup& p){return !p.live;}),pickups.end());
    }
    // Use simulation time so protection survives arena transitions and freezes on pause.
    bool takeHit(){
        if(protectedNow()||roll>0||powers[GHOST]>0||powers[TURBO]>0||opt.discipline==ZEN)return false;
        protectedUntil=t+2.0;
        if(powers[SHIELD]>0){
            powers[SHIELD]=0;announce("SHIELD SAVED");burst(V(x,altitude(),0),ice,34);
            return false;
        }
        --hull;hit=.85f;audio.play(IMPACT);
        return true;
    }
    void crash(Gate& g){
        if(roll>0||powers[GHOST]>0||powers[TURBO]>0||(g.kind==MINE&&burning)){
            if(g.kind==MINE){g.disabled=true;burst(V(g.danger,1,0),gold,45);}
            announce(g.kind==MINE?"SMASH":"DODGE",award(250));audio.play(PERFECT);
        }else if(takeHit()){
            pursuit=hull<=0?1.f:low(.98f,pursuit+.52f);
            announce("HULL HIT");burst(V(x,altitude(),0),pink,67);
        }
    }
    #include "arena.inl"
    void resolve(Gate& g,bool demo){
        g.live=false;
        float dx=std::fabs(x-g.x),dy=std::fabs(altitude()-g.gy());
        bool risky=g.kind==SPLIT&&std::fabs(x-g.danger)<=1.24f;
        bool stacked=g.kind==SPLIT&&dx<1.85f;
        bool tunnel=stacked&&altitude()<.08f;
        bool sky=stacked&&altitude()>3.4f;
        if(sky||tunnel)dy=std::fabs(altitude()-(sky?4.45f:-.95f));
        float margin=clearance(g);
        bool caught=margin>0&&(risky||dx<=low(2.36f,g.gap))&&dy<=1.22f;
        if(demo){if(caught)burst(V(x,altitude(),0),mint,18);return;}
        if(margin>0&&margin<.78f){
            ++nearMisses;announce("NEAR MISS",award(175*mult()));
        }
        if(!caught){
            chain=0;
            if(margin<=0)crash(g);
            else if(margin>=.78f)announce("MISSED");
            return;
        }
        ++chain;++gates;
        if(chain>maxChain)maxChain=chain;
        bool perfect=(risky||dx<.76f)&&dy<.65f;
        int points=(perfect?150:100)*mult()*(burning?2:1)*(risky?3:sky||g.lane?2:1);
        points=award(points);
        energy=low(1,energy+(perfect?.28f:.185f));
        pursuit=high(0,pursuit-.058f);
        flash=1;
        audio.play(perfect?PERFECT:PICKUP);
        burst(V(x,altitude(),0),perfect?gold:mint,28);
        if(margin>=.78f)announce(risky?"RISK BONUS":sky?"SKY ROUTE":perfect?"PERFECT":"GATE",points);
        if(g.kind==SECRET||tunnel){
            if(!tunnel)coins+=3;
            energy=1;
            // The submerged shortcut bypasses the next obstacle but retains its score gate.
            for(auto& next:course)if(next.live){
                next.disabled=next.bypassed=true;
                break;
            }
            if(opt.discipline==TIME_ATTACK)remaining+=2;
            powers[TURBO]=high(powers[TURBO],2);announce("SECRET SHORTCUT");
        }
        if(g.power>=0){
            static const float duration[]={10,30,5,6,7,15,6,7};
            powers[g.power]=duration[g.power];announce(powerNames[g.power]);
        }
    }
    void effects(float dt,float dz){
        for(auto &s:sparks){
            s.p=s.p+s.speed*dt;
            s.p.z-=dz*.43f;s.speed.y-=8*dt;s.life-=dt;
        }
        for(int j=int(sparks.size())-1;j>=0;j--){
            if(sparks[j].life<=0){sparks[j]=sparks.back();sparks.pop_back();}
        }
        auto airframe=pose();
        for(int k=0;k<2;k++){
            auto& path=trail[k];
            for(auto& pt:path)pt.p.z-=dz;
            while(!path.empty()&&path[0].p.z< -10)path.erase(path.begin());
            V exit=airframe(nozzle(k?1:-1));
            if(path.empty()||path.back().p.z<exit.z-.14f)
                path.push_back({exit,t,boost});
        }
    }
    // A harmless range drone precedes open gates. Other targets are the actual
    // hazards. Arena targets use a separate world coordinate system.
    static V targetPoint(const Gate& g){
        if(g.kind==FIGHTER)return g.fighter.position;
        return g.kind==OPEN?V(g.x,1.25f,g.z-9):V(g.danger,(g.bottom+g.top)*.5f,g.z);
    }
    static bool shootable(const Gate& g){
        return g.live&&!g.disabled&&!g.destroyed&&
               (g.kind==OPEN||g.kind==MINE||g.kind==DRONE||g.kind==MISSILE||g.kind==BARRIER||
                (g.kind==TURRET&&!g.fighter.resolved)||
                (g.kind==FIGHTER&&g.fighter.age>0));
    }
    const Gate* lockOn()const{
        if(fighting()){
            auto gate=upcoming();
            if(gate&&shootable(*gate)&&(gate->kind==TURRET||
               (gate->kind==BARRIER&&gate->z>3&&gate->z<115)))return gate;
            return &rival;
        }
        for(const Gate& g:course)if(shootable(g)){
            V p=targetPoint(g);
            if(g.kind==TURRET&&upcoming()==&g)return &g;
            if(g.kind==BARRIER){
                if(&g==upcoming()&&p.z>3&&p.z<115)return &g;
                break;
            }
            if(p.z>3&&p.z<85&&std::fabs(p.x-x)<3+.35f*p.z)return &g;
        }
        return nullptr;
    }
    bool linedUp(V p)const{
        return std::fabs(p.x-x)<1.18f&&std::fabs(p.y-altitude())<1.05f;
    }
    void weapons(float dt,float dz,bool fire,bool missile){
        gunCooldown=high(0,gunCooldown-dt);
        missileCooldown=high(0,missileCooldown-dt);
        hitMarker=high(0,hitMarker-dt);
        auto lock=aimAssist()?lockOn():nullptr;
        if(lock&&(lock->kind==BARRIER||lock->kind==FIGHTER||lock->kind==TURRET)&&powers[PILOT]>0&&linedUp(targetPoint(*lock)))fire=true;
        if(fire&&gunCooldown<=0){
            gunCooldown=.1f;
            auto frame=pose();
            V aim=lock&&linedUp(targetPoint(*lock))?targetPoint(*lock):V(x,altitude(),32);
            for(int side:{-1,1}){
                V muzzle=frame(V(side*.82f,.1f,.95f));
                float closing=lock&&lock->kind==FIGHTER?155.f:155.f+speed;
                V velocity=(aim-muzzle)*(closing/high(1.f,aim.z-muzzle.z));
                velocity.z=155.f;
                shots.push_back({muzzle,velocity,false,0});
            }
            if(hitMarker<=0)audio.play(CANNON);
        }
        if(missile&&missileCooldown<=0&&(lock||!aimAssist())){
            missileCooldown=reload;
            shots.push_back({V(x,altitude()-.68f,.92f),V(0,0,98),true,lock?lock->id:0u});
            audio.play(LAUNCH);
        }
        // Targets are still at their pre-step depth. Intersect their swept plane
        // so even a full-boost pass cannot skip a hit between ticks.
        if(shots.empty())return;
        // Visit the fighter at its actual depth so a closer obstacle can block it.
        std::vector<Gate*> targets;
        targets.reserve(course.size()+1);
        for(auto& g:course)if(shootable(g))targets.push_back(&g);
        if(fighting()){
            auto pos=std::find_if(targets.begin(),targets.end(),[&](const Gate* g){
                return targetPoint(*g).z>rival.fighter.position.z;
            });
            targets.insert(pos,&rival);
        }
        for(auto& shot:shots){
            V start=shot.p;
            // Clear the fuselage before turning toward either side.
            if(shot.missile&&aimAssist()&&start.z>=3.3f){
                for(auto candidate:targets)if(candidate->id==shot.target&&shootable(*candidate)){
                    auto& g=*candidate;
                    V delta=targetPoint(g)-start;
                    float rate=(shot.velocity.z+(g.kind==FIGHTER?0:speed))/high(1,delta.z);
                    shot.velocity.x=clamp(delta.x*rate,-105,105);
                    shot.velocity.y=clamp(delta.y*rate,-105,105);
                    break;
                }
            }
            shot.p=start+shot.velocity*dt;
            for(auto candidate:targets)if(shootable(*candidate)){
                auto& g=*candidate;
                V p=targetPoint(g);
                float approach=g.kind==FIGHTER?0:dz;
                if(p.z<start.z||p.z>shot.p.z+approach)continue;
                float f=(p.z-start.z)/(shot.p.z-start.z+approach);
                V diff=lerp(start,shot.p,f)-p;
                if(g.kind==BARRIER&&(&g!=upcoming()||diff.x*diff.x+diff.y*diff.y>1.21f)){
                    shot.p.z=120;
                    break;
                }
                if(diff.x*diff.x+diff.y*diff.y>1.21f)continue;
                if(g.kind==FIGHTER||g.kind==TURRET){
                    g.fighter.hull=std::max(0,g.fighter.hull-(shot.missile?5:1));
                    if(g.fighter.hull>0){
                        shot.p.z=120;hitMarker=.09f;
                        burst(p,gold,8);
                        break;
                    }
                }
                g.destroyed=true;
                if(g.kind!=OPEN)g.disabled=true;
                shot.p.z=120;
                hitMarker=.24f;
                burst(p,gold,32);burst(p,pink,16);
                if(g.kind==FIGHTER||g.kind==TURRET){
                    burst(p,gold,56);
                    announce(g.kind==TURRET?"TURRET DOWN":"FIGHTER DOWN",award(500*mult()));
                }else if(g.kind==BARRIER)announce("BARRIER DOWN",award(200*mult()));
                else announce(g.kind==MINE?"MINE DOWN":g.kind==MISSILE?"INTERCEPT":"DRONE DOWN",award(200*mult()));
                audio.play(IMPACT);
                break;
            }
        }
        shots.erase(std::remove_if(shots.begin(),shots.end(),[](const Shot& s){return s.p.z>=110;}),shots.end());
    }
    void tick(float dt,float steer,bool burn,bool jump=false,bool dive=false,bool dodge=false,
              bool fire=false,bool missile=false){
        if(mode!=TITLE&&mode!=PLAY)return;
        bool demo=mode==TITLE;
        if(demo&&t>180)reset(TITLE);
        t+=dt;
        for(auto& timer:powers)timer=high(0,timer-dt);
        hit=high(0,hit-dt);flash=high(0,flash-dt*2.5f);notice=high(0,notice-dt);
        roll=high(0,roll-dt);rollCooldown=high(0,rollCooldown-dt);
        if(inBoss()){arenaTick(dt,steer,burn,jump,dive,dodge,fire,missile);return;}
        bool turbo=powers[TURBO]>0;
        bool active=!demo&&(turbo||(burn&&energy>0));
        if(active&&!burning)audio.play(BOOST);
        burning=active;
        if(active&&!turbo)energy=high(0,energy-dt*(.36f-.035f*profile.upgrade));
        boost=damp(boost,active?1.f:0.f,10,dt);
        speed=demo?18.f:cruise()*(1+boost*(profile.jet==3?.55f:.45f));
        float dz=speed*dt;
        dist+=dz;
        maneuver(dt,steer,jump,dive,dodge,demo);
        effects(dt,dz);
        if(!demo){
            updateFighter(dt);
            weapons(dt,dz,fire,missile);
        }
        collect(dz,dt,demo);
        for(auto& g:course){
            g.z-=dz;
            if(!g.live)continue;
            animate(g,dt);
            if(g.z<=0)resolve(g,demo);
        }
        while(!course.empty()&&course.front().z< -13)course.erase(course.begin());
        while(course.back().z<155)addGate(course.back().z+(demo?31.f:spacing()));
        if(demo)return;
        if(opt.discipline==TIME_ATTACK){
            remaining-=dt;
            if(dist>=nextCheckpoint){
                nextCheckpoint+=500;
                remaining+=455.f/cruise();
                announce("CHECKPOINT");
            }
        }
        bool lost=hull<=0||(opt.discipline==TIME_ATTACK&&remaining<=0);
        if(lost){finishRun(false);return;}
        if(opt.level&&progress()>=goal())enterArena(opt.level-1);
        else if(!opt.level&&dist>=nextArena){
            int kind=(nextArena/5000-1)%3;
            nextArena+=5000;
            enterArena(kind);
        }
    }
} game;
