/*
	wss 17/4/19

	绘制粒子系统中的所有粒子
*/

#pragma once
#ifndef _PARTICLE_RENDERER_H_
#define _PARTICLE_RENDERER_H_

#include "cocos2d.h"
#include <memory>
#include "ParticleEffects.h"
using namespace cocos2d;

namespace pp {
	class ParticleEmitter;
};

namespace PRender {

#define P_PI 3.1415926

#define MAX_CURVE_NUM 20

	struct mVec2{
		mVec2() {
			x = 0;
			y = 0;
		};
		mVec2(float rx,float ry) {
			x = rx;
			y = ry;
		};
		mVec2(const mVec2& copy) {
			x = copy.x;
			y = copy.y;
		}

		float x;
		float y;
	};

	// 曲线点数据
	// 发射器属性不用k,b因为线路不确定;粒子属性用k,b因为线路确定
	struct curvePoint {
		float x;
		float y;
		float z; // z为y上的随机值
		float k; // k为上一个点到这个点的斜率
		float b;
	};
	// 曲线线数据
	struct curveLine {
		curveLine() {
			pointNum = 0;
		}
		int pointNum;
		curvePoint points[MAX_CURVE_NUM];
	};


	// 粒子属性的类型
	enum particlePropertyType {
		none,
		// 一个值加值每帧的间隔 , 就是一个常值，没有间隔了(间隔废掉了，用曲线代替)
		constValue,
		// 曲线，横坐标为粒子生命周期
		curve
	};

	

	// 粒子属性值
    struct Sample { float x, y, slope; };
    // Storage never grows after compilation. Keep a read-only view for the
    // per-particle loop, avoiding repeated checked STL accesses in Win32 Debug.
    template<class T> class CurveSamples {
        std::vector<T> storage;
    public:
        explicit CurveSamples(size_t n) : storage(n), points(storage.data()), count(n) {}
        CurveSamples(const CurveSamples&) = delete;
        CurveSamples& operator=(const CurveSamples&) = delete;
        const T* const points;
        const size_t count;
        T& operator[](size_t i) { return storage[i]; }
        const T& operator[](size_t i) const { return storage[i]; }
        size_t size() const { return count; }
    };
    typedef CurveSamples<Sample> Samples;
    struct particleVarietyValue {
        particlePropertyType pType = particlePropertyType::constValue;
        float constValue = 0;
        float offset = 0;
        std::shared_ptr<const Samples> samples;
        void resetData() { samples.reset(); offset = constValue = 0; pType = particlePropertyType::constValue; }
        void refreshPointer() {}
        float getParticleVarietyValue(float nowTime);
    };

	// 颜色曲线点
	struct colorCurvePoint {
		colorCurvePoint() {
			x = 0;
			colorY = Color3B(255, 255, 255);
			colorRand = Vec3(0, 0, 0);
			realColorY = Color3B(255, 255, 255);
		}

		float x;
		Color3B colorY;
		Vec3 colorRand;
		Color3B realColorY;   //+ colorRand 后的值
	};
	// 颜色曲线
    struct ColorSample { float x; Color3B color; };
    typedef CurveSamples<ColorSample> ColorSamples;
    struct particleColorValue {
        particlePropertyType pType = particlePropertyType::none;
        Color3B constColor = Color3B::WHITE;
        std::shared_ptr<const ColorSamples> samples;
        void resetData() { samples.reset(); pType = particlePropertyType::none; constColor = Color3B::WHITE; }
        void refreshPointer() {}
        Color3B getParticleVarietyValue(float nowTime);
    };

	// 每个粒子的属性,最终的属性
	struct particleProperty {
		particleProperty() {
			gpuTime = speedX = speedY = 0;
            live = timeToLive = 0;
            pos = Vec2::ZERO;
            gravitySpeedX = gravitySpeedY = 0;
			isLockRotationToMoveAngle = false;
		}
		void resetData() {
			gpuTime = speedX = speedY = 0;
            live = timeToLive = 0;
            pos = Vec2::ZERO;
            gravitySpeedX = gravitySpeedY = 0;

			speed.resetData();
			acc.resetData();
			moveAngle.resetData();
			angleSpeed.resetData();
			gravityX.resetData();
			gravityY.resetData();
			size.resetData();
			rotation.resetData();
			rotationSpeed.resetData();
			skewX.resetData();
			skewXSpeed.resetData();
			skewY.resetData();
			skewYSpeed.resetData();
			alpha.resetData();
			color.resetData();
		}

