// Standalone simulation checks plus optional hidden-window GPU smoke test.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <filesystem>
#include <string>
#define main solarWakeEntry
#include "../src/main.cpp"
#undef main
using namespace wake;
#include "routes.inl"

void testLog(){
    namespace fs=std::filesystem;
    auto root=fs::temp_directory_path()/("SolarWake-check-"+std::to_string(std::time(nullptr)));
    assert(fs::create_directory(root));
    std::string app=(root/"check.exe").string();
    auto path=app.c_str();
    opt=Options();profile=Profile();
    profile.load(path);opt.load(path);scores.load(path);
    auto f=opt.storage.openFile("wb");
    assert(f);std::fprintf(f,"SW1 2 2 0 100 100 1\n");std::fclose(f);
    opt.load(path);
    assert(opt.level==2&&opt.discipline==CAMPAIGN&&opt.fullscreen);
    opt.discipline=ENDLESS;opt.level=0;opt.difficulty=5;opt.save();
    opt=Options();opt.load(path);assert(opt.difficulty==5&&opt.volume==0);
    startRun(PLAY);
    game.gates=25;game.coins=100;game.dist=4100;game.nearMisses=8;
    game.award(300);flight.update();
    assert(profile.mission==1&&profile.earned==100&&profile.meters==4100);
    int balance=profile.bank;
    flight.update();flight.flush();
    assert(profile.bank==balance&&profile.earned==100);
    assert(profile.equip(0,1)&&profile.bank==balance-100);
    assert(profile.equip(0,1)&&profile.bank==balance-100);
    assert(!profile.equip(0,3));
    Profile reload;reload.load(path);
    assert(reload.jet==1&&reload.bank==balance-100&&reload.records[0]==game.score);
    assert(scores.load(path)==game.score);
    startRun(TITLE);
    for(int i=0;i<8;i++){
        assert(selection()==i);
        change(nullptr,COURSE,1);
    }
    assert(selection()==0);
    opt.discipline=CAMPAIGN;opt.level=1;
    startRun(PLAY);
    game.gates=12;
    game.tick(1.f/120,0,false);flight.update();
    assert(game.inBoss()&&!profile.clears);
    int earned=profile.earned;
    game.bossHP=1;
    for(int i=0;i<400&&game.mode==PLAY;i++){
        game.tick(1.f/120,0,false,false,false,false,true);
        flight.update();
    }
    assert(game.mode==RESULT&&game.cleared&&game.bosses==1);
    flight.update();flight.flush();reload.load(path);
    assert(reload.clears==1&&reload.earned==earned+10);
    for(auto name:{"SolarWake-settings.txt","SolarWake-best.txt","SolarWake-pilot.txt"})
        fs::remove(root/name);
    fs::remove(root);
    opt=Options();profile=Profile();flight=FlightLog();scores=ScoreFile();game=Game();
    opt.volume=0;
}
void testControls(){
    opt=Options();opt.volume=0;
    Game fine,full;
    fine.reset(PLAY,47);full.reset(PLAY,47);
    for(int i=0;i<20;i++){
        fine.tick(1.f/120,.25f,false);
        full.tick(1.f/120,1,false);
    }
    assert(fine.x>0&&std::fabs(fine.x*4-full.x)<.001f);
    fine.tick(1.f/120,-.25f,false,false,false,true);
    assert(fine.rollDir==-1);
    game.reset(PLAY);
    for(int i=0;i<40;i++)game.tick(1.f/120,1,true,true);
    assert(game.lift>3&&game.x>2&&game.boost>.5f);
    for(int i=0;i<55;i++)game.tick(1.f/120,0,false,false,true);
    assert(game.lift<-2);
    game.tick(1.f/120,0,false,false,false,true);
    assert(game.roll>0&&game.rollCooldown>game.roll);
    game.mode=PAUSED;double t=game.t;game.tick(.1f,0,false);assert(t==game.t);
    for(int i=0;i<POWER_COUNT;++i){
        game.reset(PLAY);Gate g;g.power=i;
        game.resolve(g,false);assert(game.powers[i]>0);
    }
    game.reset(PLAY);Gate mine;mine.kind=MINE;
    game.powers[SHIELD]=10;game.crash(mine);
    assert(!game.powers[SHIELD]&&game.hull==game.maxHull());
    game.crash(mine);assert(game.hull==game.maxHull()&&game.protectedNow());
    game.t+=2;
    game.crash(mine);assert(game.hull==game.maxHull()-1&&game.pursuit>0);
    opt.discipline=TIME_ATTACK;game.reset(PLAY);
    game.remaining=.001f;game.tick(.01f,0,false);
    assert(game.mode==RESULT&&!game.cleared);
    opt.discipline=SURVIVAL;game.reset(PLAY);assert(game.hull==1);
    opt.discipline=ZEN;game.reset(PLAY);game.crash(mine);assert(game.hull==game.maxHull());
}

