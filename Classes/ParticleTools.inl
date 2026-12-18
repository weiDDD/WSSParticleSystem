// Modeless Win32 inspector, owned by the editor. No native UI in game builds.
#include <shellapi.h>
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"gdi32.lib")
namespace {
std::string narrow(const wchar_t* w) {
    int n=WideCharToMultiByte(CP_UTF8,0,w,-1,nullptr,0,nullptr,nullptr);
    if (!n) return "";
    std::string text(n,0);
    WideCharToMultiByte(CP_UTF8,0,w,-1,&text[0],n,nullptr,nullptr);
    text.resize(n-1); return text;
}
const wchar_t* names95[]={
    L"噪声强度",L"噪声频率",L"吸力 ±",L"旋涡 ±",L"中心 X",L"中心 Y",
    L"反弹 0–1",L"地面 Y",L"图集列数",L"图集行数",L"动画帧率",L"路径周期 秒",
    L"遮罩缩放",L"透明阈值",L"事件 0/1",L"优先级 0–3",L"密度 0–1",L"裁剪半径",L"GPU 曲线 0/1"
};
}
class EditorTools {
    ParticleUiView* ui;
    pp::ParticleEmitter* emitter;
    HWND host=nullptr,panel=nullptr,stats=nullptr,track=nullptr,status=nullptr;
    HWND values[19],mask=nullptr,cap=nullptr,search=nullptr,quality=nullptr;
    HFONT font=nullptr;
    WNDPROC previous=nullptr;
    std::string copied,lastTitle;
    int bound=-1, seek=-1;
    float elapsed=0;
    int frames=0;
    bool adaptive=false;
    unsigned births=0,hits=0,deaths=0;
    bool refresh=false,staged=false;
    static LRESULT CALLBACK hostProc(HWND h,UINT m,WPARAM w,LPARAM l) {
        auto self=(EditorTools*)GetPropW(h,L"WssInspector");
        if (!self) return DefWindowProcW(h,m,w,l);
        if (m==WM_CLOSE) {
            if (!self->ui->confirmSwitch()) return 0;
            if (!self->ui->lastBackup.empty()) DeleteFileW(toWide(self->ui->recoveryPath).c_str());
        }
        if (m==WM_KEYDOWN && w==VK_F2) {
            if (!(l&(1<<30))) self->toggle();
            return 0;
        }
        if (m==WM_SYSCOMMAND && (w&0xfff0)==0x1F00) { self->toggle(); return 0; }
        if (m==WM_DROPFILES) { self->drop((HDROP)w); return 0; }
        return CallWindowProcW(self->previous,h,m,w,l);
    }
    static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l) {
        auto self=(EditorTools*)GetWindowLongPtrW(h,GWLP_USERDATA);
        if (!self) return DefWindowProcW(h,m,w,l);
        if (m==WM_CLOSE || (m==WM_KEYDOWN && w==VK_F2)) {self->toggle();return 0;}
        if (m==WM_COMMAND) {
            if (HIWORD(w)==EN_CHANGE && !self->refresh && LOWORD(w)>=100) self->staged=true;
            if (HIWORD(w)==BN_CLICKED) self->action(LOWORD(w));
            return 0;
        }
        if (m==WM_DROPFILES) {self->drop((HDROP)w);return 0;}
        if (m==WM_HSCROLL && HWND(l)==self->track) {
            int pos=GetScrollPos(self->track,SB_CTL);
            switch(LOWORD(w)) {
            case SB_THUMBTRACK: case SB_THUMBPOSITION: pos=HIWORD(w);break;
            case SB_LINELEFT: --pos; break;
            case SB_LINERIGHT: ++pos; break;
            case SB_PAGELEFT: pos-=60;break;
            case SB_PAGERIGHT: pos+=60;break;
            default:return 0;
            }
            self->emitter->previewPaused=true;
            self->seek=(std::max)(0,(std::min)(1800,pos));
            SetScrollPos(self->track,SB_CTL,self->seek,TRUE);
            return 0;
        }
        return DefWindowProcW(h,m,w,l);
    }
    HWND widget(const wchar_t* type,const wchar_t* text,int x,int y,int width,int height,int id=0,DWORD style=0) {
        HWND h=CreateWindowExW(0,type,text,WS_VISIBLE|WS_CHILD|style,x,y,width,height,
            panel,(HMENU)(INT_PTR)id,GetModuleHandleW(nullptr),nullptr);
        SendMessageW(h,WM_SETFONT,WPARAM(font),TRUE);
        return h;
    }
    void button(int id,const wchar_t* label,int x,int y,int width) {
        widget(L"BUTTON",label,x,y,width,27,id,BS_PUSHBUTTON|WS_TABSTOP);
    }
    HWND edit(int id,int x,int y,int width) {
        return widget(L"EDIT",L"",x,y,width,23,id,WS_TABSTOP|ES_AUTOHSCROLL|WS_BORDER);
    }
    void create() {
        WNDCLASSW wc={};
        wc.lpfnWndProc=proc; wc.hInstance=GetModuleHandleW(nullptr);
        wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
        wc.lpszClassName=L"WssTools95";
        RegisterClassW(&wc);
        RECT r;GetWindowRect(host,&r);
        RECT area; SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        int x=(std::max)(int(area.left),int((std::min)(area.right,r.right)-445));
        panel=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,L"粒子工具  ·  F2",
            WS_CAPTION|WS_SYSMENU|WS_POPUP,x,area.top+12,435,678,host,nullptr,wc.hInstance,nullptr);
        if (!panel) return;
        SetWindowLongPtrW(panel,GWLP_USERDATA,(LONG_PTR)this);
        font=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
            OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
        stats=widget(L"STATIC",L"",12,8,405,58);
        const wchar_t* playback[]={L"播放/停",L"重播",L"单帧",L"¼×",L"½×",L"1×",L"2×"};
        for(int i=0;i<7;++i) button(i+1,playback[i],10+i*59,71,57);
        track=widget(L"SCROLLBAR",L"",12,106,403,18,0,SBS_HORZ);
        SetScrollRange(track,SB_CTL,0,1800,FALSE);
        button(8,L"复制层",10,132,75);button(9,L"粘贴为新层",88,132,101);
        button(10,L"独显",192,132,66);button(11,L"隐藏",261,132,66);button(12,L"全部显示",330,132,87);
        search=edit(40,10,166,113);
        button(13,L"查找参数",127,164,82);
        button(14,L"淡入淡出",213,164,99);button(15,L"缩放脉冲",316,164,101);
        widget(L"STATIC",L"当前渲染层 · 力场单位为像素/秒²",12,199,260,23);
        widget(L"BUTTON",L"自动调节品质",285,196,131,24,21,BS_AUTOCHECKBOX);
        for(int i=0;i<19;++i) {
            int x=12+206*(i%2), y=225+28*(i/2);
            widget(L"STATIC",names95[i],x,y+2,103,22);
            values[i]=edit(100+i,x+104,y,89);
        }
        button(16,L"还原扩展默认值",220,477,191);
        widget(L"STATIC",L"遮罩 PNG",12,509,95,22);mask=edit(120,116,506,295);
        widget(L"STATIC",L"全局上限",12,540,94,21);cap=edit(121,116,537,89);
        widget(L"STATIC",L"品质 0–1",218,540,96,21);quality=edit(122,322,537,89);
        button(17,L"应用并重播",10,568,112);button(18,L"保存文件",125,568,94);
        button(19,L"示例图册",222,568,94);button(20,L"撤销",319,568,94);
        status=widget(L"STATIC",L"上限 0 表示无限制。拖入 PNG 可更换粒子贴图。",12,604,400,42);
        DragAcceptFiles(panel,TRUE);
        sync();
    }
    void say(const wchar_t* text) { if (status) SetWindowTextW(status,text); }
    void number(HWND h,float n) {
        wchar_t text[48];swprintf_s(text,L"%.7g",n); SetWindowTextW(h,text);
    }
    bool read(HWND h,float lo,float hi,bool integer,float& result) {
        wchar_t text[64],*end;
        GetWindowTextW(h,text,64);
        double value=wcstod(text,&end);
        if (end==text || *end || !(value>=lo && value<=hi) || (integer && floor(value)!=value)) {
            wchar_t msg[160];swprintf_s(msg,L"请输入 %g 到 %g 之间的%s。",lo,hi,integer?L"整数":L"数值");
            say(msg); SetFocus(h);SendMessageW(h,EM_SETSEL,0,-1);return false;
        }
        result=float(value);return true;
    }
    void showValues(const Effects& effects) {
        refresh=true;
        size_t n;auto fields=effectFields(n);
        for (size_t i=0;i<n;++i) number(values[i],effects.*(fields[i].member));
        SetWindowTextW(mask,toWide(effects.mask).c_str());
        number(cap,float(ParticleRenderer::budget)); number(quality,ParticleRenderer::quality);
        refresh=false;
    }
    bool apply() {
        auto layer=emitter->getFireProById(bound);
        float limit,q;
        if (!read(cap,0,10000000,true,limit) || !read(quality,0,1,false,q)) return false;
        if (layer && layer->_parType==parType::render) {
            Effects e;
            size_t n;auto fields=effectFields(n);
            for (size_t i=0;i<n;++i)
                if (!read(values[i],fields[i].low,fields[i].high,fields[i].integer,e.*(fields[i].member))) return false;
            wchar_t text[512];GetWindowTextW(mask,text,512);
            e.mask=narrow(text);
            if (!e.mask.empty()) {
                if (e.mask.find('/')==std::string::npos) e.mask="texture/"+e.mask;
                SpawnShape shape;
                if (e.mask.find("..")!=std::string::npos || e.mask.find_first_of(":\\")!=std::string::npos ||
                    e.mask[0]=='/' || !shape.load(e)) { say(L"遮罩需要带有效透明通道的 RGBA PNG，路径相对于资源目录。");return false; }
            }
            if (e.pathSeconds && (layer->_fireArea.fAreaType!=fireAreaType::lines ||
                layer->_fireArea.linePoints.size()<2)) {say(L"请先在线段发射区域设置至少两个路径点。");return false;}
            layer->fx=e;
        }
        ParticleRenderer::setBudget(int(limit));ParticleRenderer::setQuality(q);
        staged=false; restart(); ui->commitEdit();say(L"已应用。全局上限和品质仅对本次预览有效。");return true;
    }
    void restart() {
        seek=-1;births=hits=deaths=0;
        emitter->resetSystem();emitter->previewPaused=false;
    }
    void drop(HDROP data) {
        wchar_t path[MAX_PATH]={};
        UINT n=DragQueryFileW(data,0,path,MAX_PATH);
        DragFinish(data);
        auto f=ui->nowEditingSignalPar;
        if (!f || !finish() || n>=MAX_PATH || n<5 || _wcsicmp(path+n-4,L".png")) return;
        const wchar_t* base=wcsrchr(path,L'\\');
        if (!base) return;
        std::string name=narrow(base+1);
        std::string dest="texture/"+name;
        if (GetFileAttributesW(toWide(dest).c_str())!=INVALID_FILE_ATTRIBUTES) {
            if (MessageBoxW(host,L"同名贴图已存在，使用项目中的贴图吗？",L"PNG",MB_YESNO)!=IDYES) return;
        } else if (!CopyFileW(path,toWide(dest).c_str(),TRUE)) {say(L"贴图复制失败");return;}
        if (!Director::getInstance()->getTextureCache()->addImage(dest)) {say(L"贴图读取失败");return;}
        if (std::find(ui->texNames.begin(),ui->texNames.end(),name)==ui->texNames.end()) {
            ui->texNames.push_back(name);
            ui->textureList->addLabelDynamic(LabelTTF::create(name,"Arial",22));
        }
        f->_texName=dest;
        ui->initSingleParUi();restart();ui->commitEdit();
    }
    void action(int id) {
        if (id==21) {
            adaptive=SendDlgItemMessageW(panel,21,BM_GETCHECK,0,0)==BST_CHECKED;
            if (!adaptive) {ParticleRenderer::setQuality(1); refresh=true;number(quality,1);refresh=false;}
            return;
        }
        if (id==17) {apply();return;}
        if (id==16) {showValues(Effects());staged=true;return;}
        if (id==13) {
            wchar_t term[64];GetWindowTextW(search,term,64);
            size_t n;auto fields=effectFields(n);
            for (size_t i=0;i<n;++i) if (wcsstr(names95[i],term) || wcsstr(toWide(fields[i].key).c_str(),term)) {
                SetFocus(values[i]);SendMessageW(values[i],EM_SETSEL,0,-1);say(names95[i]);return;
            }
            say(L"未找到扩展参数，请输入中文或字段名。");return;
        }
        if (!finish()) return;
        auto f=ui->nowEditingSignalPar;
        if (id==1) {seek=-1;emitter->previewPaused=!emitter->previewPaused;}
        if (id==2) restart();
        if (id==3) {seek=-1;emitter->previewPaused=true;emitter->stepPreview(1.f/60);}
        if (id>=4 && id<=7) emitter->previewSpeed=float(1<<(id-4))*.25f;
        if (id==8 && f) {
            m_rapidjson::Document doc;
            doc.SetObject();
            f->writeJsonData(doc,doc.GetAllocator());
            m_rapidjson::StringBuffer buf;
            m_rapidjson::Writer<m_rapidjson::StringBuffer> writer(buf);
            doc.Accept(writer); copied=buf.GetString();say(L"已复制。可切换到另一个特效，再粘贴为新层。");
        }
        if (id==9 && !copied.empty()) {
            m_rapidjson::Document doc;doc.Parse<0>(copied.c_str());
            if (doc.HasParseError() || !doc.IsObject()) return;
            doc.RemoveMember("id");
            auto added=emitter->addOneFirePro(-1,parType::render,"");
            added->readJsonData(doc);
            ui->nowEditingSignalPar=added;
            ui->clearMoreParPanel();ui->initMoreParPanel();ui->initSingleParUi();
            if (emitter->runningLayer) emitter->addRender();
            restart();ui->commitEdit();sync();
        }
        if (id>=10 && id<=12 && f) {
            for (auto layer:*emitter->fireProVec) {
                if (id==10) layer->muted=layer!=f;
                if (id==11 && layer==f) layer->muted=!layer->muted;
                if (id==12) layer->muted=false;
            }
            restart();say(L"独显和隐藏仅影响预览。");
        }
        if ((id==14 || id==15) && f) {
            const char* key=id==14?"alphaOfLife":"sizeOfLife";
            emitter->setFirePro_varietyValue_clear(f->_id,key);
            emitter->setFirePro_varietyValue_pushCurveValue(f->_id,key,0,0,0);
            emitter->setFirePro_varietyValue_pushCurveValue(f->_id,key,40,id==14?255.f:64.f,0);
            emitter->setFirePro_varietyValue_pushCurveValue(f->_id,key,100,0,0);
            ui->initSingleParUi(); restart();ui->commitEdit();say(L"曲线已应用，可撤销。");
        }
        if (id==18) ui->saveDocument();
        if (id==19) ShellExecuteW(panel,L"open",L"particle-gallery.html",nullptr,nullptr,SW_SHOWNORMAL);
        if (id==20) ui->stepHistory(false);
    }
