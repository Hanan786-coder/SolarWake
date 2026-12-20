void drawArena(){
    using namespace hazardArt;
    auto& a=game.arena;
    // Static beacons and concentric rings give a sense of heading over open water.
    V light=a.kind==0?mint:a.kind==1?ice:pink;
    for(int i=0;i<64;++i){
        float theta=TAU*i/64;
        V outward(std::sin(theta),0,std::cos(theta));
        V next(std::sin(theta+TAU/64),0,std::cos(theta+TAU/64));
        for(float r:{34.f,65.f,86.f}){
            V p=a.local(outward*r+V(0,.15f,0));
            V q=a.local(next*r+V(0,.15f,0));
            world.quad(p,q,q+a.direction(next)*.36f,p+a.direction(outward)*.36f,light*(r>80?.95f:.34f));
        }
        if(i%4)continue;
        V at=a.local(outward*91);
        float h=i%16?6:13;
        block(at+V(0,h*.5f,0),V(1.25f,h*.5f,1.25f),armor*2);
        block(at+V(0,h-.63f,0),V(1.32f,.17f,1.32f),light*2);
        world.gem(at+V(0,h+1.6f,0),.64f,1.3f,i%16?light:gold,a.time);
    }
    drawGuardian();
    if(a.tracking&&(a.kind==0||(a.kind==2&&!a.shielded()))){
        V source=a.local(a.beamStart);
        for(int j=-3;j<=3;j++){
            V ray=a.direction(a.beamVector(j*.23f));
            for(int k=0;k<26;k++)
                ribbon(fx,source+ray*(k*5.f),source+ray*(k*5.f+2.9f),.12f,dangerLight,.7f);
        }
    }
    if(a.laser>0){
        V start=a.local(a.beamStart),end=start+a.direction(a.sweep())*140;
        ribbon(world,start,end,.42f,white*3);
        ribbon(fx,start,end,1.85f,dangerLight*2,.82f);
        world.beam(start,end,.38f,warningLight*2);
        fx.beam(start,end,1.44f,dangerLight,.8f);
    }
    for(const auto& b:a.bolts){
        V p=a.local(b.p),dir=unit(a.direction(b.velocity));
        if(b.missile){
            bool hostile=b.target==3;
            missileBody(p,dir,unit(cross(V(0,1,0),dir)),hostile?pink:gold,true);
            if(hostile){
                world.gem(p,.38f,.38f,dangerLight*3,a.time);
                rim(fx,p,V(.88f,.88f),V(.1f,.1f),0,TAU,12,pink*2,.9f);
            }
        }else{
            ribbon(world,p,p-dir*3,.095f,white*3);
            ribbon(fx,p,p-dir*3,.24f,ice*2,.9f);
        }
    }
}
