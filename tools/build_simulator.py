"""Build only the standalone simulator assets; firmware remains the UI source."""
from pathlib import Path
import hashlib
import json
import re
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'simulator-dist'


def build():
    OUT.mkdir(exist_ok=True)
    source = (ROOT / 'include/html_code.h').read_text(encoding='utf-8-sig')
    html = re.search(r'R"=====\((.*?)\)====="', source, re.S).group(1)
    # Compile the existing UI against a local transport, never a real socket.
    html = html.replace("new WebSocket(scheme + location.hostname + ':81')", 'new SimulatorSocket()')
    html = html.replace("        const scheme = location.protocol === 'https:' ? 'wss://' : 'ws://';\n", '')
    html = html.replace('<script src="/settings.js"></script>', '<script src="./model.js"></script><script src="./settings.js"></script>')
    html = html.replace('/apple-touch-icon.png?v=503bf8de', './apple-touch-icon.png').replace('/favicon.png?v=503bf8de', './icon-192.png')
    html = html.replace('<title>GPS Speedometer</title>', '<title>GPS Speedometer Simulator</title>\n<link rel="manifest" href="./manifest.webmanifest">')
    html = html.replace('content="GPS Speedometer"', 'content="GPS Simulator"')
    html = html.replace('</body>', '<script src="./offline.js"></script></body>')
    html = html.replace('<head>', '<head>\n<meta http-equiv="Content-Security-Policy" content="default-src \'self\'; script-src \'self\' \'unsafe-inline\'; style-src \'self\' \'unsafe-inline\'; img-src \'self\' data:; connect-src \'none\'; worker-src \'self\'; manifest-src \'self\'; object-src \'none\'; base-uri \'self\'; form-action \'none\'">', 1)
    model = (ROOT / 'tools/preview.js').read_text(encoding='utf-8')
    model = model.replace('sessionStorage', 'localStorage').replace('gps-speedometer-preview-v2', 'gps-speedometer-simulator-v1')
    model = model.replace('window.WebSocket = PreviewWebSocket;', 'window.SimulatorSocket = PreviewWebSocket;')
    model = model.replace("caption.textContent=t('Lokale Vorschau · Simulierte GPS-Daten · ');", "caption.textContent='GPS Simulator · Demo · ';")
    # Throttle writes; persist immediately when leaving/backgrounding the app.
    model = model.replace('    function save() {', '    let lastSave=0;\n    function save(force=false) {\n        if (!force && Date.now()-lastSave<1000) return;\n        lastSave=Date.now();')
    model = model.replace('    const clamp01', "    window.addEventListener('pagehide',()=>save(true));\n    document.addEventListener('visibilitychange',()=>{if(document.hidden)save(true);});\n    const clamp01")
    (OUT / 'index.html').write_text(html, encoding='utf-8')
    (OUT / 'model.js').write_text(model, encoding='utf-8')
    (OUT / 'settings.js').write_text("try { window.rcDefaultLanguage=localStorage.getItem('gps-device-language')==='en'?'en':'de'; } catch (_) { window.rcDefaultLanguage='de'; }", encoding='utf-8')
    for name in ('offline.js',):
        (OUT / name).write_bytes((ROOT / 'simulator' / name).read_bytes())
    icon = Image.open(ROOT / 'assets/icons/apple-touch-icon.png').convert('RGB')
    for name, size in [('apple-touch-icon.png',180),('icon-192.png',192),('icon-512.png',512)]:
        icon.resize((size,size),Image.Resampling.LANCZOS).save(OUT / name)
    manifest = dict(id='./', name='GPS Speedometer Simulator', short_name='GPS Simulator', start_url='./', scope='./', display='standalone', background_color='#101816', theme_color='#101816', lang='de', icons=[dict(src=f'./icon-{s}.png',sizes=f'{s}x{s}',type='image/png',purpose='any') for s in (192,512)])
    (OUT / 'manifest.webmanifest').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
    (OUT / '.nojekyll').write_text('',encoding='utf-8')
    names=['index.html','model.js','settings.js','offline.js','manifest.webmanifest','apple-touch-icon.png','icon-192.png','icon-512.png','.nojekyll']
    version=hashlib.sha256(b''.join((OUT/n).read_bytes() for n in names)+(ROOT/'simulator/sw.js').read_bytes()).hexdigest()[:16]
    worker=(ROOT/'simulator/sw.js').read_text(encoding='utf-8').replace('__VERSION__',version).replace('__FILES__',json.dumps(['./'+n for n in names]))
    (OUT/'sw.js').write_text(worker,encoding='utf-8')
    print(f'Simulator {version}: {len(names)+1} files in {OUT}')


if __name__ == '__main__':
    build()
