#include <cassert>

void testRoutes(){
    using namespace wake;
    const auto originalOptions=opt;
    const auto originalProfile=profile;
    opt.volume=0;
    opt.pace=125;
    profile.jet=3;
    constexpr float dt=1.f/120.f;
    // Fly every gate under maximum boost. Use real A/D, W and S commands,
    // then the same seeds with autopilot. Disable pickups that might mask collisions.
    bool covered[48]={};
    auto fly=[&](Game& run,bool pilot){
        auto target=run.upcoming();
        assert(target);
        unsigned id=target->id;
        float delta=target->x-run.x-run.v/18.f;
        int steer=(delta>.15f)-(delta<-.15f);
        for(float& timer:run.powers)timer=0;
        if(pilot)run.powers[PILOT]=1;
        run.energy=1;
        bool fire=!pilot&&(target->kind==BARRIER||target->kind==FIGHTER)&&!target->disabled;
        run.tick(dt,pilot?0:steer,true,!pilot&&target->lane>0,!pilot&&target->lane<0,false,fire);
        assert(run.hull==run.maxHull());
        assert(run.gates==int(id)+(run.upcoming()->id!=id));
    };
    opt.discipline=ENDLESS;opt.level=0;
    for(int difficulty=0;difficulty<6;++difficulty){
        opt.difficulty=difficulty;
        for(bool pilot:{false,true}){
            Game run;
            run.reset(PLAY,149u+difficulty*1027u);
            while(run.dist<12100&&run.mode==PLAY){
                covered[run.currentSection]=true;
                fly(run,pilot);
            }
            assert(run.mode==PLAY&&run.bosses==2&&run.tier()==5);
        }
    }
    for(bool seen:covered)assert(seen);
    for(int stage=1;stage<=4;++stage){
        opt.discipline=stage==4?BOSS_RUSH:CAMPAIGN;
        opt.level=stage==4?0:stage;
        Game run;
        run.reset(PLAY,120u);
        while(run.mode==PLAY&&run.t<100)fly(run,false);
        assert(run.cleared&&run.progress()>=run.goal());
        if(stage>=3)assert(run.bosses==(stage==3?1:3));
    }
    opt=originalOptions;profile=originalProfile;
}
