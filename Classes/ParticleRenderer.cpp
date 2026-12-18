#include "ParticleRenderer.h"
#include "ParticleEmitter.h"
#include "UpdateHelper.h"
#include "ParticleInstances.inl"
using namespace pp;

#define mSin(x) UpdateHelper::getSinCacheValue(x)
#define mCos(x) UpdateHelper::getCosCacheValue(x)

//#define mSin(x) sinf(x / 180 * P_PI)
//#define mCos(x) cosf(x / 180 * P_PI)

#define eps 1e-10

namespace {
const int kIndexLimit = 65536 / 4;
float wrapTime(float t, float first, float last) {
    t = clampf(t, 0, 100);
    return t > last && last > first ? first + fmodf(t-last, last-first) : t;
}
}

#include "ParticleSimulation.inl"

float particleVarietyValue::getParticleVarietyValue(float t) {
    if (pType != particlePropertyType::curve) return constValue;
    const Samples* keys = samples.get();
    const size_t n = keys ? keys->count : 0;
    if (!n) return constValue;
    const auto* v = keys->points;
    if (t < 0 || t > 100 || t > v[n-1].x) t = wrapTime(t, v[0].x, v[n-1].x);
    if (t < v[0].x) return constValue;
    for (size_t i=1; i<n; ++i)
        if (t < v[i].x) return v[i-1].y + (t-v[i-1].x)*v[i].slope + offset;
    return v[n-1].y + offset;
}

Color3B particleColorValue::getParticleVarietyValue(float t) {
    if (pType != particlePropertyType::curve) return constColor;
    const ColorSamples* keys = samples.get();
    const size_t n = keys ? keys->count : 0;
    if (!n) return constColor;
    const auto* v = keys->points;
    if (t < 0 || t > 100 || t > v[n-1].x) t = wrapTime(t, v[0].x, v[n-1].x);
    if (t < v[0].x) return constColor;
    for (size_t i=1; i<n; ++i) {
        if (t >= v[i].x || v[i].x <= v[i-1].x) continue;
        const Color3B& a=v[i-1].color;
        const Color3B& b=v[i].color;
        float k=(t-v[i-1].x)/(v[i].x-v[i-1].x);
        return Color3B(a.r+k*(b.r-a.r),a.g+k*(b.g-a.g),a.b+k*(b.b-a.b));
    }
    return v[n-1].color;
}

int ParticleRenderer::maxCacheSize = 32;
int ParticleRenderer::cacheSize = 0;
std::vector<ParticleRenderer*> ParticleRenderer::renderCache(maxCacheSize, nullptr);

ParticleRenderer* ParticleRenderer::popRenderFromCache(int totalParticles) {
    if (!cacheSize) return nullptr;
	for (int i = 0; i < ParticleRenderer::cacheSize; i++) {
		auto render = ParticleRenderer::renderCache[i];
		if (render->getAllocatedParticles() == totalParticles) {
			ParticleRenderer::renderCache[i] = ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1];
			ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1] = nullptr;
			--ParticleRenderer::cacheSize;
			return render;
		}
	}
	// 不行再找大于的(最小的)
	int minNum = 10000000;
	int minIdx = -1;
	for (int i = 0; i < ParticleRenderer::cacheSize; i++) {
		auto render = ParticleRenderer::renderCache[i];
		if (render->getAllocatedParticles() > totalParticles && render->getAllocatedParticles() < minNum) {
			minNum = render->getAllocatedParticles();
			minIdx = i;
			//return render;
		}
	}

	if (minIdx >= 0) {
		auto render = ParticleRenderer::renderCache[minIdx];
		ParticleRenderer::renderCache[minIdx] = ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1];
		ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1] = nullptr;
		--ParticleRenderer::cacheSize;
		return render;
	}

	auto render = ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1];
	ParticleRenderer::renderCache[ParticleRenderer::cacheSize - 1] = nullptr;
	--ParticleRenderer::cacheSize;
	return render;
}

ParticleRenderer::ParticleRenderer() 
: _blendFunc(BlendFunc::ALPHA_PREMULTIPLIED)
, _texture(nullptr)
, texture(nullptr)
, _particles(nullptr)
, _opacityModifyRGB(false)
, _quads(nullptr)
, _indices(nullptr)
, _particleIdxList(nullptr)

