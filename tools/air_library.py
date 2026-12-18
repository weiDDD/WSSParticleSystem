"""Build the local flight FX catalog and one independently usable zip per file."""
from pathlib import Path
from collections import defaultdict
from html import escape
from zipfile import ZipFile, ZIP_DEFLATED
import json

root = Path(__file__).resolve().parents[1]
assets = root / 'Resources'
out = root / 'showcase/air'
catalog = json.loads(Path(__file__).with_name('air_effects.json').read_text(encoding='utf8'))


def package(file, info):
    doc = json.loads((assets / 'json' / file).read_text(encoding='utf8'))
    layers = doc['emitters']
    if not layers or len({layer['isLoop'] for layer in layers}) != 1:
        raise ValueError(f'{file} must have one playback mode')
    textures = set()
    for layer in layers:
        if layer['parType'] != 'render' or layer.get('emitterFileName'):
            raise ValueError(f'{file} must work without another emitter')
        if layer.get('effects', {}).get('pathSeconds'):
            raise ValueError(f'{file} cannot depend on a scripted flight path')
        textures.add(layer['texName'])
        mask = layer.get('effects', {}).get('mask')
        if mask:
            textures.add(mask)
    mode = '循环' if layers[0]['isLoop'] else '单次'
    stem = Path(file).stem
    for ext in ['mp4', 'png']:
        if not (out / 'media' / f'{stem}.{ext}').is_file():
            raise FileNotFoundError(f'Capture media for {stem} before publishing')
    with ZipFile(out / 'parts' / f'{stem}.zip', 'w', compression=ZIP_DEFLATED) as z:
        z.write(assets / 'json' / file, f'json/{file}')
        for tex in sorted(textures):
            if not (assets / tex).resolve().is_relative_to((assets / 'texture').resolve()):
                raise ValueError(tex)
            z.write(assets / tex, tex)
        z.writestr('README.txt', f"{info['title']} · {mode} · {file}\n\n{info['note']}\n\n"
                   "将 json 和 texture 中的文件按原目录放入支持扩展功能的 WSS 粒子编辑器，已有同名且内容相同的贴图可以跳过。\n"
                   "重新打开编辑器并选择该文件，按 F2 后可重播。默认前方为正 Y，画面原点对齐挂点。\n")
    return f"""<article id="{stem}">
      <video controls muted playsinline loop preload="none" aria-label="{escape(info['title'])}"
        src="media/{stem}.mp4" poster="media/{stem}.png"></video>
      <div><small>{mode}　/　{len(layers)} 层</small><h3>{escape(info['title'])}</h3>
      <code>{stem}.par</code><p>{escape(info['note'])}</p>
      <a download href="parts/{stem}.zip">下载此项　↓</a></div></article>"""


def build():
    (out / 'parts').mkdir(parents=True, exist_ok=True)
    groups = defaultdict(list)
    for file, info in catalog.items():
        groups[info['group']].append(package(file, info))
    page = ['''<!doctype html><html lang="zh-CN"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>飞行射击 · 独立特效库</title>
<style>
*{box-sizing:border-box}body{max-width:1410px;margin:auto;background:#090e17;color:#edf6ff;padding:44px 5% 80px;font:15px/1.65 "Microsoft YaHei",sans-serif}
h1{font-size:clamp(28px,4vw,46px);margin:6px 0}h2{font-size:22px;margin:36px 0 14px}h3{font-size:20px;margin:4px 0}
header{padding:0 0 24px;border-bottom:1px solid #27354b}
nav{display:flex;gap:10px;flex-wrap:wrap}nav a{padding:6px 13px;background:#19263b;border-radius:6px}
a,small{color:#70f0dc;text-decoration:none}a:hover{text-decoration:underline}
code{color:#97c5ff;overflow-wrap:anywhere}p{color:#afbdd3;margin:6px 0 18px}
section{display:grid;grid-template-columns:repeat(auto-fill,minmax(min(250px,100%),1fr));gap:16px}
article{border:1px solid #263448;border-radius:13px;overflow:hidden;background:#131d2c;display:flex;flex-direction:column}
video{display:block;width:100%;aspect-ratio:1;background:black}
article div{padding:16px 19px 20px;display:flex;flex-direction:column;flex:1}article a{margin-top:auto}
</style><header><small>WSS　 /　 FLIGHT FX</small><h1>飞行射击特效库</h1>
<p>18 个独立部件，2 个完整效果。点播放查看引擎实录，每个下载包只含一个粒子文件、用到的贴图和挂点说明。</p>
<p>短效果在视频中重复触发，编辑器按卡片标记的模式播放。各项按画面大小单独取景，实际尺寸以编辑器为准。</p>''']
    page.append('<nav>'+''.join(f'<a href="#g{i}">{escape(title)}</a>' for i, title in enumerate(groups))+'</nav></header>')
    for i, (title, cards) in enumerate(groups.items()):
        page.append(f'<h2 id="g{i}">{escape(title)}</h2><section>'+''.join(cards)+'</section>')
    page.append('</html>')
    (out / 'index.html').write_text('\n'.join(page), encoding='utf8')


if __name__ == '__main__':
    build()
