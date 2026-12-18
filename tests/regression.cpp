#include "FileCenter.h"
#include "UpdateHelper.h"
#include "EditorHistory.h"
#include "ParticleUiView.h"
#include <io.h>
#include <crtdbg.h>
#include <chrono>
#include <direct.h>
#include <windows.h>
#include <psapi.h>
#pragma comment(lib,"psapi.lib")
#include <dbghelp.h>
#pragma comment(lib,"dbghelp.lib")
static LONG WINAPI failure(EXCEPTION_POINTERS* e) {
    printf("Exception %lx at %p\n",e->ExceptionRecord->ExceptionCode,e->ExceptionRecord->ExceptionAddress);
    HANDLE process=GetCurrentProcess();
    SymInitialize(process,NULL,TRUE);
    CONTEXT c=*e->ContextRecord;
    STACKFRAME64 frame={};
    frame.AddrPC.Offset=c.Eip; frame.AddrFrame.Offset=c.Ebp; frame.AddrStack.Offset=c.Esp;
    frame.AddrPC.Mode=frame.AddrFrame.Mode=frame.AddrStack.Mode=AddrModeFlat;
    for(int i=0;i<20;++i) {
        char buf[sizeof(SYMBOL_INFO)+1024]={};
        SYMBOL_INFO* sym=(SYMBOL_INFO*)buf;
        sym->SizeOfStruct=sizeof(SYMBOL_INFO); sym->MaxNameLen=1023;
        DWORD64 d;
        if(SymFromAddr(process,frame.AddrPC.Offset,&d,sym))printf("  %s+%d\n",sym->Name,(int)d);
        if(!StackWalk64(IMAGE_FILE_MACHINE_I386,process,GetCurrentThread(),&frame,&c,NULL,SymFunctionTableAccess64,SymGetModuleBase64,NULL))break;
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
using namespace PRender;
using namespace pp;
using namespace cocos2d;
#define CHECK(expr) do { if (!(expr)) {fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); exit(1);} } while (0)

class TestApp : public Application {
public:
    bool applicationDidFinishLaunching() override {return true;}
    void applicationDidEnterBackground() override {}
    void applicationWillEnterForeground() override {}
};

static void files() {
    FileCenter* fc=FileCenter::getInstance();
    CHECK(fc->writeJsonData("wss-test-output/locked.par",nullptr));
    HANDLE locked=CreateFileA("wss-test-output/locked.par",GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
    CHECK(locked!=INVALID_HANDLE_VALUE);
    pp::ParticleEmitter source; source.init(); source.readJsonDataFromFile("json/test1.par");
    CHECK(!fc->writeJsonData("wss-test-output/locked.par",&source));
    CloseHandle(locked);
    CHECK(fc->readJsonData("wss-test-output/locked.par").Size()==0);
    CHECK(fc->writeJsonData("wss-test-output/locked.par",&source));
    CHECK(fc->readJsonData("wss-test-output/locked.par").Size()==2);
    CHECK(!fc->writeJsonData("wss-test-missing/no.par",nullptr));
    CHECK(!fc->readJsonData("wss-test-missing/no.par").IsArray());
    int count=0,layers=0;
    for (auto folder : {"json/","json/new/"}) {
        struct _finddata_t info;
        intptr_t h=_findfirst((std::string(folder)+"*.par").c_str(),&info);
        CHECK(h!=-1);
        do {
            pp::ParticleEmitter p,q;
            p.init(); q.init();
            std::string src=std::string(folder)+info.name;
            p.readJsonDataFromFile(src);
            if (!p.fireProVec) printf("rejected: %s\n",src.c_str());
            CHECK(p.fireProVec);
            std::string path=std::string("wss-test-output/")+std::to_string(count)+".par";
            CHECK(fc->writeJsonData(path,&p));
            q.readJsonDataFromFile(path);
            CHECK(q.fireProVec && p.fireProVec->size()==q.fireProVec->size());
            std::string before,after;
            CHECK(fc->serialize(&p,before) && fc->serialize(&q,after));
            if (before!=after) printf("roundtrip mismatch %s\n",src.c_str());
            CHECK(before==after);
            ++count; layers+=q.fireProVec->size();
        } while(_findnext(h,&info)==0);
        _findclose(h);
    }
    printf("Roundtrip: %d files, %d layers\n",count,layers);
    CHECK(count>=55);
    pp::ParticleEmitter p;
    p.init();
    for (int i=0;i<100;++i) {
        p.readJsonDataFromFile("json/test1.par");
        CHECK(p.getFireProById(1));
        p.clearData();
        CHECK(!p.fireProVec && !p.getFireProById(1));
    }
    p.readJsonDataFromFile("json/test1.par");
    auto f=p.getFireProById(1);
    CHECK(FileUtils::getInstance()->isFileExist(f->_texName));
    p.setFirePro_varietyValue(1,"life",10.f);
    CHECK(UpdateHelper::instance->getValueFromEmitterVarietyValue(f->_life,*f)==10);
    p.setFirePro_varietyValue(1,"life",2.f,3.f);
    CHECK(f->_life.pType==emitterPropertyType::randBetweenTwoConst);
    p.setFirePro_varietyValue_clear(1,"life");
    p.setFirepro_varietyValue_pushMoreValue(1,"life",3.f);
    CHECK(f->_life.pType==emitterPropertyType::moreConstant);
    p.setFirePro_varietyValue_clear(1,"sizeOfLife");
    for (int i=0;i<25;++i) p.setFirePro_varietyValue_pushCurveValue(1,"sizeOfLife",i*5.f,i,0);
    auto& v=f->_sizeOfLife;
    CHECK(v.mCurveLine.pointNum==MAX_CURVE_NUM && v.mCurveLine.points[0].y==0);
    particleVarietyValue a,b;
    UpdateHelper::instance->setParticleVarietyValue(a,v,1.f);
    UpdateHelper::instance->setParticleVarietyValue(b,v,1.f);
    CHECK(a.samples && a.samples==b.samples && a.getParticleVarietyValue(2.5f)==0.5f);
    CHECK(a.getParticleVarietyValue(95.f)==19);
    CHECK(a.getParticleVarietyValue(-1.f)==0);
    CHECK(a.getParticleVarietyValue(97.5f)==0.5f);
    CHECK(a.getParticleVarietyValue(110.f)==1);
    v.mCurveLine.points[0].y=10;
    UpdateHelper::instance->setParticleVarietyValue(b,v,1.f);
    CHECK(a.samples!=b.samples && b.getParticleVarietyValue(0)==10);
    CHECK(a.getParticleVarietyValue(0)==0);
    particleColorValue tint;
    auto colors=std::make_shared<ColorSamples>(2);
    (*colors)[0].x=0; (*colors)[0].color=Color3B(0,20,100);
    (*colors)[1].x=80; (*colors)[1].color=Color3B(100,80,0);
    tint.pType=particlePropertyType::curve;
    tint.samples=colors;
    colors.reset();
    CHECK(tint.getParticleVarietyValue(40)==Color3B(50,50,50));
    CHECK(tint.getParticleVarietyValue(100)==Color3B(25,35,75));
    v.mCurveLine.points[0].z=3;
    UpdateHelper::instance->setParticleVarietyValue(a,v,1.f);
    UpdateHelper::instance->setParticleVarietyValue(b,v,1.f);
    CHECK(a.samples!=b.samples);
    m_rapidjson::Document bad;
    bad.Parse<0>("[{}]");
    CHECK(!fc->validate(bad));
    p.readJsonData(bad);
    CHECK(p.getFireProById(1)==f);
    EditorHistory history;
    history.record("a",1); history.record("b",2); history.record("b",3);
    CHECK(history.step(false)->json=="a");
    CHECK(history.step(true)->selection==3);
    history.step(false); history.record("c",4);
    CHECK(!history.step(true));
    for(int i=0;i<100;++i)history.record(std::to_string(i),i);
    for(int i=0;i<64;++i) CHECK(history.step(false));
    CHECK(!history.step(false));
    printf("Edit, curve, history and invalid-input checks passed\n");
}

static void seed(ParticleRenderer& r, int n) {
    r.stopAllParticles();
    for(int i=0;i<n;++i) {
        auto p=r.getNewParticlePtr();
        CHECK(p);
        p->resetData();
        p->pos=Vec2(16+i%110*2,16+i/110%110*2);
        p->anchorPoint=Vec2(.5f,.5f);
        p->anchorPointAngle=p->anchorPointDis=0;
        p->rotation.constValue=float(i%90);
        p->live=p->timeToLive=100;
        p->speed.constValue=4;
        p->size.constValue=3;
        p->alpha.constValue=180;
        p->color.constColor=Color3B(255,180,128);
        r.addParticleCount();
    }
    CHECK(r.isFull());
}

static void frame(ParticleRenderer& r) {
    auto renderer=Director::getInstance()->getRenderer();
    glClearColor(0,0,0,0);
    glClear(GL_COLOR_BUFFER_BIT);
    r.update(.016f);
    r.draw(renderer,Mat4::IDENTITY,0);
    renderer->render();
    CHECK(glGetError()==GL_NO_ERROR);
}

static std::vector<unsigned char> pixels() {
    std::vector<unsigned char> img(256*256*4);
    glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,img.data());
    int bright=0;
    for(size_t i=0;i<img.size();i+=4) if (img[i]>0) ++bright;
    printf("lit pixels: %d\n",bright);
    CHECK(bright>0);
    return img;
}

// One deterministic render sequence per resource, independent of enumeration order.
static void capturePreview(pp::ParticleEmitter* effect, const char* name, const char* dir) {
    std::srand(12345);
    auto renderer=Director::getInstance()->getRenderer();
    Mat4 transform;
    // Fit 1280x720 scenes and 768x768 composites into a gallery tile.
    bool wide=strncmp(name,"zzSea_",6)==0 || strncmp(name,"zzFleet_",8)==0;
    float scale=wide ? .2f :
                strncmp(name,"zzFX_",5)==0 ? 1.f/3 : 1.f;
    // Keep nozzle and muzzle origins in view without moving the emitters.
    int part=strncmp(name,"zzAir_",6)==0 ? atoi(name+6) : 0;
    int rig=strncmp(name,"zzRig_",6)==0 ? atoi(name+6) : 0;
    // Frame small projectile attachments and wide telegraphs in the same gallery tile.
    if (rig==18 || rig==19) scale=4.f;
    else if (rig==6 || rig==9 || rig==10) scale=2.4f;
    else if (rig==4 || rig==13 || rig==14 || rig==15 || rig==20) scale=.75f;
    int weapon=strncmp(name,"zzWpn_",6)==0 ? atoi(name+6) : 0;
    if (weapon==8) scale=3.6f;
    else if (weapon==3 || weapon==4 || weapon==5 || weapon==11 || weapon==15 || weapon==16 || weapon==18) scale=.88f;
    else if (weapon) scale=1.54f;
    float originY=128.f;
    switch(part) {
        case 1: case 2: case 12: case 18: originY=201.f;scale=1.2f;break;
        case 6: originY=90.f;scale=1.7f;break;
        case 7: case 11: scale=2.5f;break;
        case 8: case 10: case 16: scale=1.6f;break;
        case 9: originY=23.f;scale=.58f;break;
        case 3: case 17: scale=.78f;break;
        case 19: scale=.6f;break;
        case 20: scale=.32f;break;
    }
    Mat4::createTranslation(128.f-scale*effect->getPositionX(),originY-scale*effect->getPositionY(),0,&transform);
    transform.scale(scale,scale,1.f);
    std::vector<unsigned char> rgba(256*256*4);
    const auto start=std::chrono::steady_clock::now();
    for (int tick=1;tick<=90;++tick) {
        AutoreleasePool framePool;
        effect->update(1.f/30);
        if (tick!=3 && tick!=15 && tick!=30 && tick!=60 && tick!=90 &&
            !((part || rig || weapon) && (tick==6 || tick==9))) continue;
        glClearColor(0,0,0,0);
        glClear(GL_COLOR_BUFFER_BIT);
        effect->visit(renderer,transform,Node::FLAGS_TRANSFORM_DIRTY);
        renderer->render();
        glReadPixels(0,0,256,256,GL_RGBA,GL_UNSIGNED_BYTE,rgba.data());
        std::string path=std::string(dir)+"/"+name+"."+std::to_string(tick)+".rgba";
        FILE* f=fopen(path.c_str(),"wb");
        CHECK(f && fwrite(rgba.data(),1,rgba.size(),f)==rgba.size());
        CHECK(!fclose(f));
    }
    printf("Capture %s %.3f ms\n",name,std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now()-start).count());
}

static void featureTests(ParticleUiView* ui, GLViewImpl* view) {
    auto editor=ui->getSignalPar();
    CHECK(ui->openDocument("json/z95_bounce.par"));
    CHECK(!ui->dirty);
    for (int i=0;i<160;++i) editor->update(1.f/60);
    CHECK(editor->eventQueue);
    unsigned kinds=0;
    for (const auto& e:editor->eventQueue->pending) {
        kinds|=1u<<e.kind;
        if (e.kind==ParticleEvent::Collision) CHECK(e.position.y==-75.f);
    }
    CHECK(kinds==7);
    editor->seekPreview(.5f);
    CHECK(editor->previewPaused && fabs(editor->previewTime-.5f)<.001f);
    editor->update(.2f);
    CHECK(fabs(editor->previewTime-.5f)<.001f);
    editor->stepPreview(1.f/60);
    CHECK(editor->previewTime>.51f);
    editor->previewPaused=false;
    auto layer=editor->getFirstFirePro();
    layer->fx.vortex=23;
    ui->commitEdit();
    ui->autosave(16);
    CHECK(ui->dirty && !ui->lastBackup.empty());
    CHECK(FileCenter::getInstance()->readJsonData(ui->recoveryPath)[0u]["effects"]["vortex"].GetDouble()==23);
    ui->stepHistory(false);
    CHECK(!ui->dirty && editor->getFirstFirePro()->fx.vortex==0);
    ui->commitEdit();
    CHECK(ui->lastBackup.empty());
    CHECK(ui->openDocument("json/z95_mask.par"));
    for (int i=0;i<5;++i) editor->update(1.f/60);
    CHECK(!editor->getFirstFirePro()->shape.maskPoints.empty());
    CHECK(ui->openDocument("json/z95_lut.par"));
    for (int i=0;i<115;++i) editor->update(1.f/60);
    auto renderer=editor->getChildrenParById(1)->_renderer;
    if (GLEW_VERSION_3_3) CHECK(renderer->gpuLookup());
    if (renderer->gpuLookup()) {
        auto sample=[renderer]() {
            Mat4 shift;
            Mat4::createTranslation(128,128,0,&shift);
            auto commands=Director::getInstance()->getRenderer();
            glClearColor(0,0,0,0);
            glClear(GL_COLOR_BUFFER_BIT);
            renderer->draw(commands,shift,0);
            commands->render();
            return pixels();
        };
        auto lut=sample();
        renderer->fx.gpuCurve=0;
        renderer->update(0);
        CHECK(!renderer->gpuLookup());
        auto evaluated=sample();
        double diff=0;
        for (size_t i=0;i<lut.size();++i) diff+=abs(int(lut[i])-int(evaluated[i]));
        printf("LUT vs CPU sampled curves: %.5f/255 mean pixel difference\n",diff/lut.size());
        CHECK(diff/lut.size()<1);
        renderer->fx.gpuCurve=1;
    }
    renderer->fx.columns=2;
    editor->update(1.f/60);
    CHECK(!renderer->usingInstances() && !renderer->gpuLookup());
    renderer->fx.columns=1;
    editor->update(1.f/60);
    if (GLEW_VERSION_3_3) CHECK(renderer->gpuLookup());
    CHECK(ui->openDocument("json/z95_noise.par"));
    ParticleRenderer::setBudget(32);
    for (int i=0;i<90;++i) editor->update(1.f/60);
    CHECK(editor->getChildrenParById(1)->getParticleCount()<=32);
    ParticleRenderer::setBudget(0);
    ParticleRenderer::setQuality(0);
    editor->resetSystem();
    for (int i=0;i<30;++i) editor->update(1.f/60);
    CHECK(!editor->getChildrenParById(1)->getParticleCount());
    ParticleRenderer::setQuality(1);
    CHECK(ui->openDocument("json/z95_path.par"));
    editor->update(.1f);
    CHECK(editor->getFirstFirePro()->shape.phase>0);
    ui->installTools();
    HWND host=view->getWin32Window();
    SendMessageW(host,WM_KEYDOWN,VK_F2,0);
    HWND tools=GetWindow(host,GW_HWNDFIRST);
    for (;tools;tools=GetWindow(tools,GW_HWNDNEXT)) {
        wchar_t name[64]={};
        if (GetWindow(tools,GW_OWNER)==host && GetClassNameW(tools,name,64) && !wcscmp(name,L"WssTools95")) break;
    }
    CHECK(tools);
    ShowWindow(tools,SW_HIDE);
    auto click=[tools](int id) {SendMessageW(tools,WM_COMMAND,MAKEWPARAM(id,BN_CLICKED),0);};
    SetWindowTextW(GetDlgItem(tools,100),L"64");
    click(17);
    CHECK(editor->getFirstFirePro()->fx.noise==64 && ui->dirty);
    click(1); CHECK(editor->previewPaused);
    click(3); CHECK(editor->previewTime>0);
    click(2); CHECK(!editor->previewPaused && !editor->previewTime);
    click(8);click(9);CHECK(editor->fireProVec->size()==2);
    click(10);CHECK(editor->getFirstFirePro()->muted);
    click(12);CHECK(!editor->getFirstFirePro()->muted);
    click(20);CHECK(editor->fireProVec->size()==1);
    CHECK(ui->openDocument("json/taiji.par"));
    for (int i=0;i<45;++i) editor->update(1.f/60);
    auto children=editor->getChildrenParById(1);
    CHECK(children && children->_particleCount>0);
    auto nested=children->_emitter[0]->par;
    bool visible=false;
    for (auto f:*nested->fireProVec) {
        auto part=nested->getChildrenParById(f->_id);
        if (part && part->getParticleCount()>0) visible=true;
    }
    CHECK(visible);
    click(1);
    float remaining=children->_emitter[0]->pro.timeToLive;
    editor->update(.1f);
    CHECK(children->_emitter[0]->pro.timeToLive==remaining);
    click(3);
    CHECK(children->_emitter[0]->pro.timeToLive<remaining);
    CHECK(ui->openDocument("json/z95_vortex.par"));
    for(int i=0;i<31;++i) ParticleRenderer::adaptQuality(1.f/30);
    CHECK(ParticleRenderer::quality<1);
    ParticleRenderer::setQuality(1);
    editor->getFirstFirePro()->fx.cullRadius=30;
    editor->resetSystem();
    auto prev=editor->getPosition();
    editor->setPosition(Vec2(-500,-500));
    for(int i=0;i<60;++i) editor->update(1.f/60);
    CHECK(!editor->getChildrenParById(1)->getParticleCount());
    editor->setPosition(prev);
    ui->removeTools();
    CHECK(glGetError()==GL_NO_ERROR);
    printf("V2, events, recovery, timeline, mask, LUT, budget and F2 controls passed\n");
}

static void soak(ParticleUiView* ui,int seconds) {
    auto start=std::chrono::steady_clock::now();
    auto renderer=Director::getInstance()->getRenderer();
    auto effect=ui->getSignalPar();
    int cycles=0,frames=0;
    double elapsed=0;
    while(elapsed<seconds) {
        for (auto file:{"test12","z95_bounce","z95_lut","taiji","z95_mask","z95_sheet"}) {
            AutoreleasePool cyclePool;
            CHECK(ui->openDocument(std::string("json/")+file+".par"));
            for (int i=0;i<120;++i) {
                AutoreleasePool framePool;
                effect->update(1.f/60);
                effect->visit(renderer,Mat4::IDENTITY,0);
                renderer->render();
                CHECK(glGetError()==GL_NO_ERROR);
                ++frames;
            }
        }
        glFinish();
        PROCESS_MEMORY_COUNTERS_EX mem={};
        CHECK(GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&mem,sizeof(mem)));
        elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        printf("Soak %.1fs %d cycles %d frames private %.2f MiB\n",elapsed,++cycles,frames,mem.PrivateUsage/1048576.);
    }
}