, _totalParticles(0)
, _allocatedParticles(0)
, _particleCount(0)
, _particleIdx(0)
, _isAutoRemoveOnFinish(false)
, _emitterPos(Vec2(0,0))
, _emitter(nullptr)
, _emitterAngle(0)
, _emitterScaleX(1.0)
, _emitterScaleY(1.0)
, _renderMode(renderMode::TRIANGLES)
, _isSetCacheTransform(false)
, _isSetShaderArg(false)
{
	activeRenderers().push_back(this);
    _positionType = positionType::RELATIVE;
	isFlowCircleRadius = false;
	flowCircleRadiusFireProId = 0;
	// Clear the memory
	memset(_buffersVBO , 0, sizeof(_buffersVBO));

	
}
ParticleRenderer::~ParticleRenderer() {
    auto& registry=activeRenderers();
    registry.erase(std::remove(registry.begin(),registry.end(),this),registry.end());
    CC_SAFE_RELEASE(curveProgram);
    if (curveTex) GL::deleteTexture(curveTex);
    CC_SAFE_RELEASE(gpuProgram);
    if (corners) glDeleteBuffers(1,&corners);
    delete[] _quads;
    delete[] _indices;
    delete[] _particles;
    delete[] _particleIdxList;
    if (_buffersVBO[0]) glDeleteBuffers(2, _buffersVBO);
    CC_SAFE_RELEASE(_texture);
    CC_SAFE_RELEASE(texture);
}

ParticleRenderer* ParticleRenderer::create() {
	ParticleRenderer* render = new ParticleRenderer();
	if (render && render->init()) {
		render->autorelease();
		return render;
	}
	CC_SAFE_DELETE(render);
	return render;
}

void ParticleRenderer::onEnter() { Node::onEnter(); }
void ParticleRenderer::onExit() { Node::onExit(); }

void ParticleRenderer::recycle(ParticleRenderer* render) {
    // Limit retained capacity as well as object count. Never pool a large preview.
    int slots = render->_allocatedParticles;
    for (int i=0; i<cacheSize; ++i) slots += renderCache[i]->_allocatedParticles;
    if (cacheSize >= maxCacheSize || cacheSize >= (int)renderCache.size() || slots > 16384) {
        render->release();
        return;
    }
    render->clearData();
    renderCache[cacheSize++] = render;
}

void ParticleRenderer::purgeCache() {
    while (cacheSize) {
        --cacheSize;
        CC_SAFE_RELEASE_NULL(renderCache[cacheSize]);
    }
}

void ParticleRenderer::cleanup() {
    Node::cleanup();
    if (_isAutoRemoveOnFinish) recycle(this);
}


bool ParticleRenderer::init() {
	this->retain();

	return true;
}

bool ParticleRenderer::updateOneParticle(particleProperty& p, float dt , bool isUpdateRender /* = true */) {
	
    if (advanceParticle(p,dt,isUpdateRender && gpuFrame && !lutFrame,forceFrame,fx,
                        isUpdateRender ? events.get() : nullptr,layerId)) {
		if (isUpdateRender) {
			// 再更新位置
            Vec2 newPos=p.pos;
            if (_positionType==positionType::FREE) {
                newPos.x+=(p.emitterStartPos.x-_emitterPos.x)*_emitterScaleX;
                newPos.y+=(p.emitterStartPos.y-_emitterPos.y)*_emitterScaleY;
            }
			if (isFlowCircleRadius) {
				Vec2 offset = Vec2(0, 0);
				if (_emitter && _emitter->isRunning() && _emitter->runningLayer) {
					auto firePro = _emitter->getFireProById(flowCircleRadiusFireProId);
					if (firePro) {
						offset = Vec2(firePro->_fireArea.inCircleRadius * mCos(p.startToCenterAngle), firePro->_fireArea.inCircleRadius * mSin(p.startToCenterAngle));
					}
				}
				newPos = Vec2(newPos.x + offset.x, newPos.y + offset.y);
			}

			this->updateQuadWithParticle(p, newPos ,dt);
            ++drawnCount;
		}

		++_particleIdx;
	}
	else {
		//粒子生命小于0
		if (_particleIdx != _particleCount - 1)
		{
			int temp = _particleIdxList[_particleCount - 1];
			_particleIdxList[_particleCount - 1] = _particleIdxList[_particleIdx];
			_particleIdxList[_particleIdx] = temp;

		}
		--_particleCount;


	}
	return true;
}

