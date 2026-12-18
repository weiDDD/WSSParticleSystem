"""Build a self-contained contact sheet from the GL regression framebuffer dumps."""
from pathlib import Path
from PIL import Image
import base64, html, io, json, sys
root=Path(__file__).resolve().parents[1]
frames=Path(sys.argv[1])
air=json.loads((root/'tools/air_effects.json').read_text(encoding='utf8'))
parts={name:(v['title'],v['note']) for name,v in air.items() if v['group']!='完整特效'}
finished={name:(v['title'],v['note']) for name,v in air.items() if v['group']=='完整特效'}
fleet={
    'zzFleet_10_Duel.par':('双舰交战','完整演示。三轮齐射破盾后，双束激光引爆敌舰。'),
    'zzFleet_01_Reactor.par':('反应堆殉爆','多点起火、冲击波和装甲碎片。选 Firestorm 调整火球帧率。'),
    'zzFleet_02_Lances.par':('三联脉冲激光','三束红色激光连续两轮集火，Ray 为外焰，Filament 为光芯。'),
    'zzFleet_03_Aegis.par':('蜂巢护盾','五次定点拦截。Shield hit 控制命中区域，Ripple 控制波纹。'),
    'zzFleet_04_Salvo.par':('蜂群导弹','六条独立弧线。Trail、Tip 和 Exhaust 同编号图层共用一条轨迹。'),
    'zzFleet_05_Gate.par':('跃迁星门','两层旋转门环和向内汇聚的粒子。选 Infall 调节吸力。'),
    'zzFleet_06_Repair.par':('纳米维修','扫描光幕、修复标记和纳米粒子。选 Nanites 调节旋涡。'),
    'zzFleet_07_Plasma.par':('等离子主炮','蓄力、电球飞行和落点爆发。Tail 和 Rings 控制沿途残影。'),
    'zzFleet_08_Drive.par':('双引擎尾焰','持续循环。两个 Jet 图层分别控制左右引擎的火焰动画。'),
    'zzFleet_09_EMP.par':('电磁脉冲','交替扩张的金蓝色电弧。Surge 控制四轮放电。')
}
fishing={
    'zzSea_01_Jackpot.par':('BOSS 爆金币','选 Fountain 调节金币反弹，选 King 隐藏皇冠。'),
    'zzSea_02_Storm.par':('全屏连锁雷暴','五个落点依次引爆。选 Fork 图层调节电弧帧率。'),
    'zzSea_03_Koi.par':('双鲤聚潮','选 Bubbles 调节吸力和旋涡，观察气泡汇聚。'),
    'zzSea_04_Cannon.par':('赤焰贯穿炮','选 Plasma 和 Gold twist 调节双螺旋的流动速度。')
}
composites={
    'zzFX_01_Eclipse.par':('蚀界星环','两颗追光沿椭圆绕行。选中 Spiral 层调节吸力和旋涡。'),
    'zzFX_02_Phoenix.par':('焚天火凤','16 帧展翼动画。选中 Feathers 层调节羽翼遮罩和气流噪声。'),
    'zzFX_03_Frost.par':('极寒星阵','三重追光穿过反向旋转的冰晶。调节 Comet 1 的路径周期。'),
    'zzFX_04_Thunder.par':('雷霆裁决','电弧序列帧叠加冲击波。调节 Ricochet 的反弹系数，观察碰撞计数。')
}
titles={
    'noise':('噪声力场','调整噪声强度和频率，观察火星的偏转。'),
    'attractor':('吸引器','改变中心坐标，负吸力可以把粒子推开。'),
    'vortex':('旋涡','旋涡控制切向加速度，负数反向旋转。'),
    'bounce':('碰撞与事件','改变地面高度与反弹系数，观察碰撞计数。'),
    'sheet':('序列帧','四列两行的波纹图集，以每秒 12 帧播放。'),
    'path':('多点路径','调整线段发射区的控制点与遍历周期。'),
    'mask':('图片区域','换一张带透明通道的 PNG，或改变透明阈值。'),
    'lut':('GPU 曲线','等粒子数量达到 4096，查看 LUT 指示。')
}
wide={**fleet, **fishing}
rig=json.loads((root/'tools/rig_effects.json').read_text(encoding='utf8'))
modules={name:(v['title'],v['note']) for name,v in rig.items()}
weapon=json.loads((root/'tools/weapon_effects.json').read_text(encoding='utf8'))
weapons={name:(v['title'],v['note']) for name,v in weapon.items()}
descriptions={**weapons, **modules, **parts, **finished, **wide, **composites}
def preview(name):
    shots=[]
    ticks=(30,15,60,3,90) if name in wide else (60,30,15,90,3)
    if name in ('zzFleet_01_Reactor.par','zzFleet_02_Lances.par'):
        ticks=(15,30,60,3,90)
    if name in weapon:
        ticks=(weapon[name]['tick'],3,6,9,15,30)
    if name in rig:
        ticks=(rig[name]['tick'],6,9,3,15,30)
    if name in air:
        ticks=(air[name]['tick'],15,6,9,3,30,60)
    for tick in ticks:
        f=frames/(name+'.'+str(tick)+'.rgba')
        if not f.exists():continue
        pixels=f.read_bytes()
        if not any(pixels):continue
        img=Image.frombytes('RGBA',(256,256),pixels).transpose(Image.Transpose.FLIP_TOP_BOTTOM).convert('RGB')
        if name in wide:
            img=img.crop((0,56,256,200))
        shots.append((img,tick))
    if not shots:return '<div>请在编辑器中查看</div>'
    img,tick=shots[0]
    file=io.BytesIO()
    img.save(file,format='PNG',optimize=True)
    src=base64.b64encode(file.getvalue()).decode('ascii')
    return f'<img alt="{tick/30:.1f} 秒时的渲染结果" src="data:image/png;base64,{src}">'
