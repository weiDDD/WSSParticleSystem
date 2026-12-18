#include "ParticleUiView.h"
#include "FileCenter.h"

namespace {
std::wstring toWide(const std::string& text) {
    int n=MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,nullptr,0);
    std::wstring w(n,L'\0');
    if (n) MultiByteToWideChar(CP_UTF8,0,text.c_str(),-1,&w[0],n);
    return w;
}
}

#include "ParticleTools.inl"

void ParticleUiView::installHistory() {
    auto keys = EventListenerKeyboard::create();
    typedef EventKeyboard::KeyCode Key;
    keys->onKeyPressed = [this](Key key, Event*) {
        if (key==Key::KEY_CTRL || key==Key::KEY_RIGHT_CTRL) ctrlDown=true;
        if (key==Key::KEY_SHIFT || key==Key::KEY_RIGHT_SHIFT) shiftDown=true;

        if (!ctrlDown || editingText) return;
        if (key==Key::KEY_Z) stepHistory(shiftDown);
        if (key==Key::KEY_Y) stepHistory(true);
        if (key==Key::KEY_S) saveDocument();
    };
    keys->onKeyReleased = [this](Key key, Event*) {
        if (key==Key::KEY_CTRL || key==Key::KEY_RIGHT_CTRL) ctrlDown=false;
        if (key==Key::KEY_SHIFT || key==Key::KEY_RIGHT_SHIFT) shiftDown=false;
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keys,this);
    auto touch = EventListenerTouchOneByOne::create();
    touch->setSwallowTouches(false);
    touch->onTouchBegan = [this](Touch*, Event*) {
        if (pendingEdit) commitEdit();
        return true;
    };
    touch->onTouchEnded = touch->onTouchCancelled = [this](Touch*, Event*) { pendingEdit=true; };
    // Observe release even if a widget swallows it. Remove the fixed listener on destruction.
    _eventDispatcher->addEventListenerWithFixedPriority(touch,-10);
    historyTouch=touch;
    markSaved();
}

void ParticleUiView::commitEdit() {
    pendingEdit=false;
    std::string text;
    if (!singlePar || !FileCenter::serialize(singlePar,text)) { dirty=true; return; }
    history.record(text,nowEditingSignalPar ? nowEditingSignalPar->_id : -1);
    dirty=text!=savedText;
    if (!dirty && !lastBackup.empty()) {
        DeleteFileW(toWide(recoveryPath).c_str());
        lastBackup.clear();
    }
}

void ParticleUiView::stepHistory(bool redo) {
    if (tools && !tools->finish()) return;
    commitEdit();
    const EditorHistory::State* state=history.step(redo);
    if (!state) return;
    m_rapidjson::Document doc;
    doc.Parse<0>(state->json.c_str());
    if (doc.HasParseError() || !FileCenter::validate(doc)) {
        history.step(!redo);
        return;
    }
    restoreDocument(doc,state->selection);
    dirty=state->json!=savedText;
    if (!dirty) commitEdit();
    syncTools();
}

void ParticleUiView::restoreDocument(m_rapidjson::Document& doc,int selected) {
    hideDiyFireAreaPoint();
    isDiyEditPolygonOrLines=false;
    isStartDeleteDiyFireAreaPointBtn=isStartDeleteFireStartCurvePointBtn=false;
    isStartDeleteParLifeCurvePointBtn=isStartDeleteFireStartCurveColorBtn=isStartDeleteParLifeCurveColorBtn=false;
    hideFireStartProValuePanel();
    hideParLifeProValuePanel();
    setTailProPanelVisible(false);
    setFireProLayerVisible(false);
    isSingleModeFireProLayerOpen=false;
    nowEditingEmitterColorValue=nullptr;
    nowEditingColorPoint=nullptr;
    nowEditingSignalPar=nullptr;
    clearMoreParPanel();
    pp::ParticleEmitter::fireProId=1;
    singlePar->readJsonData(doc);
    nowEditingSignalPar=singlePar->getFireProById(selected);
    if (!nowEditingSignalPar) nowEditingSignalPar=singlePar->getFirstFirePro();
    initMoreParPanel();
    singlePar->resetSystem();
    if (nowEditingSignalPar) initSingleParUi();
    pendingEdit=false;
}