void ParticleRenderer::updateParticle(float dt , bool isUpdateRender/* = true*/) {
    drawnCount=0;
    forceFrame=fx.motion();
    sheetFrame=fx.sheet();
    if (hadSheet && !sheetFrame && _texture)
        initTexCoordsWithRect(Rect(0,0,_texture->getContentSize().width,_texture->getContentSize().height));
    hadSheet=sheetFrame;
    unsigned threshold=instanceThreshold;
    if (gpuFrame && threshold>=1024) threshold-=threshold/8;
    gpuFrame = isUpdateRender && !sheetFrame && threshold && (unsigned)_particleCount >= threshold &&
               usesDefaultMaterial() && prepareInstances();
    lutFrame=gpuFrame && fx.gpuCurve && prepareCurves();
    if (gpuFrame) {
        // New emissions can append later in this frame. Keep storage valid until draw.
        if (instances.size()<size_t(_allocatedParticles)) instances.resize(_allocatedParticles);
        instanceData=instances.data();
    }
	_particleIdx = 0;

	// getWorldToNodeTransform()方法可以将世界坐标转换到一个Node的本地坐标来
	//Mat4 worldToNodeTM = getWorldToNodeTransform();
	
	if (_emitter) {
		if (_positionType == positionType::FREE){
			_emitterPos = _emitter->convertToWorldSpace(Vec2::ZERO);
		}
		//_emitterPos = _emitter->runningLayer->convertToNodeSpace(_emitterPos);
		
		_emitterScaleX = _emitter->getScaleX() ? 1.0f / _emitter->getScaleX() : 0;
		_emitterScaleY = _emitter->getScaleY() ? 1.0f / _emitter->getScaleY() : 0;

		// visible
		this->setVisible(_emitter->isVisible());
	}
	

	while (_particleIdx < _particleCount) {
		int idx = _particleIdxList[_particleIdx];
		particleProperty* p = &_particles[idx];

		if (!isUpdateRender) {
			dt = p->live - p->timeToLive;
		}

		this->updateOneParticle(*p, dt, isUpdateRender);

	}
	

    if (_particleCount == 0 && _isAutoRemoveOnFinish) {
		//this->unscheduleUpdate();
		//
		this->setScaleX(1);
		this->setScaleY(1);

		this->removeFromParent();
	}
}

void ParticleRenderer::update(float dt) {
	this->updateParticle(dt , true );
}

particleProperty* ParticleRenderer::getNewParticlePtr() {
	if (_particleCount < _totalParticles)
	{
		int idx = _particleIdxList[_particleCount];
		return &_particles[idx];
	}
	return nullptr;
}

bool ParticleRenderer::initWithTotalParticles(int count) {
    _blendFunc = BlendFunc::ALPHA_PREMULTIPLIED;
    if (!resizeStorage(count)) return false;
    setShaderFile("shader/default.vsh", "shader/default.fsh");
    return true;
}

bool ParticleRenderer::isFull() { return _particleCount >= _totalParticles; }

bool ParticleRenderer::resizeStorage(int count) {
    if (count < 0 || size_t(count) > (size_t(-1)-64)/sizeof(particleProperty)) return false;
    if (count <= _allocatedParticles) {
        _totalParticles = count;
        _particleCount = (std::min)(_particleCount, count);
        _particleIdx = (std::min)(_particleIdx, _particleCount);
        drawnCount=(std::min)(drawnCount,_particleCount);

        return true;
    }
    // Construct non-trivial curve handles. Commit only after every allocation succeeds.
    std::unique_ptr<particleProperty[]> particles(new(std::nothrow) particleProperty[count]);
    std::unique_ptr<int[]> order(new(std::nothrow) int[count]);
    std::unique_ptr<V3F_C4B_T2F_Quad[]> quads(new(std::nothrow) V3F_C4B_T2F_Quad[count]());
    std::unique_ptr<GLushort[]> indices(new(std::nothrow) GLushort[6*(std::min)(count,kIndexLimit)]);
    if (!particles || !order || !quads || !indices) return false;
    for (int i=0; i<count; ++i) order[i]=i;
    for (int i=0; i<_particleCount; ++i) {
        particles[i]=_particles[_particleIdxList[i]];
        quads[i]=_quads[i];
    }
    delete[] _particles; delete[] _particleIdxList; delete[] _quads; delete[] _indices;
    _particles=particles.release(); _particleIdxList=order.release();
    _quads=quads.release(); _indices=indices.release();
    _allocatedParticles=_totalParticles=count;
    if (gpuFrame) { instances.resize(count); instanceData=instances.data(); }
    initIndices();
    setupVBO();
    if (_texture) initTexCoordsWithRect(Rect(0,0,_texture->getContentSize().width,_texture->getContentSize().height));
    return true;
}