void testShip(){
    Game run;run.reset(PLAY,47);
    auto checkAxes=[&](){
        V origin=run.ship(V());
        V axes[]={run.ship(V(1,0,0))-origin,run.ship(V(0,1,0))-origin,run.ship(V(0,0,1))-origin};
        for(int i=0;i<3;i++){
            assert(std::fabs(dot(axes[i],axes[i])-1)<1e-5f);
            for(int j=0;j<i;j++)assert(std::fabs(dot(axes[i],axes[j]))<1e-5f);
        }
    };
    for(int i=0;i<12;i++)run.tick(1.f/120,1,false,true);
    assert(run.bank()<0&&run.ship(V(1,0,0)).y<run.ship(V()).y);
    assert(run.ship(V(0,0,1)).y>run.ship(V()).y);
    checkAxes();
    for(int i=0;i<16;i++)run.tick(1.f/120,1,false,true,false,i==0);
    assert(run.roll>0);
    checkAxes();
}

void setupMine(Game& run,float x,float z){
    run.reset(PLAY,47);
    auto& g=run.course.front();
    g.kind=MINE;g.x=4;Game::configure(g);
    g.danger=x;g.z=z;
    run.course[1].disabled=true;
}
void testDamageAndAim(){
    constexpr float dt=1.f/120;
    opt=Options();opt.volume=0;opt.discipline=BOSS_RUSH;
    Game run;
    for(int type=0;type<3;++type){
        run.reset(PLAY);run.enterArena(type);
        auto& a=run.arena;
        a.player=V(0,10,-8);
        run.tick(dt,0,false);
        assert(run.hull==run.maxHull()-1&&run.protectedNow());
        run.mode=PAUSED;run.tick(3,0,false);run.mode=PLAY;
        assert(run.protectedNow());
        a.player=V(0,10,-58);
        bool seen=false,hidden=false;
        for(int i=1;i<240;i++){
            run.tick(dt,0,false);
            seen|=!run.blinkOff();hidden|=run.blinkOff();
            run.arenaDamage();
            assert(run.hull==run.maxHull()-1);
        }
        run.tick(dt,0,false);
        assert(seen&&hidden&&!run.protectedNow()&&!run.blinkOff());
        run.arenaDamage();assert(run.hull==run.maxHull()-2);
        run.reset(PLAY);run.enterArena(type);
        run.arena.player=V(0,21,-8);run.tick(dt,0,false);
        assert(run.hull==run.maxHull());
        run.arena.player=V(0,10,-8);run.tick(dt,0,false,false,false,true);
        assert(run.hull==run.maxHull());
    }
    opt.discipline=ENDLESS;
    run.reset(PLAY,47);Gate hazard;hazard.kind=WALL;
    run.crash(hazard);run.t+=1.99;run.crash(hazard);
    assert(run.hull==run.maxHull()-1);
    run.enterArena(0);run.arenaDamage();
    assert(run.hull==run.maxHull()-1);
    for(int mode:{ENDLESS,CAMPAIGN,TIME_ATTACK,SURVIVAL,ZEN,BOSS_RUSH}){
        opt.discipline=mode;
        opt.level=mode==CAMPAIGN?1:0;
        for(int level=0;level<6;++level){
            opt.difficulty=level;
            run.reset(PLAY,47);
            if(mode==BOSS_RUSH){
                run.arena.boss.x=6;
                run.arenaFire(dt,true,true);
                for(int i=0;i<10;i++)run.arenaFire(dt,false,false);
                assert(run.arena.bolts.size()==3);
                for(const auto& b:run.arena.bolts)assert(b.velocity.x==0&&b.velocity.y==0);
                continue;
            }
            auto& gate=run.course.front();
            gate.kind=BARRIER;gate.x=.9f;gate.z=36;Game::configure(gate);
            run.powers[PILOT]=3;
            run.weapons(dt,0,false,false);
            assert(run.shots.empty());
            run.weapons(dt,0,true,true);
            assert(run.shots.size()==3);
            // The cannons converge symmetrically even when the target is off-center.
            assert(std::fabs(run.shots[0].velocity.x+run.shots[1].velocity.x)<.001f);
            for(int i=0;i<10;i++)run.weapons(dt,0,false,false);
            assert(run.shots.back().missile&&run.shots.back().velocity.x==0);
        }
    }
    opt.discipline=ENDLESS;
    for(int level=0;level<6;++level){
        opt.difficulty=level;
        setupMine(run,6,36);
        run.weapons(dt,0,false,true);
        for(int i=0;i<10;i++)run.weapons(dt,0,false,false);
        assert(run.shots.size()==1);
        assert(run.shots.front().velocity.x==0&&run.shots.front().velocity.y==0);
        run.enterArena(0);run.arena.boss.x=6;
        run.arenaFire(dt,true,true);
        assert(run.arena.bolts.size()==3);
        for(int i=0;i<10;i++)run.arenaFire(dt,false,false);
        for(const auto& b:run.arena.bolts)assert(b.velocity.x==0&&b.velocity.y==0);
        run.enterArena(0);
        for(int i=0;i<90;i++)run.arenaFire(dt,false,i==0);
        assert(run.bossHP==run.arena.maxHP-8);
        run.enterArena(0);run.powers[PILOT]=3;
        for(int i=0;i<60;i++)run.tick(dt,0,false);
        assert(run.arena.heading==0&&run.arena.bolts.empty());
    }
    opt=Options();opt.volume=0;
}

