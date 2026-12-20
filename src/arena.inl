// Included inside Game. Courses and arenas share the run, inventory and clock.
void clearCombat(){
    shots.clear();sparks.clear();
    for(auto& path:trail)path.clear();
    lean=pitch=v=climb=boost=roll=rollCooldown=gunCooldown=missileCooldown=hitMarker=0;
    rollHeld=jumpHeld=burning=false;
}
void enterArena(int type){
    clearCombat();
    arena=Arena();
    auto& a=arena;
    a.active=true;a.kind=type;
    a.resumeX=x;a.resumeLift=lift;
    a.maxHP=bossHP=type==0?100:type==1?116:128;
    a.period=4.6f-.4f*type-.08f*opt.difficulty;
    if(type==2){a.turrets[0]=a.turrets[1]=14;a.exposed=false;}
    x=0;lift=a.player.y-1.25f;speed=14;
    energy=1;hit=notice=0;
    audio.play(ACCEPT);
}
void finishRun(bool win){
    cleared=win;mode=RESULT;page();audio.play(win?CLEAR:DEFEAT);
}
void leaveArena(bool skipped){
    auto& a=arena;
    if(!skipped){
        ++bosses;coins+=10;announce("BOSS DOWN",award(2000));
        if(opt.level||(opt.discipline==BOSS_RUSH&&bosses==3)){finishRun(true);return;}
        if(opt.discipline==BOSS_RUSH){enterArena(bosses);return;}
    }else announce("ARENA SKIPPED");
    clearCombat();
    a.active=false;bossHP=0;
    x=a.resumeX;lift=a.resumeLift;
    speed=cruise();
    // Restore the approach without re-rolling gates or granting distance.
    if(auto next=upcoming()){
        float extra=high(0,speed*1.65f-next->z);
        for(auto& gate:course)if(gate.live)gate.z+=extra;
        for(auto& coin:pickups)if(coin.live)coin.z+=extra;
    }
    arena=Arena();
}
void arenaDamage(){
    if(takeHit())burst(V(0,altitude(),1),pink,42);
}
void arenaAttacks(float dt){
    auto& a=arena;
    a.phase+=dt;
    bool beam=a.kind==0||(a.kind==2&&!a.shielded());
    if(a.phase>=a.period-1.3f&&!a.tracking){
        a.tracking=true;
        a.beamStart=V(a.boss.x,a.player.y,a.boss.z);
    }
    // Lock the sweep height at warning time, but keep the emitter attached
    // to the moving guardian and center its arc until the firing instant.
    if(a.tracking){
        a.beamStart.x=a.boss.x;a.beamStart.z=a.boss.z;
        a.beamDir=a.toward();
    }
    if(a.phase>=a.period){
        a.phase-=a.period;a.tracking=false;
        if(beam){
            a.laser=1;a.laserHit=false;
        }else{
            for(int i=-1;i<=1;i++){
                if(a.kind==2&&(i==0||a.turrets[i>0]<=0))continue;
                V start=a.kind==2?a.turret(i>0):a.boss+cross(V(0,1,0),a.toward())*(i*6.f);
                V aim=a.player+V(0,i*1.5f,0);
                a.bolts.push_back({start,unit(aim-start)*(30.f+i*4),3.8f,3,true});
            }
        }
        audio.play(LAUNCH);
    }
    if(a.laser>0){
        a.laser=high(0,a.laser-dt);
        V d=a.player-a.beamStart,ray=a.sweep();
        if(!a.laserHit&&std::fabs(d.y)<1.65f&&dot(d,ray)>0&&
           std::fabs(d.x*ray.z-d.z*ray.x)<2.1f){
            a.laserHit=true;arenaDamage();
        }
    }
    a.exposed=!a.shielded()&&!a.tracking;
}
void arenaFire(float dt,bool fire,bool missile){
    auto& a=arena;
    gunCooldown=high(0,gunCooldown-dt);missileCooldown=high(0,missileCooldown-dt);
    int index=a.selected();
    if(fire&&gunCooldown<=0){
        gunCooldown=.125f;
        for(int side:{-1,1}){
            V p=a.player+a.right*(side*.82f)+a.forward;
            V dir=aimAssist()&&a.aimed()?unit(a.point(index)-p):a.forward;
            a.bolts.push_back({p,dir*163,.95f,index,false});
        }
        if(hitMarker<=0)audio.play(CANNON);
    }
    if(missile&&missileCooldown<=0&&(!aimAssist()||a.locked())){
        missileCooldown=reload;
        a.bolts.push_back({a.player+V(0,-.68f,0)+a.forward,a.forward*92,2,index,true});
        audio.play(LAUNCH);
    }
    a.incoming=0;
    for(auto& b:a.bolts){
        bool hostile=b.target==3;
        V goal=hostile?a.player:a.point(b.target);
        if(b.missile){
            if(hostile){
                if(roll>0){b.life=0;burst(a.local(b.p),gold,8);continue;}
                float magnitude=std::sqrt(dot(b.velocity,b.velocity));
                // Seek briefly, then commit to a line the player can evade.
                if(b.life>3.25f&&boost<.45f)
                    b.velocity=unit(lerp(unit(b.velocity),unit(goal-b.p),dt*5))*magnitude;
                ++a.incoming;
            }else if(aimAssist()&&b.life<1.97f)b.velocity=unit(goal-b.p)*92;
        }
        b.life-=dt;
        V step=b.velocity*dt;
        auto intersects=[&](V center,float radius){
            V d=b.p+step*clamp(dot(center-b.p,step)/high(.00001f,dot(step,step)),0,1)-center;
            return dot(d,d)<=radius*radius;
        };
        // A manual shot can strike either moving turret, regardless of the HUD selection.
        bool contact=false;
        if(!hostile&&!aimAssist()&&a.shielded()){
            for(int i=0;i<2;i++)if(a.turrets[i]>0&&intersects(a.turret(i),2.25f)){
                b.target=i;contact=true;break;
            }
        }else contact=intersects(goal,hostile?1.65f:b.target<0?2.65f:2.25f);
        b.p=b.p+step;
        if(!contact)continue;
        b.life=0;
        if(hostile){arenaDamage();continue;}
        if(b.target<0&&!a.exposed){burst(a.local(b.p),ice,3);continue;}
        int& hp=b.target<0?bossHP:a.turrets[b.target];
        if(hp<=0)continue;
        hp=std::max(0,hp-(b.missile?8:1));
        hitMarker=a.impactFlash=.1f;
        burst(a.local(b.p),gold,hp==0?60:5);
        if(!hp)audio.play(IMPACT);
    }
    a.bolts.erase(std::remove_if(a.bolts.begin(),a.bolts.end(),
        [](const Arena::Bolt& b){return b.life<=0;}),a.bolts.end());
}
void arenaTick(float dt,float steer,bool burn,bool up,bool down,bool dodge,bool fire,bool missile){
    auto& a=arena;
    if(a.dying>0){
        a.dying+=dt;
        effects(dt,0);
        if(a.dying>=1.1f)leaveArena(false);
        return;
    }
    if(opt.discipline==ZEN&&burn&&dodge){
        a.skip+=dt;
        if(a.skip>.45f){leaveArena(true);return;}
    }else a.skip=0;
    a.time+=dt;a.impactFlash=high(0,a.impactFlash-dt);
    a.boss=V(8*std::sin(.61f*a.time),10+2.2f*std::sin(.76f*a.time),5*std::sin(.42f*a.time));
    if(aimAssist()&&powers[PILOT]>0){
        float angle=a.yawError();
        steer=(angle>.045f)-(angle<-.045f);
        up=a.target().y>a.player.y+1;down=a.target().y<a.player.y-1;
        V offset=a.player-a.boss;
        float range2=offset.x*offset.x+offset.z*offset.z;
        if(range2<18*18){up=true;down=false;}
        if(range2<18*18||(range2<42*42&&dot(offset,a.forward)>0))steer=0;
        fire=missile=true;dodge=a.incoming||(a.laser>0&&a.laser<.7f);
    }
    if(dodge&&!rollHeld&&rollCooldown<=0){
        roll=.42f;rollCooldown=1.32f;rollDir=steer?(steer<0?-1.f:1.f):1;
    }
    rollHeld=dodge;
    burning=burn&&(burning?energy>0:energy>.12f);
    energy=clamp(energy+dt*(burning?-.4f:.21f),0,1);
    boost=damp(boost,burning?1.f:0.f,9,dt);
    lean=damp(lean,-steer*.58f,11,dt);
    float turn=steer*(profile.jet==1?2.46f:2.15f);
    float distance=std::sqrt(a.player.x*a.player.x+a.player.z*a.player.z);
    if(distance>82&&dot(a.player,a.forward)>0){
        float angle=std::atan2(-dot(a.player,a.right),-dot(a.player,a.forward));
        turn=(angle<0?-1:1)*2.65f;
    }
    a.heading+=dt*turn;
    a.forward=V(std::sin(a.heading),0,std::cos(a.heading));
    a.right=V(a.forward.z,0,-a.forward.x);
    climb=damp(climb,(int(up)-int(down))*14.f,12,dt);
    a.player.y=clamp(a.player.y+climb*dt,2.2f,23);
    pitch=damp(pitch,climb*.015f,12,dt);
    speed=14+boost*(profile.jet==3?17:14);
    a.player=a.player+a.forward*(speed*dt);
    V sep=a.player-a.boss;
    // Allow overflights and dives. At hull height deflect the jet around the guardian.
    constexpr float contactRadius=8.f;
    float radial2=sep.x*sep.x+sep.z*sep.z;
    if(radial2<contactRadius*contactRadius&&std::fabs(sep.y)<4.5f){
        arenaDamage();
        V normal=radial2>.0001f?a.toward():a.forward*(-1.f);
        a.player=a.boss+normal*contactRadius+V(0,sep.y,0);
        a.player=a.player+cross(normal,V(0,1,0))*(speed*dt);
    }
    lift=a.player.y-1.25f;
    effects(dt,speed*dt);
    arenaAttacks(dt);
    arenaFire(dt,fire,missile);
    if(hull<=0){finishRun(false);return;}
    if(bossHP==0){
        a.dying=dt;a.bolts.clear();a.laser=0;
        burst(a.local(a.boss),pink,120);burst(a.local(a.boss),gold,90);
    }
}