void ParticleRenderer::setupVBO() {
    if (!_buffersVBO[0]) glGenBuffers(2,_buffersVBO);
    GL::bindVAO(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,_buffersVBO[1]);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(GLushort)*6*(std::min)(_allocatedParticles,kIndexLimit), _indices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,0);
}

void ParticleRenderer::initIndices() {
    for (int i=0; i<(std::min)(_allocatedParticles,kIndexLimit); ++i)
	{
		const unsigned int i6 = i * 6;
		const unsigned int i4 = i * 4;
		_indices[i6 + 0] = (GLushort)i4 + 0;
		_indices[i6 + 1] = (GLushort)i4 + 1;
		_indices[i6 + 2] = (GLushort)i4 + 2;

		_indices[i6 + 5] = (GLushort)i4 + 1;
		_indices[i6 + 4] = (GLushort)i4 + 2;
		_indices[i6 + 3] = (GLushort)i4 + 3;
	}
}

void ParticleRenderer::setShaderFile(std::string vertex, std::string fragment) {
    if (vertex == vshName && fragment == fshName && getGLProgramState()) return;
    const std::string key = vertex + "+" + fragment + "+";
    auto cache = GLProgramCache::getInstance();
    auto program = cache->getGLProgram(key);
    if (!program && FileUtils::getInstance()->isFileExist(vertex) &&
                    FileUtils::getInstance()->isFileExist(fragment)) {
        program = GLProgram::createWithFilenames(vertex,fragment);
        if (program) {
            GLint linked=GL_FALSE;
            if (program->getProgram()) glGetProgramiv(program->getProgram(),GL_LINK_STATUS,&linked);
            if (linked) cache->addGLProgram(program,key);
            else program=nullptr;
        }
    }
    if (!program) {
        CCLOG("Unavailable particle shader: %s",key.c_str());
        vertex="shader/default.vsh";
        fragment="shader/default.fsh";
        program=cache->getGLProgram(GLProgram::SHADER_NAME_POSITION_TEXTURE_COLOR);
    }
    vshName=vertex;
    fshName=fragment;
    uniformLocations.clear();
    if (program) setGLProgramState(GLProgramState::create(program));
}

GLint ParticleRenderer::uniformLocation(const std::string& key) {
    auto it=uniformLocations.find(key);
    if (it!=uniformLocations.end()) return it->second;
    return uniformLocations[key]=glGetUniformLocation(getGLProgram()->getProgram(),key.c_str());
}

void ParticleRenderer::draw(Renderer* renderer, const Mat4& transform, uint32_t flags) {
    if (!_texture || drawnCount <= 0 || muted || outside() || !getGLProgramState()) return;
    if (!_isSetCacheTransform) cacheTransform=transform;
    // Cocos transforms vertices on the CPU when batching. Use the projection-only shader.
    if (!gpuFrame && usesDefaultMaterial() && drawnCount<kIndexLimit) {
        auto state=GLProgramState::getOrCreateWithGLProgramName(GLProgram::SHADER_NAME_POSITION_TEXTURE_COLOR_NO_MVP);
        _quadCommand.init(_globalZOrder,_texture->getName(),state,_blendFunc,_quads,drawnCount,cacheTransform,flags);
        renderer->addCommand(&_quadCommand);
        return;
    }
    _customCommand.init(_globalZOrder);
    _customCommand.func=CC_CALLBACK_0(ParticleRenderer::onDraw,this,transform,flags);
    renderer->addCommand(&_customCommand);
}


