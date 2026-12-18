# 粒子扩展与编辑器使用说明

## 快速上手

1. 从 `runtime/win32/Debug` 启动原来的 `particleProject.exe`。需要优化构建时运行 `runtime/win32/Release` 的同名文件。两个目录的素材独立，Release 使用仓库的 Resources 副本。
2. 在文件下拉框中选择 `z95_bounce.par`，按 F2 或从窗口系统菜单打开“粒子工具”。单击左上角窗口图标可打开系统菜单。
3. 观察出生、碰撞和死亡数量。将反弹从 0.78 改到 0.3，点“应用并重播”。改变地面 Y 可以调节落点。点击“撤销”还原，点“保存文件”才会写入原文件。
4. 从“示例图册”查看静态缩略图。图册按源码资源生成，选图后回到文件下拉框打开同名文件。

## 飞行射击部件

[逐件播放与下载](showcase/air/index.html) · [动态总览](showcase/air/Air.webp) · [单件资源目录](showcase/air/parts)

文件列表里的 `zzAir_01` 到 `zzAir_18` 各自独立，只有 `zzAir_19_Kill.par` 和 `zzAir_20_Nova.par` 包含完整的爆发与收尾。每个压缩包只含一个粒子文件、对应贴图及说明。预览按部件大小分别取景，短效果为了观察会重复播放。

部件均以局部原点为挂点，前方为正 Y。没有预设飞机、飞行路线、命中坐标或伤害逻辑。游戏负责移动和旋转节点，并在碰撞或状态变化时触发相应效果。打算单独替换一个部件时，直接换它的文件即可。要复制其中一层，打开 F2 的复制和粘贴功能。

| 文件编号与名称 | 播放 | 挂载和触发方式 |
| --- | --- | --- |
| 01 Jet、02 Ribbon | 循环 | 单个推进器、单侧翼尖。左右喷口间距和数量由机型决定 |
| 03 Blink | 单次 | 闪避起点，只绘制光翼 |
| 04 Reticle、05 Charge | 循环 | 锁定框跟随目标中心，蓄力光球跟随枪口 |
| 06 Flash | 单次 | 每次开火在对应枪口触发 |
| 07 Needle、08 Saw、10 Orb、11 Rocket | 循环 | 四种弹体外观，分别为穿甲弹、回旋刃、电浆弹和追踪弹 |
| 09 Lance | 循环 | 光束从下端向上延伸，默认长度约 362。沿 Y 缩放长度，沿 X 调宽度 |
| 12 Trail | 循环 | 弹尾挂点。发出的粒子留在世界空间并自行飘散 |
| 13 Spark、14 Arc | 单次 | 金属火花或电弧，传入实际命中位置 |
| 15 Bubble | 循环 | 护盾本体，中心跟随受保护单位 |
| 16 Deflect、17 Shatter | 单次 | 受击涟漪放在接触点，破盾碎片放在单位中心 |
| 18 Smoke | 循环 | 挂在受损位置，修复后移除 |
| 19 Kill、20 Nova | 单次 | 战机击毁和星芒清屏。清除敌弹仍需由游戏执行 |

循环效果随挂点创建，结束时移除对应粒子节点。只调用 `stopSystem()` 会停止发射，已生成的长寿命粒子仍可能保留。编辑器中按 F2 后点“重播”可重新查看单次效果。

## 星际战舰组合示例

[查看整组实录](showcase/fleet/Fleet.mp4) · [九宫格预览](showcase/fleet/Fleet.webp) · [下载完整素材包](showcase/fleet/FleetFX.zip)

在编辑器文件列表中选择 `zzFleet_10_Duel.par` 即可看双舰交战，按 F2 后点“重播”。选择 ¼× 可以观察破盾和碎片飞散。前九个文件是独立特效，预览视频里的战舰只用于展示挂点，星空也仅作为视频背景。第十个文件内含两艘可编辑的示范舰。