		void refreshPointer() {
			speed.refreshPointer();
			acc.refreshPointer();
			moveAngle.refreshPointer();
			angleSpeed.refreshPointer();
			gravityX.refreshPointer();
			gravityY.refreshPointer();
			size.refreshPointer();
			rotation.refreshPointer();
			rotationSpeed.refreshPointer();
			skewX.refreshPointer();
			skewXSpeed.refreshPointer();
			skewY.refreshPointer();
			skewYSpeed.refreshPointer();
			alpha.refreshPointer();
			color.refreshPointer();
		}

		// 是否锁定旋转角度为移动角度，锁定后，旋转角度和移动角度一致
		bool isLockRotationToMoveAngle;

		//发射时的 相对于中心点的角度
		float startToCenterAngle = 0;
        float gpuTime = 0;
		// 发射时，发射器的位置
		Vec2 emitterPos;
		// 发射时，粒子跟随发射器旋转后的偏移量
		Vec2 rotationPosOffset;

		// 生命
		float live;
		// 生命
		float timeToLive;
		//位置
		Vec2 pos;
		// 锚点
		Vec2 anchorPoint;
		float anchorPointDis;// 锚点距离(0.5,0.5)的距离
		float anchorPointAngle;// 锚点距离(0.5,0.5)的角度
		// 粒子的发射器,开始的位置
		Vec2 startPos;
		//速度
		particleVarietyValue speed;
		float speedX;
		float speedY;

		float gravitySpeedX;
		float gravitySpeedY;

		// 发射开始时，发射器的pos
		Vec2 emitterStartPos;
		Vec2 nowEmitterPos;

		// 加速度
		particleVarietyValue acc;
		//运动角度
		particleVarietyValue moveAngle;
		// 角速度
		particleVarietyValue angleSpeed;
		// 重力X
		particleVarietyValue gravityX;
		// 重力Y
		particleVarietyValue gravityY;
		// 大小
		particleVarietyValue size;
		// 旋转角度
		particleVarietyValue rotation;
		// 旋转角度速度
		particleVarietyValue rotationSpeed;
		// 倾斜角X
		particleVarietyValue skewX;
		// 倾斜角X 速度
		particleVarietyValue skewXSpeed;
		// 倾斜角Y 
		particleVarietyValue skewY;
		// 倾斜角Y 速度
		particleVarietyValue skewYSpeed;

		// 不透明度
		particleVarietyValue alpha;

		// 颜色
		particleColorValue color;

	};


	// 粒子的位置类型,
	enum positionType {
		positionTypeNone,
		FREE,
		RELATIVE,
	};

	// 渲染模式
	enum renderMode {
		TRIANGLES,
		TRIANGLE_STRIP,
		LINES
	};

	bool advanceParticle(particleProperty& p,float dt,bool allowFlight,bool forceFrame,
                         const Effects& fx,EventQueue* events,int layerId);

    class ParticleRenderer :public Node, public TextureProtocol
	{
	public:

		// 搞一个静态的存储器
		static int cacheSize;
        static void recycle(ParticleRenderer* renderer);
        static void purgeCache();
        // 0 forces the portable path. 1 lets tests exercise even a single instance.
        static unsigned instanceThreshold;
        static int budget;
        static float quality;
        // Call once per rendered frame if adaptive emission is desired.
        static void adaptQuality(float dt,float targetFPS=60.f);
        int limit(int requested) const;
        bool outside() const;
        bool muted=false;
        Effects fx;
        std::shared_ptr<EventQueue> events;
        int layerId=0;
        bool gpuLookup() const { return lutFrame; }
        size_t reservedBytes() const;
        int submitted() const { return drawnCount; }
        static void setQuality(float q) { quality=clampf(q,0,1); }
        static void setBudget(int n) { budget=(std::max)(0,n); }

