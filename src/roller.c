// PrimetimesMods | Dirt Town CAT rollers. Build with the public ML API v5.
// The wheel callback changes only this step's drum contact data.
// The engine still owns contact, compaction, levelling and all terrain writes.
#include "modloader.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdarg.h>

// Windows Universal CRT, with standard bounded snprintf behavior.
static void format_line(char *buf,size_t capacity,const char *fmt,...) {
    va_list args;
    va_start(args,fmt);
    __stdio_common_vsprintf(2,buf,capacity,fmt,NULL,args);
    va_end(args);
}

#define MOD "pt_roller"
#define BUILD_ID "8bc760ee0dcf"
static const MLApi *ml;
typedef struct {
    float radius, width;
    uint8_t running_gear[24];
    float pack_s, level_s;
    uint8_t drum, pad[3];
    float berm;
    int32_t side;
    uint8_t flags[4];
} Wheel;
_Static_assert(sizeof(Wheel)==56 && offsetof(Wheel,pack_s)==32 &&
    offsetof(Wheel,drum)==40 && offsetof(Wheel,side)==48,"Wheel contact layout");

typedef struct { const char *name; float radius, width; unsigned halves; } Model;
static const Model models[] = {
    {"",0,0,0},
    {"CAT CB10",    .77f,     1.06f,     4},
    {"CAT CB24B",   .54f,      .56f,     4},
    {"CAT CS11 GC", .7675f,   1.23772f,  2},
    {"CAT CS19",    .851925f, 1.3738692f,2}
};
typedef struct {
    int model, motor, on;
    double range, speed, pos[3], across[3];
    double pack, level;
} Report;
typedef struct {
    uintptr_t site, driver;
    Report report;
    unsigned age, contacts, powered, guest, hosting;
} State;
static State state;
// One session entry per named machine, including duplicates such as delivered_cat_cs19_2.
// Match the actual controller as well as the name. A stale or ambiguous copy stays passive.
enum { MAX_COPIES=64, NAME_SIZE=96, MAX_AGE=12 };
typedef struct {
    char name[NAME_SIZE];
    int owner;
    unsigned age;
    Report report;
} Copy;
static Copy remote[MAX_COPIES];
static const char *ids[]={"","cat_cb10_roller","cat_cb24b_roller","cat_cs11_gc","cat_cs19"};
static int identified(const char *name,int model){
    if(!name || model<1 || model>4) return 0;
    if(!strncmp(name,"delivered_",10)) name+=10;
    size_t n=strlen(ids[model]);
    if(strncmp(name,ids[model],n)) return 0;
    name+=n;
    if(!*name) return 1;
    if(*name++!='_' || !*name) return 0;
    while(*name){ if(*name<'0' || *name>'9') return 0; ++name; }
    return 1;
}
static int valid_contact(const Report *r){
    return r->pack>=.05 && r->pack<=5. && r->level>=.05 && r->level<=5.;
}
static SRWLOCK guard=SRWLOCK_INIT;
static int ready;
static int valid_report(const Report *r){
    if (r->model<1 || r->model>4 || !isfinite(r->speed) || fabs(r->speed)>80 ||
        !(r->range>=0 && r->range<=1.001)) return 0;
    double len=0;
    for (int i=0;i<3;++i) {
        if (!isfinite(r->pos[i]) || fabs(r->pos[i])>1e6) return 0;
        len+=r->across[i]*r->across[i];
    }
    return len>.98 && len<1.02 && valid_contact(r);
}
static int report(void *L){
    const MLLuau *api=ml->luau;
    if (!ready) return 0;
    int count=api->gettop(L);
    if (count!=11 && count!=13) return 0;
    Report r={0};
    r.model=api->checkinteger(L,1);
    r.motor=api->toboolean(L,2);
    r.on=r.motor && api->toboolean(L,3);
    r.range=api->checknumber(L,4);
    r.speed=api->checknumber(L,5);
    for(int i=0;i<3;++i){
        r.pos[i]=api->checknumber(L,6+i);
        r.across[i]=api->checknumber(L,9+i);
    }
    r.pack=count==13 ? api->checknumber(L,12) : .20;
    r.level=count==13 ? api->checknumber(L,13) : .30;
    if(!valid_report(&r)) return 0;
    AcquireSRWLockExclusive(&guard);
    if(state.driver) {
        if(state.report.model != r.model) state.contacts=state.powered=0;
        state.report=r;
        state.age=0;
    }
    ReleaseSRWLockExclusive(&guard);
    return 0;
}
static int replica(void *L){
    const MLLuau *api=ml->luau;
    if(!ready || api->gettop(L)!=6) return 0;
    int model=api->checkinteger(L,1);
    size_t len=0;
    const char *key=api->checklstring(L,2,&len);
    int owner=api->checkinteger(L,3);
    Report r={.model=model,.motor=1,.on=api->toboolean(L,4),
              .pack=api->checknumber(L,5),.level=api->checknumber(L,6)};
    if(!key || len>=NAME_SIZE || len==0 || memchr(key,0,len) || owner<=0 ||
       !valid_contact(&r)) return 0;
    char name[NAME_SIZE]={0};
    memcpy(name,key,len);
    if(!identified(name,model))return 0;
    AcquireSRWLockExclusive(&guard);
    if(state.hosting && state.site && !state.guest){
        Copy *entry=NULL;
        for(unsigned i=0;i<MAX_COPIES;++i){
            if(!remote[i].owner) { if(!entry) entry=&remote[i]; continue; }
            if(!strcmp(name,remote[i].name)){ entry=&remote[i]; break; }
        }
        if(entry){
            memcpy(entry->name,name,sizeof name);
            entry->owner=owner; entry->report=r; entry->age=0;
        }
    }
    ReleaseSRWLockExclusive(&guard);
    return 0;
}
typedef void *(*WheelFn)(void*,uintptr_t,uintptr_t,size_t,Wheel*,const void*,const void*);
static void *previous;
static int drum_spec(Wheel *w,size_t index,const Report *r){
    if(!w || r->model<1 || r->model>4) return 0;
    const Model *m=&models[r->model];
    if(index>=m->halves || !(fabsf(w->radius-m->radius)<.0005f) ||
       !(fabsf(w->width-m->width)<.0005f)) return 0;
    // Mirrors the stock compactor's two side-by-side halves, per drum.
    w->drum=1;
    w->berm=.10f;
    w->side=(index&1)? 1 : -1;
    w->pack_s=(r->motor && r->on)? (float)r->pack : 0;
    w->level_s=(r->motor && r->on)? (float)r->level : 0;
    return 1;
}
static int safe_drum(Wheel *w,size_t index,const Report *r){
    __try {return drum_spec(w,index,r);}
    __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static int lookup(uintptr_t site,uintptr_t machine,char *key){
    __try {
        if(ml->MachineName(machine,key,NAME_SIZE)<=0 || !key[0] || key[NAME_SIZE-1])return 0;
        int model=0;
        for(int i=1;i<=4;++i)if(identified(key,i)){model=i;break;}
        if(!model)return 0;
        return ml->Simulator(site,machine);
    } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static void apply_copy(uintptr_t site,uintptr_t machine,size_t index,Wheel *w){
    char name[NAME_SIZE]={0};
    int owner=lookup(site,machine,name);
    if(owner<=0)return;
    int log_model=0;
    AcquireSRWLockExclusive(&guard);
    if(state.site==site && state.hosting && !state.guest && state.driver!=machine){
        for(unsigned i=0;i<MAX_COPIES;++i){
            Copy *c=&remote[i];
            if(c->owner!=owner || c->age>MAX_AGE || strcmp(c->name,name)) continue;
            if(safe_drum(w,index,&c->report) && c->report.on) log_model=c->report.model;
            break;
        }
    }
    ReleaseSRWLockExclusive(&guard);
    static LONG logged;
    if(log_model && !(InterlockedOr(&logged,1L<<log_model)&(1L<<log_model)))
        ml->Log(MOD,"%s: host applied powered drum contact for guest %d",name,owner);
}
static void *wheel(void *out,uintptr_t site,uintptr_t machine,size_t index,
                   Wheel *w,const void *a,const void *b){
    if(ready && machine && index<4) {
        AcquireSRWLockExclusive(&guard);
        int other=state.hosting && state.driver!=machine && state.site==site;
        if(!state.guest && state.driver==machine && state.site==site && state.age<=2 &&
           safe_drum(w,index,&state.report)){
            state.contacts|=1u<<index;
            if(state.report.on) state.powered|=1u<<index;
        }
        ReleaseSRWLockExclusive(&guard);
        if(other)apply_copy(site,machine,index,w);
    }
    // One call back through the loader's chain for every wheel, including unrelated vehicles.
    return ((WheelFn)previous)(out,site,machine,index,w,a,b);
}

// Read-only live soil meter. Use the grid layout for the supported build only.
typedef const unsigned char *(*CellFn)(uintptr_t,uint32_t);
static CellFn read_cell;
static float f32(uintptr_t a){float f;memcpy(&f,(void*)a,4);return f;}
static uint32_t u32(uintptr_t a){uint32_t i;memcpy(&i,(void*)a,4);return i;}
static uintptr_t word(uintptr_t a){uintptr_t i;memcpy(&i,(void*)a,sizeof i);return i;}
enum { NO_GROUND=-1,HARD=-2,UNAVAILABLE=-3 };
typedef struct {
    double sum;
    unsigned n, count[32], dominant;
} Sample;
static void consider(Sample *s,const unsigned char *c,double y,uintptr_t nmat,
                     uintptr_t materials,double depth){
    if(!c) return;
    double surface=f32((uintptr_t)c);
    if(!isfinite(surface)) return;
    int mat=-1,top=-1;
    double thickness[4];
    for(int i=0;i<4;++i){
        float layer=f32((uintptr_t)c+16+4*i);
        if(!isfinite(layer)) return;
        thickness[i]=layer;
        surface+=layer;
        if(layer>0) {top=i;mat=c[12+i]&31;}
    }
    if(mat<0 || (uintptr_t)mat>=nmat || fabs(surface-y)>.28) return;
    const uint8_t *topmat=(const uint8_t*)(materials+0x178*mat);
    if(!topmat[0x40] && !topmat[0x48] && depth>0){
        double best=0;
        for(int i=top;i>=0 && depth>0;--i){
            if(thickness[i]<=0) continue;
            unsigned id=c[12+i]&31;
            if(id>=nmat || *(const uint8_t*)(materials+0x178*id+0x40)) break;
            double amount=thickness[i]<depth?thickness[i]:depth;
            if(amount>best) {best=amount;mat=(int)id;}
            depth-=amount;
        }
    }
    s->sum+=(c[8]+256u*c[9])/65535.;
    s->n++;
    s->count[mat]++;
    if(s->count[mat]>s->count[s->dominant] ||
       (s->count[mat]==s->count[s->dominant] && (unsigned)mat<s->dominant))
        s->dominant=(unsigned)mat;
}
static int percent(const Sample *s,uintptr_t materials){
    if(!s->n) return NO_GROUND;
    uintptr_t mat=materials+0x178*s->dominant;
    if(*(const uint8_t*)(mat+0x40)) return HARD;
    double cap=f32(mat+0x130);
    if(!(cap>0 && isfinite(cap))) return UNAVAILABLE;
    double fraction=s->sum/s->n/cap;
    return fraction>=1 ? 100 : (int)(fraction*100+.5);
}
static int sample_unchecked(uintptr_t site,const Report *r){
    uintptr_t grid=site+0x3978, materials=word(site+0x31b8), nm=word(site+0x31c0);
    uint32_t w=u32(grid+0x9c), h=u32(grid+0xa0);
    double cell=f32(grid+0xac);
    int32_t ox=(int32_t)u32(grid+0xbc), oz=(int32_t)u32(grid+0xc0);
    if(!materials || !nm || nm>4096 || !w || !h || w>16384 || h>16384 ||
       !(cell>.01 && cell<100) || !read_cell) return UNAVAILABLE;
    const Model *model=&models[r->model];
    double width=2.*model->width;
    int count=(int)ceil(2*width/cell);
    if(count>96) count=96;
    Sample halves[2]={0};
    double depth=f32(site+0x3230);
    count+=count%2;
    uint32_t last=UINT32_MAX;
    for(int i=0;i<count;++i){
        if(i==count/2) last=UINT32_MAX;
        double step=((i+.5)/count-.5)*width;
        double x=floor((r->pos[0]+step*r->across[0])/cell)-ox;
        double z=floor((r->pos[2]+step*r->across[2])/cell)-oz;
        if(x<0 || x>=w || z<0 || z>=h) continue;
        uint32_t ix=(uint32_t)z*w+(uint32_t)x;
        if(ix==last) continue;
        last=ix;
        consider(&halves[i>=count/2],read_cell(grid,ix),r->pos[1]+step*r->across[1],nm,materials,depth);
    }
    const Sample *s=halves;
    if(!s->n || (halves[1].n && halves[1].sum*s->n < s->sum*halves[1].n)) ++s;
    return percent(s,materials);
}
static int sample_ground(uintptr_t site,const Report *r){
    __try {return sample_unchecked(site,r);}
    __except(EXCEPTION_EXECUTE_HANDLER){return UNAVAILABLE;}
}
// Public build 8bc760ee0dcf calls the same seat row renderer in both the
// layout and paint passes. Add our rows at the brake row in each pass to
// obtain native sizing, fonts, visibility, spacing and active-state colors.
// Rows are informational. The vehicle owns the actual N binding and range.
typedef struct { const void *data; size_t count, capacity; } Hints;
typedef void (*SeatRow)(void*,const char*,const char*,uint8_t,const char*,uint16_t,const Hints*);
static void *previous_row;
static const Hints no_keys={0};
typedef struct {
    uintptr_t driver;
    int model, vibration_active, packed, valid_ground;
    char vibration[24],ground[24],speed[24];
} Display;
static Display display;
static LONG panel_logged;
static LONG panel_fault;

static void draw_roller_rows(void *panel,SeatRow row){
    AcquireSRWLockShared(&guard);
    Display d=display;
    int match=d.driver && d.driver==state.driver && d.model==state.report.model && state.age<=2;
    ReleaseSRWLockShared(&guard);
    if(!match) return;
    row(panel,"##pt_roller_vibration","VIBRATION",(uint8_t)d.vibration_active,d.vibration,0,&no_keys);
    row(panel,"##pt_roller_ground","GROUND",(uint8_t)(d.valid_ground && d.packed),d.ground,0,&no_keys);
    row(panel,"##pt_roller_speed","SPEED",0,d.speed,0,&no_keys);
    LONG bit=1L<<d.model;
    if(!(InterlockedOr(&panel_logged,bit)&bit))
        ml->Log(MOD,"%s: native seat rows added after BRAKE",models[d.model].name);
}
static void brake_row(void *panel,const char *id,const char *label,uint8_t lit,
                      const char *value,uint16_t action,const Hints *keys){
    SeatRow original=(SeatRow)previous_row;
    original(panel,id,label,lit,value,action,keys);
    if(!ready || !panel || panel_fault) return;
    __try {
        if(id && !strcmp(id,"##brake")) draw_roller_rows(panel,original);
    } __except(EXCEPTION_EXECUTE_HANDLER){
        InterlockedExchange(&panel_fault,1);
        ml->Log(MOD,"Native seat rows unavailable for this session");
    }
}
static void tick(uintptr_t site){
    static int last_model, meter=NO_GROUND, last_motor;
    static unsigned elapsed, missed, seen, active;
    if(!ready) return;
    int player=0;
    int online=ml->Session(&player);
    int guest=online && player!=0;
    int hosting=online && !guest;
    uintptr_t driver=site?ml->Controlled(site):0;
    AcquireSRWLockExclusive(&guard);
    if(!hosting || state.site!=site || !state.hosting){
        if(state.hosting || hosting) memset(remote,0,sizeof remote);
    } else {
        for(unsigned i=0;i<MAX_COPIES;++i)
            if(remote[i].owner && ++remote[i].age>MAX_AGE)remote[i].owner=0;
    }
    if(!driver || state.site!=site || state.driver!=driver || state.guest!=(unsigned)guest || state.hosting!=(unsigned)hosting){
        memset(&state,0,sizeof state);
        memset(&display,0,sizeof display);
        state.site=site;
        state.driver=driver;
        last_model=0;
    }
    state.guest=guest;
    state.hosting=hosting;
    if(state.age<100) ++state.age;
    State snapshot=state;
    state.contacts=state.powered=0;
    ReleaseSRWLockExclusive(&guard);
    const Report *r=&snapshot.report;
    if(!driver || !r->model || snapshot.age>2) {last_model=0;return;}
    const Model *m=&models[r->model];
    if(last_model!=r->model){
        elapsed=6; missed=seen=active=0;
        last_model=r->model; last_motor=-1;
        ml->Log(MOD,"%s: seat connected",m->name);
    }
    if(snapshot.contacts && !seen)
        ml->Log(MOD,"%s: drum contact mask 0x%x",m->name,snapshot.contacts);
    if(snapshot.powered && !active)
        ml->Log(MOD,"%s: stock vibration active, drum mask 0x%x",m->name,snapshot.powered);
    seen|=snapshot.contacts;
    active|=snapshot.powered;
    if(guest || !r->on || fabs(r->speed)<.07 || snapshot.powered) missed=0;
    else if(missed<120 && ++missed==90) ml->Log(MOD,"%s: no powered drum contact while moving",m->name);
    if(++elapsed>=6 || last_motor!=r->motor) {
        meter=sample_ground(site,r);
        elapsed=0;last_motor=r->motor;
    }
    Display d={.driver=driver,.model=r->model,.valid_ground=meter>=0,.packed=meter==100,
               .vibration_active=(r->motor && r->on)};
    const char *mode=!r->motor?"engine off":
                    r->on?"on  [N]":"off  [N]";
    format_line(d.vibration,sizeof d.vibration,"%s",mode);
    if(meter>=0) format_line(d.ground,sizeof d.ground,"%d%% packed",meter);
    else format_line(d.ground,sizeof d.ground,"%s",meter==HARD?"hard surface":
                     meter==NO_GROUND?"no ground":"unavailable");
    format_line(d.speed,sizeof d.speed,"%.1f km/h",fabs(r->speed)*3.6);
    AcquireSRWLockExclusive(&guard);
    display=d;
    ReleaseSRWLockExclusive(&guard);
}
static int setup(const MLApi *api){
    if(!api || api->version<5 || !api->engine || !api->game_id ||
       strcmp(api->game_id,BUILD_ID) || !api->game) return 0;
    ml=api;
    if(!ml->luau || !ml->luau->checklstring || !ml->LuauFunction || !ml->Session || !ml->Controlled ||
       !ml->Simulator || !ml->MachineName ||
       !ml->Subscribe || !ml->HookCall){
        ml->Log(MOD,"Requires extended Luau and Mod Loader API 5");return 0;
    }
    read_cell=(CellFn)(ml->game+0x8F9FB0);
    if(!ml->Subscribe(MOD,ML_TICK,(void*)tick) ||
       !ml->HookCall(MOD,0x1127ef3,0x1109f30,(void*)wheel,&previous) ||
       !ml->LuauFunction(MOD,MOD,"report",report) ||
       !ml->LuauFunction(MOD,MOD,"drive",report) ||
       !ml->LuauFunction(MOD,MOD,"replica",replica)) {
        ml->Log(MOD,"Roller integration unavailable. Passive rolling only.");return 0;
    }
    ready=1;
    if(!ml->HookCall(MOD,0x1325f5e,0x1321280,(void*)brake_row,&previous_row))
        ml->Log(MOD,"Seat panel not available. Drum controls remain enabled.");
    else ml->Log(MOD,"Native bottom-left roller HUD ready");
    ml->Log(MOD,"CAT drum controls 1.2 ready for %s on Mod Loader %s",BUILD_ID,ml->loader_version);
    return 1;
}
#ifndef TEST_ROLLER
BOOL WINAPI DllMain(HINSTANCE h,DWORD why,LPVOID reserved){
    (void)h;(void)reserved;
    if(why==DLL_PROCESS_ATTACH) setup(MLBind());
    return TRUE;
}
#endif