void testWeapons(){
    opt=Options();opt.volume=0;
    Game run;
    auto fire=[&](int ticks,bool missile=false){
        for(int i=0;i<ticks;i++)run.tick(1.f/120,0,false,false,false,false,!missile,missile);
    };
    setupMine(run,0,24);
    fire(24);
    auto points=run.score;
    fire(18);
    const auto& target=run.course.front();
    assert(target.destroyed&&target.disabled&&target.live);
    assert(points>0&&run.score==points&&run.gates==0);

    setupMine(run,6,24);
    fire(42);
    assert(!run.course.front().destroyed&&run.score==0);
    assert(!run.shots.empty());
    auto frozen=run.shots;
    run.mode=PAUSED;fire(120);
    assert(run.shots.size()==frozen.size());
    for(size_t i=0;i<frozen.size();i++){
        V delta=run.shots[i].p-frozen[i].p;
        assert(dot(delta,delta)==0);
    }

    for(float side:{-6.f,6.f}){
        setupMine(run,side,36);
        assert(run.shots.empty());
        fire(1,true);
        assert(run.shots.size()==1&&run.shots[0].missile);
        assert(run.shots[0].p.x==run.x&&run.shots[0].p.y<run.altitude()-.5f);
        fire(71,true);
        assert(!run.course.front().destroyed&&run.missileCooldown>0);
    }

    // The opening drone is optional and destroying it leaves the gate intact.
    run.reset(PLAY,47);
    assert(run.course.front().kind==OPEN);
    fire(32);
    assert(run.course.front().destroyed&&!run.course.front().disabled&&run.score==200);
    for(int i=0;i<170;i++)run.tick(1.f/120,0,false);
    assert(run.gates==1&&run.hull==run.maxHull());
    for(Hazard kind:{MISSILE,DRONE}){
        setupMine(run,0,24);
        auto& g=run.course.front();
        g.kind=kind;g.locked=true;
        fire(30);
        assert(g.destroyed&&run.clearance(g)>0);
    }
    opt.discipline=BOSS_RUSH;
    run.reset(PLAY,47);
    fire(42);
    assert(run.inBoss()&&run.bossHP<run.arena.maxHP&&run.course.empty());
}

