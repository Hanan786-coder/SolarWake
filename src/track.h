enum Discipline {ENDLESS,CAMPAIGN,TIME_ATTACK,SURVIVAL,BOSS_RUSH,ZEN};
enum Hazard {OPEN,LASER,WAVE,VORTEX,FREIGHT,MINE,BRIDGE,ELECTRIC,ROCK,DRONE,
             TORNADO,BLADE,SPLIT,BREACH,WALL,MISSILE,RAMP,SECRET,BARRIER,FIGHTER,TURRET};
enum Power {MAGNET,SHIELD,TURBO,FREEZE,GHOST,DOUBLE_SCORE,PILOT,EMP,POWER_COUNT};
struct Pickup {float x,y,z;bool live=true;};
struct FighterBullet {
    V position,velocity;
    float remaining;
};
struct Interceptor {
    int hull=4,capacity=4;
    V position,aim;
    float age=0,volley=.86f;
    bool fired=false,resolved=false;
    static constexpr float warning=.46f;
};
struct Gate {
    static constexpr float pulseLaunch=36.f,pulseImpact=21.f;
    float z=0,x=0; // relative depth, current safe gate center
    Hazard kind=OPEN;
    bool live=true;
    float danger=0; // obstacle x
    float phase=0;  // animation
    float gap=2.36f;
    int power=-1;
    int lane=0; // -1 dive, 0 surface, 1 jump
    unsigned id=0;
    float half=0,bottom=0,top=0; // obstacle bounds, half width around danger
    bool disabled=false,locked=false,bypassed=false,destroyed=false;
    float opening=0;
    Interceptor fighter;
    float gy()const{return lane<0?-.95f:lane>0?4.45f:1.25f;}
};