void ParticleRenderer::onDraw(const Mat4& transform, uint32_t flags) {
	///获取shaderstate
	if (gpuFrame) { drawInstances(); return; }
    auto glProgramState = getGLProgramState();
	
	/////遍历所有的参数map，将其设值
    glProgramState->apply(_isSetCacheTransform ? cacheTransform : transform);
    if (_isSetShaderArg) {
        for (const auto& a : floatArgMap) glUniform1f(uniformLocation(a.first),a.second);
        for (const auto& a : intArgMap) glUniform1i(uniformLocation(a.first),a.second);
        for (const auto& a : vec2ArgMap) glUniform2f(uniformLocation(a.first),a.second.x,a.second.y);
        for (const auto& a : vec3ArgMap) glUniform3f(uniformLocation(a.first),a.second.x,a.second.y,a.second.z);
        for (const auto& a : vec4ArgMap) glUniform4f(uniformLocation(a.first),a.second.x,a.second.y,a.second.z,a.second.w);
        for (const auto& a : floatVecArgMap) glUniform1fv(uniformLocation(a.first),a.second.size(),a.second.data());
        for (const auto& a : intVecArgMap) glUniform1iv(uniformLocation(a.first),a.second.size(),a.second.data());
    }
	GL::bindTexture2D(_texture->getName());

	// 应用叠加模式
	GL::blendFunc(_blendFunc.src, _blendFunc.dst);
	
	///多重纹理设置，获取了一个内置的uniform变量，并向其中传入数据。下两行的1代表第二层纹理，0为默认纹理
	if (texture) {
        GLint testTexUniform = uniformLocation("CC_Texture1");
		GL::bindTexture2DN(1, tex);
		glUniform1i(testTexUniform, 1);
	}

    GL::bindVAO(0);
    GL::enableVertexAttribs(GL::VERTEX_ATTRIB_FLAG_POS_COLOR_TEX);
    glBindBuffer(GL_ARRAY_BUFFER,_buffersVBO[0]);
    glBufferData(GL_ARRAY_BUFFER,sizeof(*_quads)*drawnCount,_quads,GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,_buffersVBO[1]);
    GLenum mode = _renderMode==LINES ? GL_LINES : (_renderMode==TRIANGLE_STRIP ? GL_TRIANGLE_STRIP : GL_TRIANGLES);
    for (int base=0; base<drawnCount; base+=kIndexLimit) {
        const size_t offset=sizeof(*_quads)*base;
        glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_POSITION,3,GL_FLOAT,GL_FALSE,sizeof(V3F_C4B_T2F),(void*)(offset+offsetof(V3F_C4B_T2F,vertices)));
        glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_COLOR,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(V3F_C4B_T2F),(void*)(offset+offsetof(V3F_C4B_T2F,colors)));
        glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_TEX_COORD,2,GL_FLOAT,GL_FALSE,sizeof(V3F_C4B_T2F),(void*)(offset+offsetof(V3F_C4B_T2F,texCoords)));
        const int count=(std::min)(drawnCount-base,kIndexLimit);
        glDrawElements(mode,6*count,GL_UNSIGNED_SHORT,0);
        CC_INCREMENT_GL_DRAWN_BATCHES_AND_VERTICES(1, count*4);
    }
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

void ParticleRenderer::setTexture(Texture2D* texture) {
	if (_texture != texture) {
		CC_SAFE_RETAIN(texture);
		CC_SAFE_RELEASE(_texture);
		_texture = texture;
		this->updateBlendFunc();
	}

    if (!_texture) return;
	Size s = _texture->getContentSize();
	this->initTexCoordsWithRect(Rect(0, 0, s.width, s.height));
}

