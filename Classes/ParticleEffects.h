#pragma once
#include "cocos2d.h"
#include <memory>

// One copy per layer. No extra fields or allocations on legacy particles.
namespace PRender {
struct Effects {
    float noise=0, frequency=2, attraction=0, vortex=0, targetX=0, targetY=0;
    float bounce=0, floorY=-180, columns=1, rows=1, fps=12, pathSeconds=0;
    float maskScale=1, cutoff=128, events=0, priority=0, lod=1, cullRadius=0, gpuCurve=0;
    std::string mask;
    bool motion() const { return noise || attraction || vortex || bounce; }
    bool sheet() const { return columns*rows>1; }
};
struct Field {
    const char* key;
    float Effects::*member;
    float low,high;
    bool integer;
};
inline const Field* effectFields(size_t& count) {
    static const Field fields[]={
        {"noise",&Effects::noise,0,10000,false},{"frequency",&Effects::frequency,0,100,false},
        {"attraction",&Effects::attraction,-10000,10000,false},{"vortex",&Effects::vortex,-10000,10000,false},
        {"targetX",&Effects::targetX,-100000,100000,false},{"targetY",&Effects::targetY,-100000,100000,false},
        {"bounce",&Effects::bounce,0,1,false},{"floorY",&Effects::floorY,-100000,100000,false},
        {"columns",&Effects::columns,1,256,true},{"rows",&Effects::rows,1,256,true},
        {"fps",&Effects::fps,0,240,false},{"pathSeconds",&Effects::pathSeconds,0,3600,false},
        {"maskScale",&Effects::maskScale,0.001f,1000,false},{"cutoff",&Effects::cutoff,1,255,true},
        {"events",&Effects::events,0,1,true},{"priority",&Effects::priority,0,3,true},
        {"lod",&Effects::lod,0,1,false},{"cullRadius",&Effects::cullRadius,0,100000,false},
        {"gpuCurve",&Effects::gpuCurve,0,1,true}
    };
    count=sizeof(fields)/sizeof(Field);
    return fields;
}
struct ParticleEvent {
    enum Kind { Birth, Collision, Death };
    Kind kind;
    int layer;
    cocos2d::Vec2 position;
};
struct EventQueue {
    std::vector<ParticleEvent> pending;
    unsigned dropped=0;
    void push(ParticleEvent::Kind kind,int layer,const cocos2d::Vec2& at) {
        if (pending.size()>=1024) { ++dropped; return; }
        ParticleEvent event={kind,layer,at};
        pending.push_back(event);
    }
};
struct SpawnShape {
    std::vector<cocos2d::Vec2> maskPoints;
    float phase=0;
    bool tried=false;
    void reset() { tried=false; phase=0; maskPoints.clear(); }
    bool load(const Effects& fx);
};
}
