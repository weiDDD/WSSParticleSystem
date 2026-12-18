#pragma once
#ifndef __FILE_CENTER_H__
#define __FILE_CENTER_H__

#include "cocos2d.h"
#include <memory>
#include "mjson/rapidjson.h"
#include "mjson/document.h"
#include "mjson/writer.h"
#include "mjson/stringbuffer.h"

#include "ParticleEmitter.h"

using namespace m_rapidjson;
using namespace pp;

class FileCenter {
public:
	static FileCenter* instance;
	static FileCenter* getInstance();
	bool writeJsonData(std::string fileName , pp::ParticleEmitter* fireData);
	m_rapidjson::Document& readJsonData(std::string fileName);

    static bool serialize(pp::ParticleEmitter* emitter, std::string& text);
    static bool validate(const m_rapidjson::Value& data);
    void invalidate(const std::string& path);
private:
    typedef std::shared_ptr<m_rapidjson::Document> Entry;
    std::map<std::string, Entry> cache;
    m_rapidjson::Document invalid;
};



#endif // !__FILE_CENTER_H__