page=['''<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>WSS · 特效图册</title>
<style>
*{box-sizing:border-box}body{margin:0 auto;padding:36px 5% 60px;background:#0c1019;color:#f0f4ff;font:15px/1.6 "Microsoft YaHei",sans-serif;max-width:1430px}
h1{font-size:34px;letter-spacing:1px;margin:8px 0}small,code{color:#77e5d9}p{color:#adbbd3;margin:5px 0 10px}
input{background:#161f31;border:1px solid #344663;border-radius:9px;padding:12px;color:white;width:min(100%,380px)}
main{display:grid;gap:18px;grid-template-columns:repeat(auto-fill,minmax(245px,1fr))}
article{overflow:hidden;border-radius:14px;background:#161f30;border:1px solid #253145}
article img,article div{display:block;width:100%;aspect-ratio:1;background:#000;object-fit:cover}
main.wide article img,main.wide article div{aspect-ratio:16/9}
article div{display:grid;place-items:center;color:#687990}section{padding:14px 17px}b{font-size:18px;display:block;margin-bottom:6px}
code{word-break:break-all;font-size:14px}
</style><small>WSS PARTICLE SYSTEM &nbsp; / &nbsp; OPENGL</small><h1>特效图册</h1>
<p>按文件名在编辑器内打开，按 F2 调整参数。缩略图取自固定时间点的实际渲染，编辑后不会自动刷新。</p>
<input type=search placeholder="搜索特效或文件名" oninput="document.querySelectorAll('article').forEach(a=>a.hidden=!a.innerText.toLowerCase().includes(this.value.toLowerCase()))">''']
for group,names in [("武器 · 激光、导弹与连锁闪电",weapons),
                    ("模块战机 · 成长战斗与试飞",modules),
                    ('飞行射击 · 独立部件',parts),('飞行射击 · 完整特效',finished),
                    ('星际战舰 · 组合示例与双舰交战演示',fleet),
                    ('捕鱼特效 · 单次播放，按 F2 后点“重播”',fishing),('组合特效',composites),('扩展示例',['z95_'+x+'.par' for x in titles]),
                    ('原有特效',sorted(f.name for f in (root/'Resources/json').glob('*.par') if not f.name.startswith('z95_') and f.name not in descriptions))]:
    page.append('<h2>'+group+'</h2>'+('<main class="wide">' if names is fishing or names is fleet else '<main>'))
    for name in names:
        title,desc=titles.get(name[4:-4],('','')) if name.startswith('z95_') else descriptions.get(name,('',''))
        page.append(f'<article>{preview(name)}<section><b>{title}</b><code>{html.escape(name)}</code><p>{desc}</p></section></article>')
    page.append('</main>')
page.append('</html>')
(root/'Resources/particle-gallery.html').write_text(''.join(page),encoding='utf8')