| 单独播放 | 文件 | 可调整的图层 |
| --- | --- | --- |
| [反应堆殉爆](showcase/fleet/zzFleet_01_Reactor.mp4) | zzFleet_01_Reactor.par | Breach 分段起火，Firestorm 控制火球，Shrapnel 控制装甲碎片 |
| [三联脉冲激光](showcase/fleet/zzFleet_02_Lances.mp4) | zzFleet_02_Lances.par | Ray 和 Filament 分别控制外焰与光芯，修改射线时同步调整同编号图层 |
| [蜂巢护盾](showcase/fleet/zzFleet_03_Aegis.mp4) | zzFleet_03_Aegis.par | Deploy 是护盾本体，Shield hit 和 Ripple 控制局部命中和波纹 |
| [蜂群导弹](showcase/fleet/zzFleet_04_Salvo.mp4) | zzFleet_04_Salvo.par | 同编号的 Trail、Tip、Exhaust 使用同一条轨迹，修改时同步调整路径和落点 |
| [跃迁星门](showcase/fleet/zzFleet_05_Gate.mp4) | zzFleet_05_Gate.par | Lock ring 和 Counter 反向转动。用 Infall 的吸力和旋涡调节内吸效果 |
| [纳米维修](showcase/fleet/zzFleet_06_Repair.mp4) | zzFleet_06_Repair.par | Scan 控制扫描光幕，Nanites 控制修复粒子的汇聚 |
| [等离子主炮](showcase/fleet/zzFleet_07_Plasma.mp4) | zzFleet_07_Plasma.par | Charge、Bolt 和 Blast 分别控制蓄力、飞行和爆发，Tail 与 Rings 同步跟随 |
| [双引擎尾焰](showcase/fleet/zzFleet_08_Drive.mp4) | zzFleet_08_Drive.par | 持续循环。两组喷口的局部坐标约为 (−89, 94) 和 (−89, −94)。单独调整 Jet 层的动画帧率可改变脉动节奏 |
| [电磁脉冲](showcase/fleet/zzFleet_09_EMP.mp4) | zzFleet_09_EMP.par | Surge 控制四轮金蓝放电，Discharge 控制放射状电火花 |
| [双舰交战](showcase/fleet/zzFleet_10_Duel.mp4) | zzFleet_10_Duel.par | Cruiser 和 Raider 是舰体，Shatter 是护盾破碎，Finish 是最后两束激光 |

按 1280×720 横屏构图，坐标以画面中心为原点，默认朝右。除双引擎尾焰外均为单次播放。文件中预设了开火、受击位置和时间，接入实战时需由游戏逻辑对齐实际挂点、命中时间和伤害判定。独立拷贝时保留素材包中的 json 和 texture 目录结构，其中包含共用的 nova 和 sea 贴图。

## 捕鱼特效

[四格预览及单独回放](showcase/fishing/Fishing.mp4) · [静态预览](showcase/fishing/preview.png)

四套均为单次触发，按 1280×720 横屏设计，坐标以屏幕中心为原点。选择文件即可播放，按 F2 后点“重播”可再次触发。要看细节，选 ¼× 再重播。视频里的深海底色仅用于演示，文件本身可叠加到鱼场画面。

| 单独播放 | 编辑器文件 | 可调整的图层 |
| --- | --- | --- |
| [BOSS 爆金币](showcase/fishing/zzSea_01_Jackpot.mp4) | zzSea_01_Jackpot.par | Blast coins 向四周抛出金币，Fountain 接力喷出第二波。把 Fountain 的反弹系数从 0.43 降到 0.15 试试。隐藏 King 可预览去掉皇冠后的效果 |
| [全屏连锁雷暴](showcase/fishing/zzSea_02_Storm.mp4) | zzSea_02_Storm.par | 五个落点从中间向两侧引爆。Fork 层控制电弧，Target 和 Ripple 层负责落点和冲击波 |
| [双鲤聚潮](showcase/fishing/zzSea_03_Koi.mp4) | zzSea_03_Koi.par | Sun koi 和 Moon koi 分别控制两条锦鲤。把 Bubbles 的旋涡从 369 调到 0，观察气泡轨迹 |
| [赤焰贯穿炮](showcase/fishing/zzSea_04_Cannon.mp4) | zzSea_04_Cannon.par | Plasma 和 Gold twist 控制两条螺旋光带，Iris 层控制沿线炮环，Impact 控制命中闪光 |

资源依赖为 `texture/sea_*.png` 和共用的 `nova_aura.png`、`nova_dot.png`、`nova_star.png`、`nova_wave.png`。雷暴落点和炮击方向已预设。正式接入战斗时，需根据目标位置设置落点及连线，在游戏逻辑中处理命中和奖励。金币的碰撞事件只代表视觉反弹。

## 组合特效