void ParticleRenderer::initTexCoordsWithRect(const Rect& pointRect) {
	// convert to Tex coords

	Rect rect = Rect(
		pointRect.origin.x * CC_CONTENT_SCALE_FACTOR(),
		pointRect.origin.y * CC_CONTENT_SCALE_FACTOR(),
		pointRect.size.width * CC_CONTENT_SCALE_FACTOR(),
		pointRect.size.height * CC_CONTENT_SCALE_FACTOR());

	GLfloat wide = (GLfloat)pointRect.size.width;
	GLfloat high = (GLfloat)pointRect.size.height;

	if (_texture)
	{
		wide = (GLfloat)_texture->getPixelsWide();
		high = (GLfloat)_texture->getPixelsHigh();
	}

#if CC_FIX_ARTIFACTS_BY_STRECHING_TEXEL
	GLfloat left = (rect.origin.x * 2 + 1) / (wide * 2);
	GLfloat bottom = (rect.origin.y * 2 + 1) / (high * 2);
	GLfloat right = left + (rect.size.width * 2 - 2) / (wide * 2);
	GLfloat top = bottom + (rect.size.height * 2 - 2) / (high * 2);
#else
	GLfloat left = rect.origin.x / wide;
	GLfloat bottom = rect.origin.y / high;
	GLfloat right = left + rect.size.width / wide;
	GLfloat top = bottom + rect.size.height / high;
#endif // ! CC_FIX_ARTIFACTS_BY_STRECHING_TEXEL

	// Important. Texture in cocos2d are inverted, so the Y component should be inverted
	std::swap(top, bottom);

	V3F_C4B_T2F_Quad *quads = nullptr;
	unsigned int start = 0, end = 0;

	quads = _quads;
	start = 0;
    end = _allocatedParticles;


	for (unsigned int i = start; i<end; i++)
	{
		// bottom-left vertex:
		quads[i].bl.texCoords.u = left;
		quads[i].bl.texCoords.v = bottom;
		// bottom-right vertex:
		quads[i].br.texCoords.u = right;
		quads[i].br.texCoords.v = bottom;
		// top-left vertex:
		quads[i].tl.texCoords.u = left;
		quads[i].tl.texCoords.v = top;
		// top-right vertex:
		quads[i].tr.texCoords.u = right;
		quads[i].tr.texCoords.v = top;
	}

}

Texture2D* ParticleRenderer::getTexture() const {
	return _texture;
}

void ParticleRenderer::setBlendFunc(const BlendFunc &blendFunc) {
	if (_blendFunc.src != blendFunc.src || _blendFunc.dst != blendFunc.dst) {
		_blendFunc = blendFunc;
		this->updateBlendFunc();
	}
}
const BlendFunc& ParticleRenderer::getBlendFunc() const {
	return _blendFunc;
}

void ParticleRenderer::updateBlendFunc() {
	if (_texture)
	{
		// 获取是否预乘alpha 通道
		bool premultiplied = _texture->hasPremultipliedAlpha();

		_opacityModifyRGB = false;

		if (_texture && (_blendFunc.src == CC_BLEND_SRC && _blendFunc.dst == CC_BLEND_DST))
		{
			if (premultiplied)
			{
				_opacityModifyRGB = true;
			}
			else
			{
				_blendFunc = BlendFunc::ALPHA_NON_PREMULTIPLIED;
			}
		}
	}
}

void ParticleRenderer::applySheet(V3F_C4B_T2F_Quad& q,float age) {
    int cols=int(fx.columns), rows=int(fx.rows);
    int frame=int(fmodf((std::max)(0.f,age)*fx.fps,float(cols*rows)));
    int x=frame%cols, y=frame/cols;
    q.bl.texCoords.u=q.tl.texCoords.u=x/fx.columns;
    q.br.texCoords.u=q.tr.texCoords.u=(x+1)/fx.columns;
    q.bl.texCoords.v=q.br.texCoords.v=(y+1)/fx.rows;
    q.tl.texCoords.v=q.tr.texCoords.v=y/fx.rows;
}

