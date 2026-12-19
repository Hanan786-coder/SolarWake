// Save independently of SW1 settings and the legacy all-time score.
const char* jetNames[]={"KESTREL","SWIFT","BASTION","COMET"};
const char* jetTraits[]={"BALANCED","QUICK STEER","EXTRA HULL","STRONG BOOST"};
const char* paintNames[]={"PEARL","EMBER","JADE","ORCHID"};
const char* trailNames[]={"ION","SOLAR","AURORA","PLASMA"};
const char* missionNames[]={"PASS 25 GATES","BANK 75 COINS","CHAIN 8 GATES","BEAT A BOSS","CLEAR ALL 3 STAGES"};
const char* badges[]={"FIRST GATE","10 KM CLUB","15 CHAIN","ACE PILOT","500 COINS","BOSS SLAYER"};
const char* dailyNames[]={"PASS 35 GATES","EARN 100 COINS","FLY 4 KM","GET 5 NEAR MISSES"};
int localDay(){
    std::time_t t=std::time(nullptr);
    auto now=std::localtime(&t);
    return now?(1900+now->tm_year)*1000+now->tm_yday:0;
}
int selection(){return opt.level?opt.level:opt.discipline?opt.discipline+2:0;}
struct Profile {
    ScoreFile file;
    int bank=0,jet=0,paint=0,trail=0,upgrade=0;
    int owned[3]={1,1,1};
    int mission=0,progress=0,medals=0,clears=0,day=0,daily=0;
    long long meters=0,earned=0,records[8]={};
    int topChain=0;
    bool dirty=false;
    void load(const char* app){
        file.setPath(app,"SolarWake-pilot.txt");
        auto f=file.openFile("rb");
        if(!f)return;
        Profile p;
        bool ok=std::fscanf(f,"P1 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %lld %lld %d",
            &p.bank,&p.jet,&p.paint,&p.trail,&p.upgrade,&p.owned[0],&p.owned[1],&p.owned[2],
            &p.mission,&p.progress,&p.medals,&p.clears,&p.day,&p.daily,&p.meters,&p.earned,&p.topChain)==17;
        for(auto& record:p.records)ok=ok&&std::fscanf(f,"%lld",&record)==1&&record>=0;
        std::fclose(f);
        if(!ok||p.bank<0||p.bank>99999999||p.mission<0||p.mission>5||p.upgrade<0||p.upgrade>3||
           p.jet<0||p.jet>3||p.paint<0||p.paint>3||p.trail<0||p.trail>3||p.progress<0||p.progress>100||
           p.daily<0||p.daily>4000||p.meters<0||p.meters>1000000000000LL||p.earned<0||p.earned>1000000000000LL||
           !(p.owned[0]&(1<<p.jet))||!(p.owned[1]&(1<<p.paint))||!(p.owned[2]&(1<<p.trail))){
            file.failed=true;return;
        }
        p.file=file; *this=p;
    }
    void save(){
        if(!dirty)return;
        auto f=file.openFile("wb");
        file.failed=true;
        if(!f)return;
        bool ok=std::fprintf(f,"P1 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %lld %lld %d\n",
            bank,jet,paint,trail,upgrade,owned[0],owned[1],owned[2],mission,progress,medals,clears,
            day,daily,meters,earned,topChain)>0;
        for(auto record:records)ok=std::fprintf(f,"%lld ",record)>0&&ok;
        file.failed=!file.finishWrite(f)||!ok;
        dirty=file.failed;
    }
    void refresh(){
        int today=localDay();
        if(today!=day){day=today;daily=0;dirty=true;}
    }
    int dailyTarget()const{
        const int counts[]={35,100,4000,5};
        return counts[day%4];
    }
    int price(int row,int id)const{
        if(row==3)return upgrade<3?75*(upgrade+1):0;
        return (owned[row]&(1<<id))?0:(row==0?id*100:25*id);
    }
    bool equip(int row,int id){
        int cost=price(row,id);
        if(bank<cost||(row==3&&upgrade==3))return false;
        bank-=cost;
        if(row==3)++upgrade;
        else{
            owned[row]|=1<<id;
            (row==0?jet:row==1?paint:trail)=id;
        }
        dirty=true;save();return true;
    }
    void credit(int amount){
        bank+=amount;
        if(bank>99999999)bank=99999999;
        dirty=true;
    }
} profile;