bool ParticleUiView::openDocument(const std::string& path) {
    auto files=FileCenter::getInstance();
    files->invalidate(path);
    auto& doc=files->readJsonData(path);
    if (!doc.IsArray()) {
        cocos2d::MessageBox(path.c_str(),"Cannot open particle file");
        return false;
    }
    if (!lastBackup.empty()) DeleteFileW(toWide(recoveryPath).c_str());
    singlePar->previewPaused=false;
    nowFileName=path;
    singlePar->setResourceFolder(path.substr(0,path.find_last_of("/\\")+1));
    restoreDocument(doc,-1);
    history.reset();
    markSaved();
    syncTools();
    return true;
}

void ParticleUiView::markSaved() {
    recoveryPath=nowFileName.empty() ? "untitled.recover" : nowFileName+".recover";
    backupClock=0;
    lastBackup.clear();
    FileCenter::serialize(singlePar,savedText);
    commitEdit();
}

bool ParticleUiView::saveDocument() {
    if (tools && !tools->finish()) return false;
    commitEdit();
    if (nowFileName.empty()) { showAddFilePanel(); return false; }
    if (!FileCenter::getInstance()->writeJsonData(nowFileName,singlePar)) {
        cocos2d::MessageBox(nowFileName.c_str(),"Save failed - check path and permissions");
        return false;
    }
    if (!recoveryPath.empty()) DeleteFileW(toWide(recoveryPath).c_str());
    markSaved();
    return true;
}

bool ParticleUiView::confirmSwitch() {
    if (tools && !tools->finish()) return false;
    commitEdit();
    if (!dirty) return true;
    int choice=MessageBoxW(GetActiveWindow(),L"\u4fdd\u5b58\u5f53\u524d\u7279\u6548\u7684\u4fee\u6539\u5417\uff1f",
        toWide(nowFileName).c_str(),MB_YESNOCANCEL|MB_ICONQUESTION|MB_DEFBUTTON1);
    return choice==IDNO || (choice==IDYES && saveDocument());
}

bool ParticleUiView::switchDocument(const std::string& path) {
    if (!confirmSwitch() || !openDocument(path)) return false;
    recover(path);
    return true;
}

void ParticleUiView::autosave(float dt) {
    if (!dirty || editingText || (backupClock+=dt)<15) return;
    backupClock=0;
    std::string state;
    if (!FileCenter::serialize(singlePar,state) || state==lastBackup) return;
    if (FileCenter::getInstance()->writeJsonData(recoveryPath,singlePar)) lastBackup=state;
    else CCLOG("Autosave failed: %s",recoveryPath.c_str());
}

bool ParticleUiView::recover(const std::string& path) {
    std::string backup=path.empty()?"untitled.recover":path+".recover";
    if (GetFileAttributesW(toWide(backup).c_str())==INVALID_FILE_ATTRIBUTES) return false;
    auto files=FileCenter::getInstance();
    files->invalidate(backup);
    auto& state=files->readJsonData(backup);
    if (!state.IsArray()) return false;
    if (MessageBoxW(GetActiveWindow(),L"\u53d1\u73b0\u672a\u4fdd\u5b58\u526f\u672c\uff0c\u6062\u590d\u5230\u7f16\u8f91\u5668\u5417\uff1f",
                    toWide(backup).c_str(),MB_YESNO|MB_ICONQUESTION)!=IDYES) return false;
    if (path!=nowFileName && !openDocument(path)) return false;
    files->invalidate(backup);
    auto& restored=files->readJsonData(backup);
    if (!restored.IsArray()) return false;
    restoreDocument(restored,-1);
    commitEdit();
    FileCenter::serialize(singlePar,lastBackup);
    syncTools();
    return true;
}

namespace {
std::vector<std::string> listAssets(const wchar_t* pattern) {
    std::vector<std::string> names;
    WIN32_FIND_DATAW item;
    HANDLE files=FindFirstFileW(pattern,&item);
    if (files==INVALID_HANDLE_VALUE) return names;
    do {
        if (item.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char utf8[4*MAX_PATH];
        if (WideCharToMultiByte(CP_UTF8,0,item.cFileName,-1,utf8,sizeof(utf8),nullptr,nullptr))
            names.push_back(utf8);
    } while (FindNextFileW(files,&item));
    FindClose(files);
    return names;
}
}
std::vector<std::string> ParticleUiView::getPngFileName() { return listAssets(L"texture\\*.png"); }
std::vector<std::string> ParticleUiView::getJsonFileName() { return listAssets(L"json\\*.par"); }
std::vector<std::string> ParticleUiView::getRefSpriteName() { return listAssets(L"refSprite\\*.png"); }
std::vector<std::string> ParticleUiView::getTailSpriteName() { return listAssets(L"tail\\*.png"); }
std::vector<std::string> ParticleUiView::getShaderName() { return listAssets(L"shader\\*.vsh"); }