void testBarrier(){
    opt=Options();opt.volume=0;opt.discipline=CAMPAIGN;opt.level=1;
    Game run;run.reset(PLAY,47);
    assert(run.course[2].kind==BARRIER);
    assert(run.course[2].z-run.course[1].z>=run.cruise()*1.55f*1.44f);
    for(int choice=0;choice<3;++choice){
        run.reset(PLAY,47);
        auto& door=run.course.front();
        door.kind=BARRIER;door.x=0;Game::configure(door);
        assert(run.clearance(door)<0);
        run.lift=3.2f;assert(run.clearance(door)<0);
        run.lift=-2.2f;assert(run.clearance(door)<0);
        run.lift=0;
        for(int i=0;i<200;i++)
            run.tick(1.f/120,0,false,false,false,false,choice==1&&i==0,choice==2&&i==0);
        assert(run.gates==(choice?1:0));
        assert(run.hull==run.maxHull()-(choice?0:1));
        assert(run.course.front().destroyed==(choice!=0));
    }
}

void setupFighter(Game& run){
    run.reset(PLAY,47);
    auto& g=run.course.front();
    g.kind=FIGHTER;g.x=0;g.z=90;
    for(size_t i=1;i<run.course.size();i++)run.course[i].z+=160;
    run.pickups.clear();
}
void testFighter(){
    opt=Options();opt.volume=0;
    Game run;run.reset(PLAY,47);
    assert(run.course.size()>3&&run.course[3].kind==FIGHTER);
    constexpr float dt=1.f/120;
    setupFighter(run);
    for(int i=0;i<130;i++)run.tick(dt,0,false);
    assert(run.fighting()&&run.bullets.size()==3&&run.rival.fighter.hull==8);
    float time=run.incoming();
    run.mode=PAUSED;run.tick(1,0,false);run.mode=PLAY;
    assert(run.incoming()==time);
    for(int i=0;i<130;i++)run.tick(dt,0,false);
    assert(run.hull==run.maxHull()-1&&run.bullets.empty());
    for(int i=0;i<320;i++)run.tick(dt,0,false);
    assert(run.course.front().id!=run.rival.id&&run.hudTarget()==&run.rival);
    assert(run.hull==run.maxHull()-2);
    for(int i=0;i<300&&run.fighting();i++)run.tick(dt,0,false,false,false,false,true,true);
    assert(run.rival.destroyed&&run.rival.fighter.hull==0);
    for(bool roll:{false,true}){
        setupFighter(run);
        for(int i=0;i<310;i++){
            bool dodge=roll&&run.incoming()>0&&run.incoming()<.25f;
            run.tick(dt,0,false,false,false,dodge,i>110,i==111);
            if(i==155)assert(run.rival.destroyed&&run.bullets.size()==3);
        }
        assert(run.score==(roll?750:500)&&run.hull==run.maxHull()-(roll?0:1));
    }
    // Moving one lane into a side round is unsafe, but the gaps and sky are clear.
    for(float offset:{-3.1f,-1.55f,1.55f,3.1f}){
        setupFighter(run);
        for(int i=0;i<120;i++)run.tick(dt,0,false);
        run.x=offset;
        for(int i=0;i<100;i++)run.tick(dt,0,false);
        assert(run.hull==run.maxHull()-(std::fabs(offset)>2));
    }
    setupFighter(run);
    for(int i=0;i<220;i++)run.tick(dt,0,false,i>120);
    assert(run.hull==run.maxHull());
    setupFighter(run);
    for(int i=0;i<145;i++)run.tick(dt,0,false,false,false,false,false,i==100);
    assert(run.fighting()&&run.rival.fighter.hull==3);
    run.enterArena(0);run.tick(dt,0,false);
    run.leaveArena(true);
    assert(run.fighting()&&run.rival.fighter.hull==3);
    run.reset(PLAY,47);
    assert(!run.fighting()&&run.bullets.empty());
}