查看[四格动态预览](showcase/Nova.mp4)或[静态预览](showcase/preview.png)。四套效果均为可编辑的多层文件，使用 `texture/nova_*.png`。已打开的编辑器需要保存当前工作后重启，才能更新文件列表。

| 单独播放 | 编辑器文件 | 选层后按 F2 试调 |
| --- | --- | --- |
| [蚀界星环](showcase/zzFX_01_Eclipse.mp4) | zzFX_01_Eclipse.par | 选 Spiral，把旋涡从 137 调到 −137，观察外围粒子的偏转。两颗追光有独立轨道 |
| [焚天火凤](showcase/zzFX_02_Phoenix.mp4) | zzFX_02_Phoenix.par | 选 Wings，把序列帧速率从 12 调到 8。选 Feathers 改噪声强度，观察火星从羽翼轮廓飘散 |
| [极寒星阵](showcase/zzFX_03_Frost.mp4) | zzFX_03_Frost.par | 选 Comet 1，把路径周期从 4.5 秒改为 3 秒，让一道追光超越另外两道 |
| [雷霆裁决](showcase/zzFX_04_Thunder.mp4) | zzFX_04_Thunder.par | 选 Ricochet，把反弹系数从 0.64 降到 0.2，观察剑尖火星的落点和碰撞次数 |

## 随附特效

| 文件 | 可尝试的操作 |
| --- | --- |
| z95_noise.par | 调大噪声强度，观察火星偏转。频率调节力场随时间变化的速度 |
| z95_attractor.par | 调节目标中心。负吸力向外排斥，目标位置采用发射器局部坐标 |
| z95_vortex.par | 改变旋涡正负号，配合吸力调节盘旋轨迹 |
| z95_bounce.par | 调节反弹系数和地面 Y。0 表示关闭碰撞，1 表示理想弹性。按粒子中心与水平面检测 |
| z95_sheet.par | 替换成规则网格图集，设置行列和每秒帧数，从左上角逐行循环。使用常规绘制 |
| z95_path.par | 在原有的线段发射区编辑多个点。正周期沿折线按距离遍历，周期 0 恢复原来的随机线段发射 |
| z95_mask.par | 在遮罩栏填 texture 目录中的 RGBA PNG 文件名。采样透明度达到阈值的像素中心。遮罩优先于路径和普通区域，大图按最长边约 512 个采样点降采样 |
| z95_lut.par | 等待约两秒观察 GPU 和 LUT 计数。切换 GPU 曲线选项后应用，比较更新耗时和画面 |

## 编辑器

- F2 工具窗支持暂停、重播、单帧推进与 0.25、0.5、1、2 倍速。时间条覆盖 0 至 30 秒，步长为 1/60 秒。向后定位时从头重算，重算期间每次更新最多推进四步。随机效果在重播时可能变化。
- 按层复制，可在另一个文件粘贴为新层。独显、隐藏、播放状态、全局上限和品质属于预览设置。新层需要保存。扩展参数针对渲染层，子发射器请打开其引用的特效编辑。
- 搜索框可查中文参数名或英文配置键。淡入淡出会替换透明度曲线，缩放脉冲会替换大小曲线。拖入 PNG 可复制到 texture 并设为当前贴图，同名文件会询问是否使用已有素材。
- 结束输入后可用 Ctrl+Z、Ctrl+Y、Ctrl+Shift+Z 和 Ctrl+S。标题栏星号表示有未保存内容。扩展参数先点“应用并重播”，未应用的文本草稿不进入自动恢复文件。
- 已提交修改后，每约 15 秒检查一次，写入同目录的 `.par.recover`。切换或关闭窗口可选择保存、放弃或取消。若写入失败，保留原文件并阻止切换。异常退出后再次打开编辑器会询问是否恢复，选择恢复后需手动保存。避免多个编辑器同时写同一文件。
- 面板显示帧率、播放时间、直接渲染层的活跃数量与上限、CPU 更新耗时、提交层数、引擎绘制批次 DC（包括界面）、使用实例化及 LUT 的层数。MiB 估计粒子槽位、索引、顶点和实例缓冲，不包括子层、共享曲线、驱动、贴图和引擎内存。计数器统计本次播放期间收到的事件。

## 游戏接入与兼容

保留 `FileCenter`、`ParticleEmitter`、`ParticleRenderer`、`UpdateHelper` 的源文件与头文件、`mjson`、`ParticleEffects.h`、`ParticleInstances.inl`、`ParticleSimulation.inl` 和资源。工具窗口由 `ParticleDocuments.cpp` 包含 `ParticleTools.inl`，仅用于 Win32 编辑器。游戏工程无需编辑器文件。