public:
    EditorTools(ParticleUiView* view):ui(view),emitter(view->singlePar) {
        host=static_cast<GLViewImpl*>(Director::getInstance()->getOpenGLView())->getWin32Window();
        emitter->monitor=true;
        SetPropW(host,L"WssInspector",this);
        previous=(WNDPROC)SetWindowLongPtrW(host,GWLP_WNDPROC,(LONG_PTR)hostProc);
        AppendMenuW(GetSystemMenu(host,FALSE),MF_STRING,0x1F00,L"粒子工具    F2");
        DragAcceptFiles(host,TRUE);
    }
    ~EditorTools() {
        if (IsWindow(host) && GetPropW(host,L"WssInspector")==this) {
            SetWindowLongPtrW(host,GWLP_WNDPROC,(LONG_PTR)previous);
            RemovePropW(host,L"WssInspector");
            DeleteMenu(GetSystemMenu(host,FALSE),0x1F00,MF_BYCOMMAND);
            DragAcceptFiles(host,FALSE);
        }
        if (IsWindow(panel)) DestroyWindow(panel);
        if (font) DeleteObject(font);
    }
    bool finish() {return !staged || apply();}
    void toggle() {
        if (!panel) create();
        if (IsWindowVisible(panel)) {
            if (finish()) ShowWindow(panel,SW_HIDE);
        } else {sync();ShowWindow(panel,SW_SHOWNORMAL);}
    }
    void sync() {
        seek=-1; births=hits=deaths=0;
        if (!panel) return;
        auto f=ui->nowEditingSignalPar;
        bound=f ? f->_id : -1;
        showValues(f?f->fx:Effects());
        staged=false;
        for(auto h:values) EnableWindow(h,f && f->_parType==parType::render);
        EnableWindow(mask,f && f->_parType==parType::render);
        wchar_t text[128];swprintf_s(text,L"粒子工具  ·  层 %d  ·  F2",bound);SetWindowTextW(panel,text);
    }
    void tick(float dt) {
        if (seek>=0) {
            if (emitter->previewTime*60>seek+.5f) emitter->resetSystem();
            // Keep the window responsive when scrubbing expensive effects.
            for (int i=0;i<4 && emitter->previewTime*60<seek-.5f;++i) emitter->stepPreview(1.f/60);
            if (emitter->previewTime*60>=seek-.5f) seek=-1;
        }
        if (emitter->eventQueue) {
            for (const auto& e:emitter->eventQueue->pending) {
                if (e.kind==ParticleEvent::Birth) ++births;
                else if (e.kind==ParticleEvent::Death) ++deaths;
                else ++hits;
            }
            emitter->eventQueue->pending.clear();
        }
        if (adaptive && !emitter->previewPaused) ParticleRenderer::adaptQuality(dt);
        ++frames;
        elapsed+=dt;
        if (elapsed<.2f) return;
        float fps=frames/elapsed;
        frames=0;elapsed=0;
        std::string title=std::string(ui->dirty || staged ? "* " : "")+ui->nowFileName+
            "    |    F2   Particle Tools    |    WS-ParticleSystem";
        if (title!=lastTitle) {SetWindowTextW(host,toWide(title).c_str());lastTitle=title;}
        if (!panel || !IsWindowVisible(panel)) return;
        auto f=ui->nowEditingSignalPar;
        if ((f?f->_id:-1)!=bound) { if (staged && !apply()) return; sync(); }
        if (adaptive && !staged) {refresh=true;number(quality,ParticleRenderer::quality);refresh=false;}
        unsigned live=0,slots=0,batches=0,bytes=0,gpu=0,luts=0;
        if (emitter->fireProVec) for (auto layer:*emitter->fireProVec) {
            auto group=emitter->getChildrenParById(layer->_id);
            if (!group || !group->_renderer) continue;
            auto r=group->_renderer;
            live+=r->getParticleCount();slots+=r->getTotalParticles();
            bytes+=r->reservedBytes();gpu+=r->usingInstances();luts+=r->gpuLookup();
            if (r->submitted() && !r->muted && !r->outside()) ++batches;
        }
        wchar_t text[320];
        swprintf_s(text,L"%.1f FPS   %.2fs  %.2f×  %s  粒子 %u/%u\n更新 %.2fms  层 %u  DC %d  GPU %u  LUT %u  %.2f MiB\n出生 %u   碰撞 %u   死亡 %u   丢弃 %u",
            fps,emitter->previewTime,emitter->previewSpeed,emitter->previewPaused?L"暂停":L"播放",live,slots,emitter->updateMs,
            batches,int(Director::getInstance()->getRenderer()->getDrawnBatches()),gpu,luts,bytes/1048576.f,births,hits,deaths,emitter->eventQueue?emitter->eventQueue->dropped:0);
        SetWindowTextW(stats,text);
        if (seek<0) SetScrollPos(track,SB_CTL,int((std::min)(30.f,emitter->previewTime)*60),TRUE);
    }
};

void ParticleUiView::installTools() {
    if (tools) return;
    tools=new EditorTools(this);
    if (recover(nowFileName)) return;
    for (const auto& file:fileNames) if ("json/"+file!=nowFileName && recover("json/"+file)) {
        jsonFileList->setSelectedIndexByString(file); break;
    }
}
void ParticleUiView::removeTools() {delete tools;tools=nullptr;}
void ParticleUiView::syncTools() {if (tools) tools->sync();}
void ParticleUiView::tickTools(float dt) {if (tools) tools->tick(dt);}
void ParticleUiView::toggleTools() {if (tools) tools->toggle();}
void ParticleUiView::onEnter() { Layer::onEnter();installTools(); }
void ParticleUiView::onExit() {removeTools(); Layer::onExit();}