void setupTurret(Game& run){
    run.reset(PLAY,47);
    auto& g=run.course.front();
    g.kind=TURRET;g.x=0;g.z=80;Game::configure(g);
    for(size_t i=1;i<run.course.size();i++)run.course[i].z+=160;
    run.pickups.clear();
}
void testTurrets(){
    opt=Options();opt.volume=0;opt.discipline=CAMPAIGN;opt.level=1;
    Game run;run.reset(PLAY,47);
    while(run.course.size()<8)run.addGate(run.course.back().z+run.spacing());
    assert(run.course[7].kind==TURRET);
    for(int tactic=0;tactic<6;++tactic){
        setupTurret(run);
        for(int i=0;i<330;++i){
            const auto& g=run.course.front();
            bool launch=tactic==4||(tactic==5&&g.fighter.fired);
            run.tick(1.f/120,0,false,tactic==1&&g.locked,tactic==2&&g.locked,false,
                     tactic==3&&!g.destroyed,launch&&!g.destroyed);
        }
        const auto& g=run.course.front();
        assert(g.destroyed==(tactic>=3));
        assert(g.fighter.resolved==(tactic<3||tactic==5));
        assert(run.hull==run.maxHull()-(tactic==0||tactic==5));
        assert(run.score==(tactic>=3?500:tactic?150:0));
    }
}

void testArenas(){
    constexpr float dt=1.f/120;
    Game run;
    for(int level=1;level<=3;level++){
        opt=Options();opt.volume=0;opt.discipline=CAMPAIGN;opt.level=level;
        run.reset(PLAY);
        if(level==2)run.coins=20;else run.gates=run.goal();
        run.tick(dt,0,false);
        assert(run.inBoss()&&run.arena.kind==level-1&&!run.cleared);
        double dist=run.dist;
        run.mode=PAUSED;run.tick(dt,1,true,true);
        assert(run.arena.time==0&&run.dist==dist);
        run.mode=PLAY;
        for(int j=0;j<365;j++)run.tick(dt,1,false,true);
        assert(run.arena.heading>TAU&&run.arena.player.y>20&&run.dist==dist);
        if(level==3)assert(run.arena.shielded()&&!run.arena.exposed);
        run.hull=1;run.arenaDamage();run.tick(dt,0,false);
        assert(run.mode==RESULT&&!run.cleared&&!run.bosses);
        run.reset(PLAY);
        assert(!run.inBoss()&&run.gates==0&&run.coins==0);
    }
    for(int mode:{TIME_ATTACK,ZEN,SURVIVAL}){
        opt.level=0;opt.discipline=mode;
        run.reset(PLAY,47);run.dist=4999.99;run.nextCheckpoint=5000;
        run.tick(dt,0,false);
        assert(run.inBoss()&&run.arena.kind==0);
        float clock=run.remaining;double dist=run.dist;
        auto depth=run.course.front().z;
        for(int j=0;j<90;j++)run.tick(dt,0,false);
        assert(run.remaining==clock&&run.dist==dist&&run.course.front().z==depth);
        if(mode==SURVIVAL){
            for(int j=0;j<900&&run.mode==PLAY;j++)run.tick(dt,0,false);
            assert(run.mode==RESULT&&!run.hull);
            continue;
        }
        if(mode==ZEN){
            for(int j=0;j<80&&run.inBoss();j++)run.tick(dt,0,true,false,false,true);
            assert(!run.bosses&&!run.coins&&!run.score);
        }else{
            run.bossHP=1;
            for(int j=0;j<400&&run.inBoss();j++){
                float yaw=run.arena.yawError();
                run.tick(dt,(yaw>.02f)-(yaw<-.02f),false,false,false,false,true,true);
            }
            assert(run.bosses==1&&run.coins==10&&run.score==2000);
        }
        assert(!run.inBoss()&&run.remaining==clock&&run.dist==dist);
        assert(run.upcoming()->z>=run.speed*1.6f&&run.nextArena==10000);
    }
    opt=Options();opt.volume=0;
}

