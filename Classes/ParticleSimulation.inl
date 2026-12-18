// Included by ParticleRenderer.cpp. All distances use emitter-local pixels.
namespace PRender {
namespace {
std::vector<ParticleRenderer*>& activeRenderers() {
    static std::vector<ParticleRenderer*> renderers;
    return renderers;
}
}
int ParticleRenderer::budget=0;
float ParticleRenderer::quality=1;

void ParticleRenderer::adaptQuality(float dt,float targetFPS) {
    if (!(dt>0 && dt<.5f && targetFPS>0)) return;
    static int frames=0;
    static float seconds=0;
    ++frames;seconds+=dt;
    if (seconds<1.f) return;
    float rate=frames/seconds;
    if (rate<targetFPS*.85f) quality=(std::max)(.25f,quality-.1f);
    else if (rate>targetFPS*.97f) quality=(std::min)(1.f,quality+.05f);
    seconds=0;frames=0;
}

int ParticleRenderer::limit(int requested) const {
    if (!budget) return requested;
    int free=budget, share=budget;
    // Reserve slots for higher priorities. Already living particles expire naturally.
    for (auto other:activeRenderers()) if (other!=this && (other->_emitter || other->getParent())) {
        free-=other->_particleCount;
        if (free<=0) return _particleCount;
        if (other->_emitter && !other->muted && other->fx.priority>fx.priority) {
            auto layer=other->_emitter->getFireProById(other->layerId);
            if (layer && layer->_isActive && layer->_emissionRate>0 && !other->outside()) {
                float life=layer->_life.constValue;
                if (layer->_life.pType==emitterPropertyType::randBetweenTwoConst)
                    life=.5f*(layer->_life.randConst1+layer->_life.randConst2);
                if (life<=0) life=1;
                const float demand=ceilf(layer->_emissionRate*life*other->fx.lod);
                int need=int((std::min)(float(10000000),demand));
                share-=(std::min)(share,(std::min)(other->_totalParticles,
                    (std::max)(other->_particleCount,need)));
            }
        }
    }
    return (std::max)(_particleCount,(std::min)(requested,(std::min)(free,share)));
}
bool ParticleRenderer::outside() const {
    if (!fx.cullRadius || !_emitter) return false;
    Vec2 origin=_emitter->convertToWorldSpace(Vec2::ZERO);
    auto director=Director::getInstance();
    origin-=director->getVisibleOrigin();
    auto size=director->getVisibleSize();
    return origin.x < -fx.cullRadius || origin.y < -fx.cullRadius ||
        origin.x>size.width+fx.cullRadius || origin.y>size.height+fx.cullRadius;
}
size_t ParticleRenderer::reservedBytes() const {
    return _allocatedParticles*(sizeof(particleProperty)+sizeof(int)+sizeof(V3F_C4B_T2F_Quad))+
        (std::min)(_allocatedParticles,kIndexLimit)*6*sizeof(GLushort)+instances.capacity()*sizeof(Instance);
}

bool SpawnShape::load(const Effects& fx) {
    if (tried) return !maskPoints.empty();
    tried=true;
    Image image;
    if (fx.mask.empty() || !image.initWithImageFile(fx.mask) ||
        image.getRenderFormat()!=Texture2D::PixelFormat::RGBA8888) return false;
    int w=image.getWidth(), h=image.getHeight();
    if (w<=0 || h<=0 || w>8192 || h>8192 || image.getDataLen()<w*h*4) return false;
    auto bytes=image.getData();
    int step=(std::max)(1,((std::max)(w,h)+511)/512);
    for (int y=0;y<h;y+=step) for (int x=0;x<w;x+=step)
        if (bytes[(y*w+x)*4+3]>=fx.cutoff)
            maskPoints.emplace_back((x+.5f-w*.5f)*fx.maskScale,(h*.5f-y-.5f)*fx.maskScale);
    return !maskPoints.empty();
}

namespace {
float hashNoise(int x,int y) {
    unsigned h=unsigned(x)*374761393u+unsigned(y)*668265263u;
    h=(h^(h>>13))*1274126177u;
    return float((h^(h>>16))&65535)/32767.5f-1;
}
float noise2(float x,float y) {
    int i=int(floorf(x)), j=int(floorf(y));
    x-=i; y-=j;
    x=x*x*(3-2*x); y=y*y*(3-2*y);
    return (1-y)*((1-x)*hashNoise(i,j)+x*hashNoise(i+1,j))+
        y*((1-x)*hashNoise(i,j+1)+x*hashNoise(i+1,j+1));
}
bool applyForces(particleProperty& p,const Effects& fx,float dt) {
    float ax=0,ay=0;
    if (fx.attraction || fx.vortex) {
        float dx=fx.targetX-p.pos.x,dy=fx.targetY-p.pos.y;
        float inv=1.f/sqrtf(64.f+dx*dx+dy*dy);
        ax=(fx.attraction*dx+fx.vortex*dy)*inv;
        ay=(fx.attraction*dy-fx.vortex*dx)*inv;
    }
    if (fx.noise) {
        float t=(p.live-p.timeToLive)*fx.frequency;
        float x=p.pos.x*.02f+t, y=p.pos.y*.02f-t;
        ax+=fx.noise*noise2(x,y);
        ay+=fx.noise*noise2(y+42,x+17);
    }
    p.gravitySpeedX+=ax*dt; p.gravitySpeedY+=ay*dt;
    p.pos.x+=ax*dt*dt; p.pos.y+=ay*dt*dt;
    if (fx.bounce && p.pos.y<fx.floorY) {
        p.pos.y=fx.floorY;
        float vy=p.gravitySpeedY+p.speedY;
        if (vy<0) {
            p.gravitySpeedY=-p.speedY-vy*fx.bounce;
            return true;
        }
    }
    return false;
}
}
// Simulation has no draw commands, GL state or scene dependencies.
// When straight flight is delegated, retain the elapsed time so switching
// back to CPU evaluation preserves position without integrating twice.
bool advanceParticle(particleProperty& p,float dt,bool allowFlight,bool forceFrame,
                     const Effects& fx,EventQueue* events,int layerId) {
    p.timeToLive-=dt;
    if (p.timeToLive<=0) {
        if (events) events->push(ParticleEvent::Death,layerId,p.pos);
        return false;
    }
    if (allowFlight && !forceFrame && !events && p.speed.pType == particlePropertyType::constValue &&
        p.moveAngle.pType == particlePropertyType::constValue && !p.acc.samples &&
        !p.angleSpeed.samples && !p.gravityX.samples && !p.gravityY.samples &&
        !p.acc.constValue && !p.angleSpeed.constValue && !p.gravityX.constValue && !p.gravityY.constValue) {
        if (!p.gpuTime) {
            p.speedX = p.speed.constValue * mCos(p.moveAngle.constValue);
            p.speedY = p.speed.constValue * mSin(p.moveAngle.constValue);
        }
        p.gpuTime += dt;
    } else {
        if (p.gpuTime) {
            p.pos += Vec2(p.speedX,p.speedY)*p.gpuTime;
            p.gpuTime = 0;
        }
        UpdateHelper::instance->updateParticleMove(p,dt);
        if (forceFrame && applyForces(p,fx,dt) && events)
            events->push(ParticleEvent::Collision,layerId,p.pos);
    }
    return true;
}
}