void ParticleRenderer::updateQuadWithParticle(particleProperty& particle, const Vec2& newPosition , float dt) {
	float nowTimePrecent = (particle.live - particle.timeToLive) / particle.live * 100;

	bool lookup=lutFrame && particle.anchorPoint.x==.5f && particle.anchorPoint.y==.5f &&
        particle.size.samples==lutSize && particle.alpha.samples==lutAlpha &&
        particle.color.samples==lutColor && particle.color.constColor==lutTint &&
        !particle.alpha.offset && !particle.size.offset;
    Color4B color;
    float size=1;
    if (!lookup) {
    float alpha = particle.alpha.getParticleVarietyValue(nowTimePrecent);
	Color3B m_color = particle.color.getParticleVarietyValue(nowTimePrecent);  
	color = Color4B(m_color.r, m_color.g, m_color.b, clampf(alpha,0,255));
	color = (_opacityModifyRGB) ? Color4B(color.r * color.a / 255, color.g * color.a / 255, color.b * color.a / 255, color.a) :
		Color4B(color.r, color.g, color.b, color.a);

	size = particle.size.getParticleVarietyValue(nowTimePrecent);
    }

	// 旋转
	float rotation = 0;
	if (particle.isLockRotationToMoveAngle) {
		rotation = -particle.moveAngle.getParticleVarietyValue(nowTimePrecent);
	}
	else {
		rotation = particle.rotation.getParticleVarietyValue(nowTimePrecent);
		if (particle.rotation.pType == particlePropertyType::constValue) {
			// 旋转速度
			float rotationSpeed = particle.rotationSpeed.getParticleVarietyValue(nowTimePrecent);
			if (rotationSpeed > eps || rotationSpeed < -eps) {
				particle.rotation.constValue += rotationSpeed * dt;
			}
		}
	}


	// 倾斜角X Y
	float skewX = particle.skewX.getParticleVarietyValue(nowTimePrecent); 
	float skewY = particle.skewY.getParticleVarietyValue(nowTimePrecent);  

	if (particle.skewX.pType == particlePropertyType::constValue) {
		// 倾斜角X 速度
		float skewXSpeed = particle.skewXSpeed.getParticleVarietyValue(nowTimePrecent);
		if (skewXSpeed > eps || skewXSpeed < -eps) {
			particle.skewX.constValue += skewXSpeed * dt;
		}
	}

	// 倾斜角Y
	if (particle.skewY.pType == particlePropertyType::constValue) {
		// 倾斜角Y 速度
		float skewYSpeed = particle.skewYSpeed.getParticleVarietyValue(nowTimePrecent);
		if (skewYSpeed > eps || skewYSpeed < -eps) {
			particle.skewY.constValue += skewYSpeed * dt;
		}
	}

    float sx=1, sy=1;
    if (skewX>0 || skewY>0) { sx=mCos(skewX); sy=mCos(skewY); }
    const float halfW=size*0.5f*sx, halfH=size*0.5f*sy;
    Vec2 center=newPosition;
    if (rotation!=0) {
        float angle=-particle.anchorPointAngle-rotation;
        center+=Vec2(mCos(angle),mSin(angle))*(particle.anchorPointDis*size);
    } else {
        center+=Vec2((0.5f-particle.anchorPoint.x)*size*sx,(0.5f-particle.anchorPoint.y)*size*sy);
    }
    if (gpuFrame) {
        Instance item = {center.x,center.y,particle.speedX,particle.speedY,
                         halfW,halfH,float(int(-rotation)%360)*0.01745329252f,lutFrame ? (lookup ? nowTimePrecent*.01f : -1.f) : particle.gpuTime,color};
        instanceData[drawnCount]=item;
        return;
    }
    float c=mCos(-rotation), s=mSin(-rotation);
    Vec2 right(c*halfW,s*halfW), up(-s*halfH,c*halfH);
    V3F_C4B_T2F_Quad& q=_quads[drawnCount];
    if (sheetFrame) applySheet(q,particle.live-particle.timeToLive);
    q.bl.colors=q.br.colors=q.tl.colors=q.tr.colors=color;
    q.bl.vertices=Vec3(center.x-right.x-up.x,center.y-right.y-up.y,0);
    q.br.vertices=Vec3(center.x+right.x-up.x,center.y+right.y-up.y,0);
    q.tl.vertices=Vec3(center.x-right.x+up.x,center.y-right.y+up.y,0);
    q.tr.vertices=Vec3(center.x+right.x+up.x,center.y+right.y+up.y,0);
}

void ParticleRenderer::stopAllParticles() {
    _particleCount = _particleIdx = 0;
    drawnCount=0;
    instances.clear(); gpuFrame=false;
}

