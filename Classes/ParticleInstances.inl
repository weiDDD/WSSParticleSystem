// Included only by ParticleRenderer.cpp so existing game projects need no extra object file.
namespace PRender {
unsigned ParticleRenderer::instanceThreshold=4096;
size_t ParticleRenderer::instanceBytes() { return sizeof(Instance); }

bool ParticleRenderer::usesDefaultMaterial() const {
    return _renderMode==TRIANGLES && !texture && !_isSetShaderArg &&
           vshName=="shader/default.vsh" && fshName=="shader/default.fsh";
}

bool ParticleRenderer::prepareInstances() {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    if (gpuProgram) return true;
    if (gpuRejected) return false;
    gpuRejected=true;
    if (!GLEW_VERSION_3_3 || !glVertexAttribDivisor || !glDrawArraysInstanced) return false;
    const char* key="wss.instances.v1";
    auto cache=GLProgramCache::getInstance();
    auto program=cache->getGLProgram(key);
    if (!program) {
        const char* vertex =
            "attribute vec2 a_position;\n"
            "attribute vec4 a_texCoord;\n" // origin.xy, velocity.xy
            "attribute vec4 a_color;\n"
            "attribute vec4 a_shape;\n"    // half size, angle, flight time
            "uniform vec4 u_bounds;\n"
            "varying vec4 tint; varying vec2 uv;\n"
            "void main(){\n"
            "  float c=cos(a_shape.z), s=sin(a_shape.z);\n"
            "  vec2 center=a_texCoord.xy+a_texCoord.zw*a_shape.w;\n"
            "  vec2 p=center+mat2(c,s,-s,c)*(a_position*a_shape.xy);\n"
            "  gl_Position=CC_MVPMatrix*vec4(p,0.,1.);\n"
            "  tint=a_color; uv=mix(u_bounds.xy,u_bounds.zw,a_position*.5+.5);\n"
            "}\n";
        const char* fragment =
            "varying vec4 tint; varying vec2 uv;\n"
            "void main(){gl_FragColor=texture2D(CC_Texture0,uv)*tint;}\n";
        program=new(std::nothrow) GLProgram();
        if (!program || !program->initWithByteArrays(vertex,fragment)) { CC_SAFE_RELEASE(program); return false; }
        program->bindAttribLocation("a_shape",3);
        if (!program->link()) { program->release(); return false; }
        program->updateUniforms();
        cache->addGLProgram(program,key);
        program->release();
    }
    uvLocation=glGetUniformLocation(program->getProgram(),"u_bounds");
    if (uvLocation<0) return false;
    const GLfloat data[]={-1,1,-1,-1,1,1,1,-1};
    glGenBuffers(1,&corners);
    if (!corners) return false;
    glBindBuffer(GL_ARRAY_BUFFER,corners);
    glBufferData(GL_ARRAY_BUFFER,sizeof(data),data,GL_STATIC_DRAW);
    glBindBuffer(GL_ARRAY_BUFFER,0);
    gpuProgram=program;
    gpuProgram->retain();
    return true;
#else
    return false;
#endif
}

// GPU lookup is opt-in. A negative phase selects a CPU evaluated particle
// when a live edit or random curve gives it different keys from this table.
bool ParticleRenderer::prepareCurves() {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    if (!_particleCount) return false;
    auto& p=_particles[_particleIdxList[0]];
    if (!p.size.samples || !p.alpha.samples) return false;
    auto& last=_particles[_particleIdxList[_particleCount-1]];
    if (p.size.samples!=last.size.samples || p.alpha.samples!=last.alpha.samples ||
        p.color.samples!=last.color.samples || !(p.color.constColor==last.color.constColor)) return false;
    if (!curveProgram) {
        auto cache=GLProgramCache::getInstance();
        const char* key="wss.lut.v1";
        auto program=cache->getGLProgram(key);
        if (!program) {
            const char* vert=
              "attribute vec2 a_position; attribute vec4 a_texCoord; attribute vec4 a_color; attribute vec4 a_shape;\n"
              "uniform vec4 u_bounds; uniform sampler2D u_curve;\n"
              "varying vec4 tint; varying vec2 uv;\n"
              "void main(){float phase=a_shape.w; vec2 h=a_shape.xy; tint=a_color;\n"
              "if(phase>=0.){float x=(clamp(phase,0.,1.)*511.+.5)/512.;\n"
              "h*=texture2D(u_curve,vec2(x,.25)).r; tint=texture2D(u_curve,vec2(x,.75));}\n"
              "float c=cos(a_shape.z),s=sin(a_shape.z); vec2 pt=a_texCoord.xy+mat2(c,s,-s,c)*(a_position*h);\n"
              "gl_Position=CC_MVPMatrix*vec4(pt,0.,1.);uv=mix(u_bounds.xy,u_bounds.zw,a_position*.5+.5);}\n";
            const char* frag="varying vec4 tint; varying vec2 uv;\nvoid main(){gl_FragColor=texture2D(CC_Texture0,uv)*tint;}\n";
            program=new(std::nothrow) GLProgram();
            if (!program || !program->initWithByteArrays(vert,frag)) {CC_SAFE_RELEASE(program);return false;}
            program->bindAttribLocation("a_shape",3);
            if (!program->link()) {program->release();return false;}
            program->updateUniforms();
            cache->addGLProgram(program,key); program->release();
        }
        curveProgram=program;
        curveProgram->retain();
    }
    if (curveTex && lutSize==p.size.samples && lutAlpha==p.alpha.samples &&
        lutColor==p.color.samples && lutTint==p.color.constColor && lutPremult==_opacityModifyRGB) return true;
    GLfloat data[512*8]={};
    for (int i=0;i<512;++i) {
        float t=i*(100.f/511);
        data[i*4]=p.size.getParticleVarietyValue(t);
        auto color=p.color.getParticleVarietyValue(t);
        float a=float(GLubyte(clampf(p.alpha.getParticleVarietyValue(t),0,255)))/255;
        float scale=(_opacityModifyRGB ? a : 1.f)/255;
        float* out=data+2048+i*4;
        out[0]=color.r*scale;out[1]=color.g*scale;out[2]=color.b*scale;out[3]=a;
    }
    if (!curveTex) glGenTextures(1,&curveTex);
    if (!curveTex) return false;
    GL::activeTexture(GL_TEXTURE1);
    GL::bindTexture2DN(1,curveTex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,512,2,0,GL_RGBA,GL_FLOAT,data);
    GL::bindTexture2DN(1,0);
    GL::activeTexture(GL_TEXTURE0);
    if (glGetError()!=GL_NO_ERROR) { GL::deleteTexture(curveTex);curveTex=0;return false; }
    lutSize=p.size.samples;lutAlpha=p.alpha.samples;lutColor=p.color.samples;
    lutTint=p.color.constColor;lutPremult=_opacityModifyRGB;
    return true;
#else
    return false;
#endif
}

void ParticleRenderer::drawInstances() {
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
    if (!drawnCount) return;
    auto program=lutFrame ? curveProgram : gpuProgram;
    program->use();
    program->setUniformsForBuiltins(cacheTransform);
    if (lutFrame) {
        GL::bindTexture2DN(1,curveTex);
        glUniform1i(glGetUniformLocation(program->getProgram(),"u_curve"),1);
        GL::activeTexture(GL_TEXTURE0);
    }
    const auto& a=_quads[0].bl.texCoords;
    const auto& b=_quads[0].tr.texCoords;
    glUniform4f(lutFrame ? glGetUniformLocation(program->getProgram(),"u_bounds") : uvLocation,a.u,a.v,b.u,b.v);
    GL::bindTexture2D(_texture->getName());
    GL::blendFunc(_blendFunc.src,_blendFunc.dst);
    GL::enableVertexAttribs(GL::VERTEX_ATTRIB_FLAG_POS_COLOR_TEX | (1u<<3));
    glBindBuffer(GL_ARRAY_BUFFER,corners);
    glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_POSITION,2,GL_FLOAT,GL_FALSE,0,0);
    glBindBuffer(GL_ARRAY_BUFFER,_buffersVBO[0]);
    glBufferData(GL_ARRAY_BUFFER,drawnCount*sizeof(Instance),instances.data(),GL_STREAM_DRAW);
    glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_TEX_COORD,4,GL_FLOAT,GL_FALSE,sizeof(Instance),0);
    glVertexAttribPointer(3,4,GL_FLOAT,GL_FALSE,sizeof(Instance),(void*)offsetof(Instance,halfWidth));
    glVertexAttribPointer(GLProgram::VERTEX_ATTRIB_COLOR,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(Instance),(void*)offsetof(Instance,color));
    const GLuint attrs[]={GLProgram::VERTEX_ATTRIB_COLOR,GLProgram::VERTEX_ATTRIB_TEX_COORD,3};
    for (auto a : attrs) glVertexAttribDivisor(a,1);
    glDrawArraysInstanced(GL_TRIANGLE_STRIP,0,4,(GLsizei)drawnCount);
    for (auto a : attrs) glVertexAttribDivisor(a,0);
    if (lutFrame) { GL::bindTexture2DN(1,0); GL::activeTexture(GL_TEXTURE0); }
    glBindBuffer(GL_ARRAY_BUFFER,0);
    GL::enableVertexAttribs(GL::VERTEX_ATTRIB_FLAG_POS_COLOR_TEX);
    CC_INCREMENT_GL_DRAWN_BATCHES_AND_VERTICES(1,drawnCount*4);
#endif
}
}
