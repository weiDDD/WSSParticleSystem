"""Run the Win32 GL suite, compare captured frames and report update costs."""
from pathlib import Path
import hashlib, json, os, re, statistics, subprocess, tempfile, sys

root=Path(__file__).resolve().parents[1]
reference=json.loads((root/'tests/win32-reference.json').read_text())
def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()

def check(out,log):
    bad=[]
    blank=0
    for name,expected in reference['frames'].items():
        file=out/name
        if not file.is_file() or digest(file)!=expected:
            bad.append(name)
        elif not any(file.read_bytes()):
            blank+=1
    print('Compared',len(reference['frames']),'frames;',blank,'blank;',len(bad),'different.')
    for name in bad:
        print('REVIEW',name)
    for name in ('attractor','bounce','mask','noise','path','sheet','vortex','lut'):
        frames=list(out.glob('z95_'+name+'.par.*.rgba'))
        if len(frames)!=5 or not any(any(f.read_bytes()) for f in frames):
            bad.append(name)
            print('Missing effect preview:',name)
    costs=[float(v) for v in re.findall(r'test12\.par: .*? ([0-9.]+) ms/update',log)]
    if not costs:
        raise RuntimeError('Missing test12 benchmark')
    ms=statistics.median(costs)
    limit=reference['test12_update_ms']*1.20
    print('test12 CPU %.3f ms, local limit %.3f ms'%(ms,limit))
    if ms>limit:
        print('REVIEW test12 update time. Repeat on an idle machine.')
        bad.append('test12 update time')
    (out/'result.json').write_text(json.dumps(dict(ms=ms,review=bad,blank=blank),indent=2))
    return int(bool(bad))

if __name__=='__main__':
    sys.stdout.reconfigure(errors='replace')
    out=Path(tempfile.mkdtemp(prefix='WSS-frames-'))
    print('Frames and report:',out,flush=True)
    env=dict(os.environ,WSS_CAPTURE=str(out))
    with (out/'run.log').open('wb') as log:
        rc=subprocess.call(['cmd.exe','/d','/c',r'tests\run.cmd','--gl'],cwd=root,env=env,
                           stdout=log,stderr=subprocess.STDOUT)
    data=(out/'run.log').read_text(encoding='utf8',errors='replace')
    if rc:
        print(data[-2000:])
        sys.exit(rc)
    sys.exit(check(out,data))