void ParticleRenderer::setTotalParticles(int count) {
    if (!resizeStorage(count)) CCLOG("Particle capacity rejected: %d",count);
}

void ParticleRenderer::setFloatArg(std::string argKeyName, float value){
	std::map<std::string, float>::iterator itor = floatArgMap.find(argKeyName);
	_isSetShaderArg = true;
	///没有找到则新增
	if (itor == floatArgMap.end()){
		floatArgMap.insert(std::make_pair(argKeyName, value));
	}
	else{
		itor->second = value;
	}
}
void ParticleRenderer::setIntArg(std::string argKeyName, int value){
	std::map<std::string, int>::iterator itor = intArgMap.find(argKeyName);
	_isSetShaderArg = true;
	///没有找到则新增
	if (itor == intArgMap.end()){
		intArgMap.insert(std::make_pair(argKeyName, value));
	}
	else{
		itor->second = value;
	}
}

void ParticleRenderer::setVec2Arg(std::string argKeyName, Vec2 value){
	std::map<std::string, Vec2>::iterator itor = vec2ArgMap.find(argKeyName);
	_isSetShaderArg = true;
	///没有找到则新增
	if (itor == vec2ArgMap.end()){
		vec2ArgMap.insert(std::make_pair(argKeyName, value));
	}
	else{
		itor->second = value;
	}
}

void ParticleRenderer::setVec3Arg(std::string argKeyName, Vec3 value){
	std::map<std::string, Vec3>::iterator itor = vec3ArgMap.find(argKeyName);
	_isSetShaderArg = true;
	///没有找到则新增
	if (itor == vec3ArgMap.end()){
		vec3ArgMap.insert(std::make_pair(argKeyName, value));
	}
	else{
		itor->second = value;
	}
}

void ParticleRenderer::setVec4Arg(std::string argKeyName, Vec4 value){
	std::map<std::string, Vec4>::iterator itor = vec4ArgMap.find(argKeyName);
	_isSetShaderArg = true;
	///没有找到则新增
	if (itor == vec4ArgMap.end()){
		vec4ArgMap.insert(std::make_pair(argKeyName, value));
	}
	else{
		itor->second = value;
	}
}

void ParticleRenderer::setIntVecArg(std::string key, const int* ptr, ssize_t n) {
    if (ptr && n>0) { intVecArgMap[key].assign(ptr,ptr+n); _isSetShaderArg=true; }
    else intVecArgMap.erase(key);
}

void ParticleRenderer::setFloatVecArg(std::string key, float* ptr, ssize_t n) {
    if (ptr && n>0) { floatVecArgMap[key].assign(ptr,ptr+n); _isSetShaderArg=true; }
    else floatVecArgMap.erase(key);
}

void ParticleRenderer::setIntVecArgLua(std::string key,const ValueVector& values,ssize_t n) {
    intVec data;
    for (ssize_t i=0;i<n && size_t(i)<values.size();++i) data.push_back(values[i].asInt());
    setIntVecArg(key,data.data(),data.size());
}

void ParticleRenderer::setFloatVecArgLua(std::string key,const ValueVector& values,ssize_t n) {
    floatVec data;
    for (ssize_t i=0;i<n && size_t(i)<values.size();++i) data.push_back((float)values[i].asDouble());
    setFloatVecArg(key,data.data(),data.size());
}

void ParticleRenderer::clearAllArgMap(){
    _isSetShaderArg=false;
	floatArgMap.clear();
	intArgMap.clear();
	vec2ArgMap.clear();
	vec3ArgMap.clear();
	vec4ArgMap.clear();
	intVecArgMap.clear();
	floatVecArgMap.clear();
}

void ParticleRenderer::clearData() {
    muted=lutFrame=sheetFrame=hadSheet=forceFrame=false;
    events.reset(); fx=Effects(); lutSize.reset();lutAlpha.reset();lutColor.reset();
    stopAllParticles();
    _isAutoRemoveOnFinish = _isSetCacheTransform = _isSetShaderArg = false;
    _emitter = nullptr;
    CC_SAFE_RELEASE_NULL(texture);
    CC_SAFE_RELEASE_NULL(_texture);
    clearAllArgMap();
    for (int i=0;i<_allocatedParticles;++i) _particles[i].resetData();
}
