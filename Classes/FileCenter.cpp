#include "FileCenter.h"
#include <cstdio>
#include <set>
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include <windows.h>
#endif

FileCenter* FileCenter::instance = nullptr;
FileCenter* FileCenter::getInstance() {
    static FileCenter center;
    instance = &center;
    return instance;
}

bool FileCenter::serialize(pp::ParticleEmitter* emitter, std::string& text) {
    m_rapidjson::Document data;
    data.SetArray();
    if (emitter && (!emitter->fireProVec || !emitter->writeJsonData(data, data.GetAllocator())))
        return false;
    StringBuffer buffer;
    m_rapidjson::Writer<StringBuffer> writer(buffer);
    data.Accept(writer);
    text.assign(buffer.GetString());
    return true;
}

bool FileCenter::writeJsonData(std::string name, pp::ParticleEmitter* emitter) {
    std::string text;
    if (name.empty() || !serialize(emitter, text)) return false;
    m_rapidjson::Document check;
    check.Parse<0>(text.c_str());
    if (check.HasParseError() || !validate(check)) return false;
    // Legacy arrays stay readable by existing games. Only extended layers need v2.
    for (unsigned i=0;i<check.Size();++i) if (check[i].HasMember("effects")) {
        text=std::string("{\"version\":2,\"emitters\":")+text+"}";
        break;
    }
    // The editor writes on the main thread. Keep the old file until close succeeds.
    const std::string tmp = name + ".tmp";
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, nullptr, 0);
    if (len <= 1) return false;
    std::wstring filePath(len, L'\0');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, name.c_str(), -1, &filePath[0], len);
    filePath.resize(len-1);
    std::wstring tempPath = filePath + L".tmp";
    FILE* file = _wfopen(tempPath.c_str(), L"wb");
#else
    FILE* file = fopen(tmp.c_str(), "wb");
#endif
    if (!file) return false;
    bool ok = fwrite(text.data(), 1, text.size(), file) == text.size();
    if (fclose(file) != 0) ok = false;
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    ok = ok && MoveFileExW(tempPath.c_str(), filePath.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!ok) DeleteFileW(tempPath.c_str());
#else
    ok = ok && rename(tmp.c_str(), name.c_str()) == 0;
    if (!ok) remove(tmp.c_str());
#endif
    if (ok) invalidate(name);
    return ok;
}

namespace {
typedef m_rapidjson::Value Json;
bool number(const Json& obj, const char* key) {
    return obj.IsObject() && obj.HasMember(key) && obj[key].IsNumber();
}
bool rgb(const Json& v) { return number(v,"r") && number(v,"g") && number(v,"b"); }
bool xy(const Json& v) { return number(v,"x") && number(v,"y"); }
bool property(const Json& v, bool color) {
    if (!v.IsObject() || !v.HasMember("pType") || !v["pType"].IsString()) return false;
    std::string type = v["pType"].GetString();
    if (type == "oneConstant")
        return color ? v.HasMember("constColor") && rgb(v["constColor"]) : number(v,"constValue");
    if (type == "randBetweenTwoConst")
        return color ? v.HasMember("randColor1") && rgb(v["randColor1"]) && v.HasMember("randColor2") && rgb(v["randColor2"])
                     : number(v,"randConst1") && number(v,"randConst2");
    bool curve = type == "curve";
    if (!curve && type != "moreConstant") return type == "none";
    const char* key = curve ? (color ? "curveColors" : "curvePoints") : (color ? "constColors" : "constValues");
    if (!v.HasMember(key) || !v[key].IsArray()) return false;
    const Json& arr = v[key];
    if (curve && arr.Size() > MAX_CURVE_NUM) return false;
    for (unsigned i=0; i<arr.Size(); ++i) {
        const Json& p = arr[i];
        if (!curve) {
            if (color ? !rgb(p) : !p.IsNumber()) return false;
        } else if (!number(p,"x")) return false;
        else if (color) {
            if (!p.HasMember("colorY") || !rgb(p["colorY"]) || !p.HasMember("colorRand")
                || !xy(p["colorRand"]) || !number(p["colorRand"],"z")) return false;
        } else if (!number(p,"y") || !number(p,"z")) return false;
    }
    return true;
}
bool area(const Json& v) {
    if (!v.IsObject() || !v.HasMember("fAreaType") || !v["fAreaType"].IsString()) return false;
    if ((v.HasMember("edgeFireWidth") && !number(v,"edgeFireWidth")) ||
        (v.HasMember("isEdgeFire") && !v["isEdgeFire"].IsBool())) return false;
    std::string type = v["fAreaType"].GetString();
    if (type=="circle") return number(v,"inCircleRadius") && number(v,"outCircleRadius");
    if (type=="rect") {
        for (auto k : {"inRect","outRect"})
            if (!v.HasMember(k) || !number(v[k],"width") || !number(v[k],"height")) return false;
        return true;
    }
    if (type!="polygon" && type!="lines") return false;
    const char* key = type=="polygon" ? "polygonPoints" : "linePoints";
    if (!v.HasMember(key) || !v[key].IsArray()) return false;
    for (unsigned i=0; i<v[key].Size(); ++i) if (!xy(v[key][i])) return false;
    return true;
}
}