static void gpuTests() {
    auto director=Director::getInstance();
    auto view=GLViewImpl::createWithRect("WSS checks",Rect(0,0,256,256));
    CHECK(view);
    ShowWindow(view->getWin32Window(),SW_HIDE);
    director->setOpenGLView(view);
    view->setDesignResolutionSize(256,256,ResolutionPolicy::SHOW_ALL);
    printf("GL: %s %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
    auto tex=director->getTextureCache()->addImage("texture/fire5.png");
    CHECK(tex);
    while(glGetError()!=GL_NO_ERROR) {}
    CHECK(ParticleRenderer::instanceThreshold==4096);
    ParticleRenderer r;
    CHECK(r.initWithTotalParticles(1024));
    r.setTexture(tex);
    r.setBlendFunc(BlendFunc::ADDITIVE);
    r.setPositionType(RELATIVE);
    std::vector<unsigned char> ref;
    for(int n : {1024,4096,24000}) {
        r.setTotalParticles(n);
        for(unsigned threshold : {0u,1u}) {
            ParticleRenderer::instanceThreshold=threshold;
            seed(r,n);
            frame(r);
            printf("particles=%d mode=%s ",n,r.usingInstances()?"instances":(n>16384?"indexed":"batched"));
            if (GLEW_VERSION_3_3 && threshold) CHECK(r.usingInstances());
            auto img=pixels();
            if (!threshold) ref=img;
            else {
                double sum=0;
                for(size_t i=0;i<ref.size();++i) sum+=abs(int(img[i])-int(ref[i]));
                printf("mean absolute pixel difference %.4f/255\n",sum/ref.size());
                CHECK(sum/ref.size()<1.0);
            }
            glFinish();
            auto start=std::chrono::steady_clock::now();
            const int runs=60;
            for(int i=0;i<runs;++i) frame(r);
            glFinish();
            double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/runs;
            printf("Debug update+draw: %.3f ms/frame (no swap)\n",ms);
        }
    }
    ParticleRenderer::instanceThreshold=4096;
    r.setFloatArg("test",1);
    frame(r);
    CHECK(!r.usingInstances());
    r.setShaderFile("shader/missing.vsh","shader/missing.fsh");
    CHECK(r.vshName=="shader/default.vsh");
    ValueVector list;
    list.push_back(cocos2d::Value(7));
    list.push_back(cocos2d::Value(9));
    r.setIntVecArgLua("values",list,99);
    r.setFloatVecArgLua("weights",list,1);
    CHECK(r.intVecArgMap["values"].size()==2 && r.floatVecArgMap["weights"].size()==1);
    r.clearAllArgMap();
    r.setTotalParticles(1);
    CHECK(r.getParticleCount()==1);
    frame(r);
    printf("Instance stride %u, CPU quad stride %u\n",ParticleRenderer::instanceBytes(),sizeof(V3F_C4B_T2F_Quad));
    auto ui=ParticleUiView::create();
    CHECK(ui && ui->openDocument("json/test1.par"));
    auto editor=ui->getSignalPar();
    float old=editor->getFirstFirePro()->_emissionRate;
    editor->getFirstFirePro()->_emissionRate=77;
    ui->stepHistory(false);
    CHECK(fabs(editor->getFirstFirePro()->_emissionRate-old)<.01f);
    ui->stepHistory(true);
    CHECK(editor->getFirstFirePro()->_emissionRate==77);
    CHECK(ui->openDocument("json/test3.par"));
    ui->stepHistory(false);
    CHECK(editor->getFirstFirePro()->_parType==parType::emitter);
    printf("UI undo/redo + file switch passed\n");
    // Real multi-curve workload. Measure CPU update separately from GL and swap.
    CHECK(ui->openDocument("json/test12.par"));
    for (int i=0;i<12;++i) editor->update(1.f/60);
    auto child=editor->getChildrenParById(1);
    CHECK(child && child->_renderer && child->getParticleCount()>10000);
    const int curveFrames=120;
    const auto begin=std::chrono::steady_clock::now();
    for (int i=0;i<curveFrames;++i) editor->update(1.f/60);
    const double elapsed=std::chrono::duration<double,std::milli>(
        std::chrono::steady_clock::now()-begin).count();
    CHECK(child->getParticleCount()>10000);
    printf("test12.par: %d live, %d frames, %.3f ms/update (no draw)\n",
        child->getParticleCount(),curveFrames,elapsed/curveFrames);
    struct _finddata_t info;
    intptr_t h=_findfirst("json/*.par",&info);
    CHECK(h!=-1);
    int previews=0;
    do {
        AutoreleasePool previewPool;
        std::string name=std::string("json/")+info.name;
        printf("Preview %s\n",name.c_str());
        CHECK(ui->openDocument(name));
        if (const char* dir=getenv("WSS_CAPTURE")) capturePreview(editor,info.name,dir);
        for(int i=0;i<10;++i) {
            editor->update(.016f);
            editor->visit(director->getRenderer(),Mat4::IDENTITY,0);
            director->getRenderer()->render();
        }
        ++previews;
        CHECK(glGetError()==GL_NO_ERROR);
    } while (_findnext(h,&info)==0);
    _findclose(h);
    printf("Document previews: %d\n",previews);
    r.stopAllParticles();
    featureTests(ui,view);
    if (const char* seconds=getenv("WSS_SOAK")) soak(ui,atoi(seconds));
    editor->clearData();
    CHECK(ParticleRenderer::cacheSize<=ParticleRenderer::maxCacheSize);
    printf("Cache: %d renderers\n",ParticleRenderer::cacheSize);
    pp::ParticleEmitter::isUiEditorModel=false;
    for (int n=0; n<3; ++n) {
        AutoreleasePool gamePool;
        auto scene=Scene::create();
        auto effect=pp::ParticleEmitter::create();
        effect->readJsonDataFromFile("json/test3.par");
        scene->addChild(effect);
        scene->onEnter();
        for(int tick=0;tick<90;++tick) {
            AutoreleasePool framePool;
            director->getScheduler()->update(1.f/30);
            effect->visit(director->getRenderer(),Mat4::IDENTITY,0);
            director->getRenderer()->render();
        }
        scene->onExit();
        scene->cleanup();
        CHECK(glGetError()==GL_NO_ERROR);
    }
    printf("Game scheduler and child emitter cleanup passed\n");
    ParticleRenderer::purgeCache();
    printf("OpenGL checks passed\n");
}

int wmain(int argc,wchar_t** argv) {
    _set_error_mode(_OUT_TO_STDERR);
    for(int i=0;i<=2;++i){_CrtSetReportMode(i,_CRTDBG_MODE_FILE);_CrtSetReportFile(i,_CRTDBG_FILE_STDERR);}
    setvbuf(stdout,nullptr,_IONBF,0);
    TestApp app; SetUnhandledExceptionFilter(failure);
    _mkdir("wss-test-output");
    printf("Particle: %u bytes, 24000 slots: %.2f MiB\n",sizeof(particleProperty),24000.*sizeof(particleProperty)/1048576.);
    CHECK(sizeof(particleProperty)<1024);
    files();
    if (argc>1 && !wcscmp(argv[1],L"--gl")) gpuTests();
    return 0;
}