void testHazards(){
    opt=Options();opt.volume=0;
    Game run;run.reset(PLAY,12);
    for(int kind=LASER;kind<=SECRET;kind++){
        Gate g;g.kind=Hazard(kind);
        Game::configure(g);run.animate(g,.01f);
        run.x=g.x;run.lift=g.gy()-1.25f;
        assert(run.clearance(g)>0);
        if(g.kind==SECRET||g.kind==RAMP)continue;
        g.disabled=false;
        run.lift=0;run.x=g.danger;
        if(g.kind==WALL)run.x=g.x+5;
        else if(g.kind==SPLIT)run.x+=2.45f;
        else if(g.kind==LASER)run.lift=g.bottom-1.f;
        assert(run.clearance(g)<=0);
    }
    run.reset(PLAY,12);auto& gate=run.course.front();
    gate.kind=SPLIT;Game::configure(gate);run.lift=-2.2f;
    run.resolve(gate,false);
    assert(run.course[1].bypassed&&run.powers[TURBO]>0);
    run.reset(PLAY,12);run.powers[DOUBLE_SCORE]=10;
    assert(run.award(100)==200&&run.score==200);
    run.powers[EMP]=1;Gate m;m.kind=MISSILE;run.animate(m,.01f);assert(m.disabled);
    run.powers[FREEZE]=1;Gate a;run.animate(a,.1f);assert(a.phase<.03f);
    run.reset(PLAY,12);run.powers[MAGNET]=5;run.pickups={{7,1,12}};
    for(int i=0;i<60;i++)run.collect(.21f,1.f/120,false);
    assert(run.coins==1);
    opt.discipline=TIME_ATTACK;run.reset(PLAY,12);run.dist=499.95;
    float before=run.remaining;run.tick(.01f,0,false);
    assert(run.nextCheckpoint==1000&&run.remaining>before);
}
void renderCheck(bool capture){
    glfwSetErrorCallback(error);assert(glfwInit());
    glfwWindowHint(GLFW_VISIBLE,0);glfwWindowHint(GLFW_SAMPLES,4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    constexpr int w=1920,h=1080;
    auto window=glfwCreateWindow(w,h,"Solar Wake check",nullptr,nullptr);assert(window);
    glfwMakeContextCurrent(window);glfwSwapInterval(0);
    assert(gladLoadGLLoader((GLADloadproc)glfwGetProcAddress));
    std::cout<<glGetString(GL_RENDERER)<<std::endl;
    Renderer r;assert(r.init());
    auto frame=[&](int shot=-1){
        assert(r.frame(w,h));assert(glGetError()==GL_NO_ERROR);
        if(!capture||shot<0)return;
        std::vector<unsigned char> pixels(w*h*4);
        glReadPixels(0,0,w,h,GL_BGRA,GL_UNSIGNED_BYTE,pixels.data());
        auto f=std::fopen(("frame"+std::to_string(shot)+".bgra").c_str(),"wb");
        assert(f);std::fwrite(pixels.data(),1,pixels.size(),f);std::fclose(f);
    };
    opt=Options();opt.volume=0;profile.refresh();game.reset(TITLE);
    for(int p=0;p<=LOGBOOK;++p){page(Page(p));frame(10+p);}
    page();
    const auto originalProfile=profile;
    for(int model=0;model<4;model++){
        profile.jet=model;
        game.reset(PLAY,47);
        for(int j=0;j<36;j++)game.tick(1.f/120,model==1&&j>=28,model==1);
        frame(40+model);
        for(auto batch:{&world,&fx})for(const auto& v:batch->v){
            assert(std::isfinite(v.p.x+v.p.y+v.p.z));
            assert(std::isfinite(v.col.x+v.col.y+v.col.z+v.alpha));
        }
    }
    profile=originalProfile;
    setupMine(game,0,32);
    for(int i=0;i<9;i++)game.tick(1.f/120,0,false,false,false,false,true,false);
    frame(44);
    setupMine(game,-7,36);
    for(int i=0;i<5;i++)game.tick(1.f/120,0,false,false,false,false,false,true);
    assert(game.shots.size()==1);
    frame(45);
    game.reset(PLAY,47);
    auto& door=game.course.front();
    door.kind=BARRIER;door.x=0;door.z=22;Game::configure(door);
    frame(46);
    for(int i=0;i<24;i++)game.tick(1.f/120,0,false,false,false,false,true);
    assert(game.course.front().destroyed);
    frame(47);
    setupFighter(game);
    for(int i=1;i<=310;i++){
        game.tick(1.f/120,0,false);
        if(i==85)frame(48);
        if(i==163)frame(49);
        if(i==310)frame(50);
    }
    for(int i=0;i<9;i++){
        game.reset(PLAY);
        game.dist=i==0?0:i==1?530:i*1000-890;
        game.nextArena=10000;
        assert(game.zone(game.dist)==i);
        for(int j=0;j<8;j++)frame();
        glFinish();double t=glfwGetTime();
        for(int j=0;j<40;j++){
            game.tick(1.f/120,0,false);frame();
            if(j%5==4)glFinish();
        }
        std::cout<<zoneNames[i]<<" "<<(glfwGetTime()-t)*25<<" ms "<<world.v.size()<<" vertices\n";
        frame(i);
    }
    setupTurret(game);
    for(int i=1;i<=250;i++){
        game.tick(1.f/120,0,false);
        if(i==145)frame(51);
        if(i==250)frame(52);
    }
    opt.discipline=BOSS_RUSH;
    for(int kind=0;kind<3;kind++){
        game.reset(PLAY);game.enterArena(kind);
        for(int i=0;i<175;i++)game.tick(1.f/120,0,false);
        frame(60+kind);
        game.arena.phase=game.arena.period-.4f;
        for(int i=0;i<75;i++)game.tick(1.f/120,0,false);
        frame(63+kind);
        touchControls=true;frame(66+kind);touchControls=false;
        game.arena.dying=.53f;frame(69+kind);
    }
    opt.discipline=ENDLESS;
    for(int i=1;i<=SECRET;i++){
        game.reset(PLAY,47);
        auto& g=game.course.front();
        g.kind=Hazard(i);g.z=12;
        Game::configure(g);
        game.pickups.clear();
        if(i==SPLIT)for(int j=0;j<4;j++)game.pickups.push_back({0,4.45f,12.f-j*2.5f});
        game.animate(g,.01f);
        game.lift=g.lane<0?-2.2f:g.lane>0?3.2f:0;
        if(i==MISSILE)game.pursuit=.9f;
        if(i==RAMP)for(float& power:game.powers)power=4;
        frame(20+i);
        for(auto& v:world.v)assert(std::isfinite(v.p.x+v.p.y+v.p.z));
    }
    game.mode=RESULT;frame(17);
    game.mode=PAUSED;frame(18);
    assert(r.frame(800,600));assert(glGetError()==GL_NO_ERROR);
    r.release();glfwDestroyWindow(window);glfwTerminate();
}
int main(int argc,char** argv){
    opt.volume=0;
    testLog();testControls();testShip();testDamageAndAim();testWeapons();testBarrier();testFighter();testTurrets();testArenas();testHazards();testRoutes();
    std::cout<<"Simulation checks passed"<<std::endl;
    if(argc>1)renderCheck(std::string(argv[1])=="--capture");
}