未使用扩展的旧版文件继续写入数组。扩展保存格式为 `{"version":2,"emitters":[...]}`，每一层的非默认扩展参数写在 `effects`。文件入口识别数组和 v2 并校验参数，将结果统一为内存中的数组。未知版本会被拒绝。旧客户端不支持 v2，发布新特效之前须同步更新运行库。新增的纹理与示例同时放在 Resources 和运行目录中。

已有 Lua 项目可用原来的 `readJsonDataFromFile` 加载新文件。新增的动态回调数据和策略接口目前通过 C++ 使用。示例见下方。

```cpp
// 以下参数都是可选的。默认上限 0 表示不限，品质默认为 1。
PRender::ParticleRenderer::setBudget(24000);
PRender::ParticleRenderer::setQuality(1.f);
// 若需要自适应，在宿主每帧调用一次，dt 以秒为单位。
PRender::ParticleRenderer::adaptQuality(dt,60.f);

// effect 是已加载的 pp::ParticleEmitter*。
auto layer = effect->getFireProById(1);
if (layer) {
    layer->fx.events = 1;
    layer->fx.vortex = 80;
    layer->fx.priority = 2;
    effect->resetSystem();
}
// 首次渲染层初始化后获取队列。每帧更新完成后消费，避免在粒子迭代中改动容器。
auto queue = effect->eventQueue;
if (queue) {
    for (const auto& event : queue->pending) {
        if (event.kind == PRender::ParticleEvent::Collision) {
            // event.layer 是层 ID，event.position 是局部坐标。
        }
    }
    queue->pending.clear();
}
```

事件支持出生、水平面碰撞和死亡。每个发射器队列最多保留 1024 条，溢出累加 dropped。预热阶段不发送事件，启用事件后运动切回 CPU 以保留准确坐标。

预算限制新发射的渲染粒子。已有粒子自然结束。优先级为 0 至 3，高优先级预留发射空间，3 不参与全局品质降级。密度乘以每层发射率。自动品质默认关闭，每秒根据帧率调节。裁剪半径为 0 表示关闭，正数为屏幕空间的保守包围半径，离屏后停止发射和绘制，已有粒子继续老化。半径须包含移动范围。

Win32 OpenGL 3.3 默认材质在 4096 个活跃粒子时尝试实例化，低于 3584 时退出。GPU 曲线默认关闭，使用 512 个样本近似大小、颜色和透明度，要求大小及透明度有共享曲线且锚点居中。不匹配的粒子回到 CPU 采样。随机曲线继续隔离，使用有界采样缓冲池。运动力场和碰撞在 CPU 上计算。

## 验收

在项目根目录执行以下命令，使用 VS2013 Win32。首次需构建解决方案。

```powershell
& "${env:ProgramFiles(x86)}\MSBuild\12.0\Bin\MSBuild.exe" proj.win32\particleProject.sln /t:Build /p:Configuration=Debug /p:Platform=Win32
.\tests\run.cmd --editor
python tests\verify.py
```

- `--editor` 运行完整的 1500×900 编辑器调度和交换缓冲，打开 test12，预热 3 秒后测约 8 秒。本机标准为均值至少 55 FPS、P95 帧间隔不高于 36 毫秒、平均活粒子在 11000 到 13000 之间。测试前结束其他高负载任务。
- `verify.py` 编译回归程序并在临时目录运行，保存固定种子和固定步长的五帧 RGBA 图像，输出与优化前的 SHA-256 比较结果、空帧数、CPU 更新耗时和需复核清单。该测试只在采样时绘制，不代表完整 FPS。硬件、驱动或资源变动可能改变像素，检查报告再决定是否更新基线。不要自动覆盖基线。
- 可选长稳测试用 `$env:WSS_SOAK='7200'` 后运行 `./tests/run.cmd --gl`，完成后用 `Remove-Item Env:WSS_SOAK` 清除本会话设置。每轮切换六个场景共 720 帧，记录进程专用内存。
- 示例生成脚本为 `tools/make_particle_examples.py`，会重建同名的八个源码示例和三张纹理。用 `python tools/particle_gallery.py <采样目录>` 刷新图册，需要 Pillow。编辑器目录有独立资源，构建只补齐不存在的文件。