        bool usingInstances() const { return gpuFrame; }
        static size_t instanceBytes();
        bool usesDefaultMaterial() const;
		static int maxCacheSize;
		static std::vector<ParticleRenderer*> renderCache;
		static ParticleRenderer* popRenderFromCache(int totalParticles);
		
		// int 类型数组，包括开始指针，和数组大小
        typedef std::vector<int> intVec;
        typedef std::vector<float> floatVec;

		ParticleRenderer();
		~ParticleRenderer();

		static ParticleRenderer* create();
		virtual void onEnter();
		virtual void onExit();
		virtual void cleanup();
		virtual void update(float dt);
		virtual bool init();

		// 真正的更新，参数：是否更新渲染
		void updateParticle(float dt , bool isUpdateRender = true);

		bool updateOneParticle(particleProperty& p,float dt , bool isUpdateRender = true);

		// 初始化, 参数:最大的粒子数量
		bool initWithTotalParticles(int totalParticleNum);

		// 设置最大粒子数
		void setTotalParticles(int tp);

		// draw 函数重写
		virtual void draw(Renderer* renderer, const Mat4 &transform, uint32_t flags) override;
		virtual void setTexture(Texture2D* texture) override;
		virtual Texture2D* getTexture() const override;
		virtual void setBlendFunc(const BlendFunc &blendFunc) override;
		virtual const BlendFunc &getBlendFunc() const override;

		void initTexCoordsWithRect(const Rect& rect);

		// 分配 渲染队列的内存
		bool resizeStorage(int count);
		// 初始化 顶点索引
		void initIndices();

		// 设置开启VBO,VAO
		
		void setupVBO();

		

		virtual void updateBlendFunc();
		// 更新渲染一个粒子的渲染
		void updateQuadWithParticle(particleProperty& particle, const Vec2& newPosition,float dt);

		// 当前粒子数量是否达到了粒子最大数量
		bool isFull();

		// 获取最大粒子数量
		int getTotalParticles() { return _totalParticles; }
		int getAllocatedParticles() { return _allocatedParticles; }
		int getParticleCount() { return _particleCount; }
		void setParticleCount(int count) { _particleCount = count; }
		void addParticleCount() { ++_particleCount; }
		void setIsAutoRemoveOnFinish(bool autoRemove) { _isAutoRemoveOnFinish = autoRemove; }
		void setPositionType(positionType t) { _positionType = t; }
		positionType getPositionType() { return _positionType ; }
		void setEmitterPos(Vec2 pos) { _emitterPos = pos; }

		void onDraw(const Mat4& transform, uint32_t flags);

		// 设置渲染模式
		void setRenderMode(renderMode mode){ _renderMode = mode; }

		// 停在所有的粒子
		void stopAllParticles();

		// 获得一个新的粒子的指针
		particleProperty* getNewParticlePtr();

		pp::ParticleEmitter* _emitter;

		bool isFlowCircleRadius;
		int flowCircleRadiusFireProId;
		
		///////////////////////////////////////////////// 设置shader文件
		std::string vshName = "";
		std::string fshName = "";
		void setShaderFile(std::string vName, std::string fName);

		////设置第二重纹理
		void setSecondTex(std::string name){
            Texture2D* next = name.empty() ? nullptr : Director::getInstance()->getTextureCache()->addImage(name);
            CC_SAFE_RETAIN(next);
            CC_SAFE_RELEASE(texture);
            texture = next;
            tex = next ? next->getName() : 0;
        }

		/////所有参数的map
		std::map<std::string, float> floatArgMap;    ///float类型的参数的map
		std::map<std::string, int> intArgMap;
		std::map<std::string, Vec2> vec2ArgMap;
		std::map<std::string, Vec3> vec3ArgMap;
		std::map<std::string, Vec4> vec4ArgMap;

