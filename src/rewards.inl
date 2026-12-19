// Track deltas rather than granting the entire run again on pause or retry.
struct FlightLog {
    long long meters=0,savedBest=0;
    int gates=0,coins=0,nearMisses=0,bosses=0;
    double checkpoint=0;
    int payout=0;
    void flush(){
        if(game.best>savedBest){
            scores.save(game.best);
            if(!scores.failed)savedBest=game.best;
        }
        profile.save();
    }
    void begin(){
        profile.refresh();
        meters=gates=coins=nearMisses=bosses=payout=0;
        checkpoint=4;
    }
    void update(){
        auto& p=profile;
        if(game.t>=checkpoint)p.refresh();
        long long distance=static_cast<long long>(game.dist);
        int travel=int(distance-meters),money=game.coins-coins,passed=game.gates-gates;
        int close=game.nearMisses-nearMisses,wins=game.bosses-bosses;
        meters=distance;coins=game.coins;gates=game.gates;nearMisses=game.nearMisses;bosses=game.bosses;
        if(travel||money||passed||wins||close||game.mode==RESULT){
            p.dirty=true;
            p.meters+=travel;p.earned+=money;p.credit(money);
            if(game.maxChain>p.topChain)p.topChain=game.maxChain;
            if(game.mode==RESULT&&game.cleared&&opt.level)p.clears|=1<<(opt.level-1);
            auto reward=[&](const char* msg,int amount){
                p.credit(amount);payout+=amount;
                game.announce(msg,amount);
            };
            int flags=(gates>0?1:0)|(p.meters>=10000?2:0)|(p.topChain>=15?4:0)|
                      (p.clears==7?8:0)|(p.earned>=500?16:0)|(bosses?32:0);
            for(int i=0;i<6;++i)if((flags&~p.medals)&(1<<i)){
                p.medals|=1<<i;
                reward(badges[i],20);
            }
            int delta[]={passed,money,travel,close};
            int target=p.dailyTarget();
            if(p.daily<target){
                p.daily+=delta[p.day%4];
                if(p.daily>=target){p.daily=target;reward("DAILY COMPLETE",75);}
            }
            if(p.mission<5){
                const int targets[]={25,75,8,1,7};
                switch(p.mission){
                    case 0:p.progress+=passed;break;
                    case 1:p.progress+=money;break;
                    case 2:if(game.maxChain>p.progress)p.progress=game.maxChain;break;
                    case 3:p.progress+=wins;break;
                    case 4:p.progress=p.clears;break;
                }
                if(p.progress>=targets[p.mission]){
                    ++p.mission;p.progress=0;reward("MISSION COMPLETE",50);
                }
            }
        }
        auto& record=p.records[selection()];
        if(game.score>record){record=game.score;p.dirty=true;}
        if(game.t>=checkpoint||game.mode==RESULT){flush();checkpoint=game.t+4;}
    }
} flight;
void startRun(Mode mode){
    flight.flush();
    flight.begin();
    game.reset(mode);
    page();
}