bool FileCenter::validate(const m_rapidjson::Value& data) {
    if (!data.IsArray()) return false;
    std::set<int> ids;
    for (unsigned i=0; i<data.Size(); ++i) {
        const Json& v=data[i];
        if (!v.IsObject() || !v.HasMember("parType") || !v.HasMember("emitterFileName")) return false;
        for (auto k : {"parType","emitterFileName","texName","tagName","angleType","positionType","renderMode","shaderVsh","shaderFsh"})
            if (v.HasMember(k) && !v[k].IsString()) return false;
        std::string type=v["parType"].GetString();
        if (type!="render" && type!="emitter") return false;
        for (auto k : {"id","localZorder","sourceBlend","destBlend","maxParticleNum"})
            if (v.HasMember(k) && !v[k].IsInt()) return false;
        if (v.HasMember("id") && (v["id"].GetInt()==INT_MAX || !ids.insert(v["id"].GetInt()).second)) return false;
        if (v.HasMember("maxParticleNum") && v["maxParticleNum"].GetInt()<0) return false;
        for (auto k : {"emissionRate","duration","preFireDuration","delayTime"})
            if (v.HasMember(k) && !number(v,k)) return false;
        for (auto k : {"isLoop","isLockRotationToMoveAngle"})
            if (v.HasMember(k) && !v[k].IsBool()) return false;
        if (v.HasMember("effects")) {
            const Json& extras=v["effects"];
            if (!extras.IsObject()) return false;
            size_t n;
            auto fields=PRender::effectFields(n);
            for (size_t j=0;j<n;++j) {
                const auto& k=fields[j];
                if (!extras.HasMember(k.key)) continue;
                if (!number(extras,k.key)) return false;
                double x=extras[k.key].GetDouble();
                if (!(x>=k.low && x<=k.high) || (k.integer && x!=floor(x))) return false;
            }
            if (extras.HasMember("mask")) {
                if (!extras["mask"].IsString()) return false;
                std::string path=extras["mask"].GetString();
                if (path.find("..")!=std::string::npos || path.find_first_of(":\\")!=std::string::npos ||
                    (!path.empty() && path[0]=='/')) return false;
            }
        }
        if (v.HasMember("texAnchorPoint") && !xy(v["texAnchorPoint"])) return false;
        if (v.HasMember("fireArea") && !area(v["fireArea"])) return false;
        if (v.HasMember("tailPro")) {
            const Json& t=v["tailPro"];
            if (!t.IsObject() || (t.HasMember("isActive") && !t["isActive"].IsBool()) ||
                (t.HasMember("tailName") && !t["tailName"].IsString()) || (t.HasMember("color") && !rgb(t["color"]))) return false;
            for (auto k : {"fade","minSeg","stroke"}) if (t.HasMember(k) && !number(t,k)) return false;
        }
        for (auto k : {"life","startMoveSpeed","startMoveAcc","startMoveAngle","startMoveAngleSpeed",
                       "startGravityX","startGravityY","startSize","startRotation","startRotationSpeed",
                       "startSkewX","startSkewXSpeed","startSkewY","startSkewYSpeed","startAlpha",
                       "startColor","moveSpeedOfLife","moveAccOfLife","moveAngleOfLife","moveAngleSpeedOfLife",
                       "gravityXOfLife","gravityYOfLife","sizeOfLife","rotationOfLife","rotationSpeedOfLife",
                       "skewXOfLife","skewXSpeedOfLife","skewYOfLife","skewYSpeedOfLife","alphaOfLife",
                       "colorOfLife"})
            if (v.HasMember(k) && !property(v[k], !strcmp(k,"startColor") || !strcmp(k,"colorOfLife"))) return false;
    }
    return true;
}

void FileCenter::invalidate(const std::string& path) { cache.erase(path); }

m_rapidjson::Document& FileCenter::readJsonData(std::string name) {
    auto hit=cache.find(name);
    if (hit!=cache.end()) return *hit->second;
    std::string text=cocos2d::FileUtils::getInstance()->getStringFromFile(name);
    Entry doc(new m_rapidjson::Document);
    if (!text.empty()) doc->Parse<0>(text.c_str());
    if (!doc->HasParseError() && doc->IsObject() && doc->HasMember("version") &&
        (*doc)["version"].IsInt() && (*doc)["version"].GetInt()==2 &&
        doc->HasMember("emitters") && (*doc)["emitters"].IsArray()) {
        Json layers;
        layers=(*doc)["emitters"];
        static_cast<Json&>(*doc)=layers;
    }
    if (doc->HasParseError() || !validate(*doc)) {
        CCLOG("Invalid or missing particle file: %s", name.c_str());
        invalid.SetNull();
        return invalid;
    }
    // Callers consume the borrowed document immediately. Never cache a failed read.
    if (cache.size()>=128) cache.erase(cache.begin());
    cache[name]=doc;
    return *doc;
}