		///向外部提供设置上面参数的接口
		void setFloatArg(std::string argKeyName, float value);
		void setIntArg(std::string argKeyName, int value);
		void setVec2Arg(std::string argKeyName, Vec2 value);
		void setVec3Arg(std::string argKeyName, Vec3 value);
		void setVec4Arg(std::string argKeyName, Vec4 value);

		// 传递数组数据 , 暂时只支持int 和 float类型
		// 给C++ 工程的接口
		void setIntVecArg(std::string argKeyName, const int* ptr, ssize_t size);
		// 给lua 的接口
		void setIntVecArgLua(std::string argKeyName, const cocos2d::ValueVector &ptr, ssize_t size);
		std::map<std::string, intVec> intVecArgMap;


		// 给C++ 工程的接口
		void setFloatVecArg(std::string argKeyName, float* ptr, ssize_t size);
		// 给lua 的接口
		void setFloatVecArgLua(std::string argKeyName, const cocos2d::ValueVector &ptr, ssize_t size);
		std::map<std::string, floatVec> floatVecArgMap;

		////清掉所有的参数
		void clearAllArgMap();

		void clearData();

		void setCacheTransform() {
			_isSetCacheTransform = true;
		}

		///第二层纹理
		Texture2D* texture;
		GLuint tex;

	private:
        struct Instance {
            float x, y, vx, vy;
            float halfWidth, halfHeight, angle, age;
            Color4B color;
        };
        std::vector<Instance> instances;
        Instance* instanceData=nullptr;
        bool gpuFrame = false, lutFrame=false, hadSheet=false, forceFrame=false, sheetFrame=false;
        GLuint curveTex=0;
        GLProgram* curveProgram=nullptr;
        std::shared_ptr<const Samples> lutSize,lutAlpha;
        std::shared_ptr<const ColorSamples> lutColor;
        Color3B lutTint;
        bool lutPremult=false;
        bool prepareCurves();
        void applySheet(V3F_C4B_T2F_Quad& quad,float age);

        bool gpuRejected = false;
        GLuint corners = 0;
        GLProgram* gpuProgram = nullptr;
        GLint uvLocation = -1;
        bool prepareInstances();
        void drawInstances();
        //////------ 绘制相关
		/** conforms to CocosNodeTexture protocol */
		BlendFunc _blendFunc;
		// 纹理
		Texture2D* _texture;

		// 是否alpha * rgb
		bool _opacityModifyRGB;
		// VAO & VBO 相关
		V3F_C4B_T2F_Quad    *_quads;        // quads to be rendered
		GLushort            *_indices;      // indices 顶点索引
		std::map<std::string, GLint> uniformLocations;
        GLint uniformLocation(const std::string& name);
		GLuint              _buffersVBO[2]; //0: vertex  1: indices

		QuadCommand _quadCommand;           // quad command

		CustomCommand _customCommand;
		/////////---------------
		// 渲染模式
		renderMode _renderMode;

		// 放完是否自动死亡
		bool _isAutoRemoveOnFinish;
		//
		// 所有要显示的粒子的数据
		particleProperty* _particles;
		// 所有粒子数据的索引列表 [提升性能，避免拷贝]
		int* _particleIdxList;

		// 当前允许的最大粒子数量，这个值一定是 <= _allocatedParticles
		int _totalParticles;
		// 已经分配了内存的粒子数量，
		int _allocatedParticles;
		// 当前的粒子数量，系统中活着的粒子数量
		int _particleCount;

		//!  粒子索引
		int _particleIdx;
        int drawnCount = 0;
		// 粒子的位置运动类型,自由 or 相对
		positionType _positionType;

		// 发射器的位置
		Vec2 _emitterPos;

		// 发射器的旋转角度
		float _emitterAngle;

		// 发射器的缩放
		float _emitterScaleX;
		float _emitterScaleY;

		cocos2d::Mat4 cacheTransform;
		bool _isSetCacheTransform;

		// 是否设置shader参数
		bool _isSetShaderArg; 
	};

}

#endif