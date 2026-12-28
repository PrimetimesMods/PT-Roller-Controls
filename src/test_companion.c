// Exercise plugin code against a fake loader and synthetic terrain. No game process.
#define TEST_ROLLER
#include "roller.c"
#define CHECK(x) do {if(!(x)) return __LINE__; ++total;}while(0)
static int total,session_no,forwarded,cards;
static unsigned char game_data[0x900000], site_data[0x4000], materials[0x178*3], cells[32][32];
static uintptr_t driver=0x2222;
static double args[13];
static const char *remote_name="delivered_cat_cb10_roller_2";
static int owner_id=2, countArgs=11;
static const char *lua_key;
static int read_name(uintptr_t m,char *out,int n){
    if(!m || !remote_name) return 0;
    format_line(out,n,"%s",remote_name);
    return (int)strlen(out);
}
static int simulator(uintptr_t site,uintptr_t m){ (void)site;(void)m;return owner_id; }
static const char *as_string(void *L,int idx,size_t *n){
    (void)L;(void)idx;*n=strlen(lua_key); return lua_key;
}
static char shown[200],hint[120];
static int rows, bad_row, hooked, log_count;
static void *test_panel=(void*)0x1234;
static Hints brake_keys={(const void*)0xabcd,2,2};
static SeatRow plugin_row;
static char labels[4][24],values[4][28];
static int active_rows[4];
static void record_row(void *panel,const char *id,const char *label,uint8_t lit,
                       const char *value,uint16_t action,const Hints *keys){
    int i=rows++;
    if(i>=4 || panel!=test_panel){bad_row=1;return;}
    if(!i){
        if(strcmp(label,"BRAKE") || strcmp(value,"released") || lit!=1 ||
           action!=123 || keys!=&brake_keys) bad_row=2;
    }else if(strncmp(id,"##pt_roller_",12) || action || !keys || keys->count || keys->data)
        bad_row=3;
    format_line(labels[i],sizeof labels[i],"%s",label);
    format_line(values[i],sizeof values[i],"%s",value);
    active_rows[i]=lit;
}
static void paint_row(const char *id){
    bad_row=rows=0;
    memset(values,0,sizeof values);
    memset(labels,0,sizeof labels);
    plugin_row(test_panel,id,"BRAKE",1,"released",123,&brake_keys);
    format_line(shown,sizeof shown,"%s %s / %s %s",labels[1],values[1],labels[2],values[2]);
    format_line(hint,sizeof hint,"%s %s",labels[3],values[3]);
}
static void paint(void){paint_row("##brake");}
static void ignore(const char *mod,const char *fmt,...){
    (void)mod;
    if(strstr(fmt,"native seat rows added")) ++log_count;
}
static int session(int *player){*player=session_no>0?session_no:0;return session_no!=0;}
static uintptr_t controlled(uintptr_t site){(void)site;return driver;}
static void card(const MLCard *c){
    ++cards;
    (void)c;
}
static int subscribe(const char *name,int event,void *fn){
    return !strcmp(name,MOD) && fn==(void*)tick && event==ML_TICK;
}
static void *orig(void *out,uintptr_t site,uintptr_t machine,size_t index,
                  Wheel *w,const void *a,const void *b){
    (void)site;(void)machine;(void)index;(void)w;(void)a;(void)b;
    ++forwarded;
    return out;
}
static int hook(const char *name,uint32_t off,uint32_t target,void *fn,void **stored){
    if(off==0x1325f5e && target==0x1321280 && fn==(void*)brake_row && !strcmp(name,MOD)){
        ++hooked;
        plugin_row=(SeatRow)fn;
        *stored=(void*)record_row;
        return 1;
    }
    *stored=(void*)orig;
    return !strcmp(name,MOD) && off==0x1127ef3 && target==0x1109f30 && fn==(void*)wheel;
}
static int publish(const char *name,const char *lib,const char *field,int (*fn)(void*)){
    return !strcmp(name,MOD) && !strcmp(lib,MOD) &&
        (((!strcmp(field,"report") || !strcmp(field,"drive")) && fn==report) ||
         (!strcmp(field,"replica") && fn==replica));
}
static int top(void *L){(void)L;return countArgs;}
static void send_copy(int model,const char *name,int owner,int on){
    double v[6]={model,0,owner,on,.2,.3};
    lua_key=name;countArgs=6;replica(v);countArgs=13;
}
static double arg(void *L,int n){return ((double*)L)[n-1];}
static int intarg(void *L,int n){return (int)arg(L,n);}
static const unsigned char *read_test(uintptr_t grid,uint32_t i){
    return grid==(uintptr_t)site_data+0x3978 && i<32?cells[i]:NULL;
}
static void putfloat(void *p,float x){memcpy(p,&x,4);}
static void put32(void *p,int x){memcpy(p,&x,4);}
static void putptr(void *p,uintptr_t x){memcpy(p,&x,8);}
static void density(int i,unsigned value){cells[i][8]=value&255;cells[i][9]=value>>8;}
__declspec(dllexport) int test(void){
    static MLLuau lua={.gettop=top,.checknumber=arg,.checkinteger=intarg,.toboolean=intarg,.checklstring=as_string};
    static MLApi api={.version=5,.loader_version="4.1.7",.engine=1,.game_id="unsupported",
        .game=game_data,.Log=ignore,.Subscribe=subscribe,.Card=card,.Controlled=controlled,
        .HookCall=hook,.luau=&lua,.LuauFunction=publish,.Session=session,.MachineName=read_name,.Simulator=simulator};
    CHECK(!setup(&api));
    api.game_id=BUILD_ID;
    api.luau=NULL;CHECK(!setup(&api));
    api.luau=&lua;CHECK(setup(&api));
    CHECK(hooked==1 && plugin_row);
    read_cell=read_test;
    uintptr_t site=(uintptr_t)site_data;
    unsigned char *grid=site_data+0x3978;
    putptr(site_data+0x31b8,(uintptr_t)materials);putptr(site_data+0x31c0,3);
    putfloat(site_data+0x3230,.08f);
    putfloat(materials+0x130,1.0f);putfloat(materials+0x178+0x130,.8f);
    materials[0x178*2+0x40]=1;
    put32(grid+0x9c,32);put32(grid+0xa0,1);putfloat(grid+0xac,.1f);put32(grid+0xbc,-16);
    for(int i=0;i<32;++i){
        putfloat(cells[i],10.f);putfloat(cells[i]+16,.49f);
        putfloat(cells[i]+20,.01f);cells[i][12]=1;
        density(i,i<16?39321:52428);
    }
    tick(site);
    args[1]=args[2]=1;args[3]=.06;args[4]=.2;args[6]=10.5;args[8]=1;
    paint();CHECK(!cards && rows==1 && !bad_row);
    for(unsigned m=1;m<=4;++m){
        args[0]=m;
        report(args);
        tick(site);
        for (int pass=0;pass<2;++pass) {
            paint();
            CHECK(!bad_row && rows==4 && !cards);
            CHECK(!strcmp(labels[0],"BRAKE") && !strcmp(values[0],"released"));
            CHECK(!strcmp(labels[1],"VIBRATION") && !strcmp(values[1],"on  [N]"));
            CHECK(!strcmp(labels[2],"GROUND") && !strcmp(values[2],"75% packed"));
            CHECK(!strcmp(hint,"SPEED 0.7 km/h"));
            CHECK(active_rows[1] && !active_rows[2] && !active_rows[3]);
        }
        CHECK(log_count==(int)m);
        paint_row("##other");CHECK(rows==1 && !bad_row);
        Wheel before={.radius=models[m].radius,.width=models[m].width,.berm=1};
        before.running_gear[12]=33;
        before.flags[1]=9;
        for(unsigned i=0;i<4;++i){
            Wheel w=before;
            int n=forwarded;
            CHECK(wheel(&w,site,driver,i,&w,NULL,NULL)==&w && forwarded==n+1);
            if(i<(m<=2?4u:2u)){
                CHECK(w.drum && w.pack_s==.2f && w.level_s==.3f);
                CHECK(w.side==((i&1)?1:-1) && w.berm==.1f);
                CHECK(w.flags[1]==9 && w.running_gear[12]==33);
            }else CHECK(memcmp(&w,&before,sizeof w)==0);
        }
        Wheel w=before;
        wheel(&w,site,driver+1,0,&w,NULL,NULL);
        CHECK(!memcmp(&w,&before,sizeof w));
        wheel(&w,site+1,driver,0,&w,NULL,NULL);
        CHECK(!memcmp(&w,&before,sizeof w));
        w.radius+=.1f;
        wheel(&w,site,driver,0,&w,NULL,NULL);CHECK(!w.drum);
        w=before;
        args[2]=0;report(args);
        wheel(&w,site,driver,1,&w,NULL,NULL);CHECK(w.drum && !w.pack_s && !w.level_s);
        tick(site);paint();CHECK(strstr(shown,"off  [N]") && !active_rows[1] && rows==4);
        args[2]=1;args[1]=0;report(args);tick(site);
        paint();CHECK(strstr(shown,"engine off") && !active_rows[1]);
        w=before;
        wheel(&w,site,driver,1,&w,NULL,NULL);CHECK(!w.pack_s);
        args[1]=1;report(args);
        session_no=1;tick(site);
        report(args);tick(site);
        paint();CHECK(strstr(shown,"on  [N]") && active_rows[1]);
        w=before;wheel(&w,site,driver,1,&w,NULL,NULL);CHECK(!memcmp(&w,&before,sizeof w));
        session_no=0;
        tick(site);tick(site);tick(site);
        wheel(&w,site,driver,0,&w,NULL,NULL);CHECK(!memcmp(&w,&before,sizeof w));
        paint();CHECK(!bad_row && rows==1);
    }
    args[3]=1;args[4]=-3.33;report(args);tick(site);paint();CHECK(!strcmp(hint,"SPEED 12.0 km/h"));
    args[3]=.42;args[4]=0;report(args);tick(site);paint();CHECK(!strcmp(hint,"SPEED 0.0 km/h"));
    Report r=state.report;
    for(int i=0;i<32;++i) density(i,52428);
    CHECK(sample_ground(site,&r)==100);
    for(int i=0;i<6;i++){report(args);tick(site);}
    paint();CHECK(!strcmp(values[2],"100% packed") && active_rows[2]);
    for(int i=0;i<32;++i) density(i,24641);
    for(int i=0;i<6;i++){report(args);tick(site);}
    paint();CHECK(strstr(shown,"GROUND 47% packed") && strstr(shown,"on  [N]") && !active_rows[2]);
    for(int i=0;i<32;++i) density(i,49000);
    CHECK(sample_ground(site,&r)==93);
    for(int i=0;i<32;++i) cells[i][13]=2;
    CHECK(sample_ground(site,&r)==HARD);
    for(int i=0;i<6;i++){report(args);tick(site);}
    paint();CHECK(!strcmp(values[2],"hard surface") && !active_rows[2]);
    args[6]=11;
    for(int i=0;i<6;i++){report(args);tick(site);}
    paint();CHECK(!strcmp(values[2],"no ground") && !active_rows[2]);
    r.pos[1]=11;CHECK(sample_ground(site,&r)==NO_GROUND);
    r.pos[1]=10.5;r.pos[0]=100;CHECK(sample_ground(site,&r)==NO_GROUND);
    put32(grid+0x9c,0);CHECK(sample_ground(site,&r)==UNAVAILABLE);
    for(int i=0;i<6;i++){report(args);tick(site);}
    paint();CHECK(!strcmp(values[2],"unavailable") && !active_rows[2]);
    driver=0x9999; tick(site);paint();CHECK(rows==1 && !bad_row);
    driver=0;tick(site);report(args);tick(site);
    paint();CHECK(!cards && state.driver==0 && rows==1 && !bad_row && !panel_fault);
    session_no=-1;tick(site);
    const char *keys[4]={"delivered_cat_cb10_roller_2","cat_cb24b_roller","delivered_cat_cs11_gc","cat_cs19_13"};
    for(int j=1;j<=4;j++)send_copy(j,keys[j-1],j+1,1);
    for(int j=1;j<=4;j++){
        owner_id=j+1;remote_name=keys[j-1];
        Wheel base={.radius=models[j].radius,.width=models[j].width};
        for(int i=0;i<4;i++){
            Wheel copy=base;wheel(&copy,site,0x3400+j,i,&copy,NULL,NULL);
            if((unsigned)i<models[j].halves)CHECK(copy.pack_s==.2f && copy.level_s==.3f && copy.drum);
            else CHECK(!memcmp(&copy,&base,sizeof base));
        }
        Wheel copy=base;owner_id=20;
        wheel(&copy,site,0x3400+j,0,&copy,NULL,NULL);
        CHECK(!copy.drum);
        owner_id=j+1;
        send_copy(j,keys[j-1],owner_id,0);copy=base;
        wheel(&copy,site,0x3400+j,0,&copy,NULL,NULL);
        CHECK(copy.drum && !copy.pack_s && !copy.level_s);
        send_copy(j,keys[j-1],owner_id,1);
    }
    remote_name=keys[3];owner_id=5;
    Wheel single={.radius=models[4].radius,.width=models[4].width};
    Wheel tmp=single;
    send_copy(4,"cat_cs19_2",3,0);
    wheel(&tmp,site,0x4400,0,&tmp,NULL,NULL);CHECK(tmp.pack_s==.2f);
    owner_id=3;remote_name="cat_cs19_2";tmp=single;
    wheel(&tmp,site,0x4401,0,&tmp,NULL,NULL);CHECK(tmp.drum && !tmp.pack_s);
    remote_name="cat_cs19_bad";send_copy(4,remote_name,3,1);tmp=single;
    wheel(&tmp,site,0x4401,0,&tmp,NULL,NULL);CHECK(!tmp.drum);
    remote_name=keys[3];owner_id=5;
    driver=0x2222;tick(site);
    args[0]=4;args[1]=args[2]=1;args[3]=.21;args[4]=1;
    args[5]=0;args[6]=10.5;args[11]=.16;args[12]=.25;report(args);
    tmp=single;wheel(&tmp,site,driver,0,&tmp,NULL,NULL);
    CHECK(tmp.pack_s==.16f && tmp.level_s==.25f);
    tmp=single;wheel(&tmp,site,0x4400,0,&tmp,NULL,NULL);CHECK(tmp.pack_s==.2f);
    for(int j=0;j<=MAX_AGE;j++) tick(site);
    tmp=single;wheel(&tmp,site,0x4400,0,&tmp,NULL,NULL);CHECK(!tmp.drum);
    send_copy(4,remote_name,5,1);
    tick(0);tick(site);
    tmp=single;wheel(&tmp,site,0x4400,0,&tmp,NULL,NULL);CHECK(!tmp.drum);
    session_no=1;tick(site);
    send_copy(4,remote_name,5,1);
    tmp=single;wheel(&tmp,site,0x4400,0,&tmp,NULL,NULL);CHECK(!tmp.drum);
    report(args);tick(site);paint();CHECK(active_rows[1] && strstr(shown,"on  [N]"));
    tmp=single;wheel(&tmp,site,driver,0,&tmp,NULL,NULL);CHECK(!tmp.drum);
    args[2]=0;report(args);tick(site);paint();CHECK(!active_rows[1] && strstr(shown,"off  [N]"));
    return -total;
}

