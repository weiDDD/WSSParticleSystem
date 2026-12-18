// Only included by tests/run.cmd --editor. Keep the normal scene and swap loop.
static LARGE_INTEGER frequency={},start={},last={};
static FILE* file=nullptr;
static double frames[2048],total=0,updates=0,particles=0;
static int count=0;
LARGE_INTEGER now;
QueryPerformanceCounter(&now);
if (!file) {
    file=fopen("editor-fps.txt","wb");
    if (!file || !QueryPerformanceFrequency(&frequency)) ExitProcess(1);
    start=last=now;
    if (!uiView->openDocument("json/test12.par")) ExitProcess(2);
    auto screen=Director::getInstance()->getOpenGLView()->getFrameSize();
    fprintf(file,"GPU=%s %.0fx%.0f\n",glGetString(GL_RENDERER),screen.width,screen.height);
    srand(12345);
} else {
    double elapsed=double(now.QuadPart-start.QuadPart)/frequency.QuadPart;
    const double ms=1000.*(now.QuadPart-last.QuadPart)/frequency.QuadPart;
    last=now;
    auto effect=uiView->getSignalPar();
    auto group=effect->getChildrenParById(1);
    if (elapsed>3 && group && count<2048) {
        frames[count++]=ms;
        total+=ms;updates+=effect->updateMs;particles+=group->getParticleCount();
    }
    if (elapsed>=11) {
        if (!count) ExitProcess(3);
        std::sort(frames,frames+count);
        const double fps=1000.*count/total,p95=frames[count*95/100];
        fprintf(file,"test12 FPS %.2f P95 %.2f ms, update %.2f ms, %.0f live, %d frames\n",
                fps,p95,updates/count,particles/count,count);
        fclose(file);
        ExitProcess((fps>=55 && p95<=36 && particles/count>11000 && particles/count<13000)?0:4);
    }
}
