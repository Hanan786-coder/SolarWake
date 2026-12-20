// Arena positions are world coordinates. Render in a heading-relative frame
// that keeps world height intact for the shared water reflection pass.
struct Arena {
    struct Bolt {V p,velocity; float life; int target; bool missile;};
    std::vector<Bolt> bolts;
    V player{0,10,-58},boss{0,10,0},forward{0,0,1},right{1,0,0};
    V beamStart,beamDir;
    int kind=0,maxHP=0,turrets[2]={},incoming=0;
    float time=0,phase=0,period=4,laser=0,dying=0,skip=0,heading=0;
    float resumeX=0,resumeLift=0,impactFlash=0;
    bool active=false,exposed=true,laserHit=false,tracking=false;
    V local(V world)const{
        V d=world-player;
        return V(dot(d,right),world.y,dot(d,forward));
    }
    V direction(V v)const{return V(dot(v,right),v.y,dot(v,forward));}
    V toward()const{return unit(V(player.x-boss.x,0,player.z-boss.z));}
    V turret(int i)const{
        V face=toward();
        return boss+face*2+V(face.z,0,-face.x)*(i?9.f:-9.f)+V(0,2,0);
    }
    bool shielded()const{return turrets[0]>0||turrets[1]>0;}
    int selected()const{
        if(!shielded())return -1;
        if(!turrets[0])return 1;
        if(!turrets[1])return 0;
        return dot(unit(turret(0)-player),forward)>=dot(unit(turret(1)-player),forward)?0:1;
    }
    V point(int index)const{return index<0?boss:turret(index);}
    V target()const{return point(selected());}
    bool locked()const{return aimAssist()&&!dying&&dot(unit(target()-player),forward)>.72f;}
    bool aimed()const{
        V q=local(target());
        if(!aimAssist()){
            float dy=q.y-player.y,r=shielded()?2.25f:2.65f;
            return q.z>0&&q.x*q.x+dy*dy<r*r;
        }
        return q.z>0&&std::fabs(q.x)<2.4f+.16f*q.z&&std::fabs(q.y-player.y)<3.5f+.17f*q.z;
    }
    float yawError()const{
        V q=local(target());
        return std::atan2(q.x,q.z);
    }
    V beamVector(float angle)const{
        return V(beamDir.x*std::cos(angle)+beamDir.z*std::sin(angle),0,
                 beamDir.z*std::cos(angle)-beamDir.x*std::sin(angle));
    }
    V sweep()const{return beamVector((.5f-laser)*1.42f);}
};
