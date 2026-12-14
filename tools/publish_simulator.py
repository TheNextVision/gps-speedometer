"""Publish only built simulator files, refusing any existing unrelated Pages site."""
import base64
import json
from pathlib import Path
import subprocess
import urllib.request
import urllib.error

REPO='TheNextVision/gps-speedometer'
ROOT=Path(__file__).resolve().parents[1]


def main():
    credential=subprocess.run(['git','credential','fill'],input='protocol=https\nhost=github.com\n\n',capture_output=True,text=True,check=True)
    values=dict(line.split('=',1) for line in credential.stdout.splitlines() if '=' in line)
    def api(path,method='GET',body=None):
        request=urllib.request.Request('https://api.github.com/repos/'+REPO+path,method=method,headers={'Authorization':'Bearer '+values['password'],'Accept':'application/vnd.github+json','Content-Type':'application/json'},data=None if body is None else json.dumps(body).encode())
        with urllib.request.urlopen(request) as response:
            return json.load(response)
    repo=api('')
    if not repo['private']: raise RuntimeError('Expected private repository; visibility will never be changed')
    try:
        pages=api('/pages')
    except urllib.error.HTTPError as error:
        if error.code!=404: raise
        pages=None
    if pages and pages.get('source')!={'branch':'simulator-pages','path':'/'}:
        raise RuntimeError('Existing Pages configuration is unrelated; refusing replacement')
    branch=None
    try: branch=api('/git/ref/heads/simulator-pages')
    except urllib.error.HTTPError as error:
        if error.code!=404: raise
    files=sorted((ROOT/'simulator-dist').iterdir())
    expected={'.nojekyll','index.html','model.js','settings.js','offline.js','sw.js','manifest.webmanifest','apple-touch-icon.png','icon-192.png','icon-512.png'}
    if {file.name for file in files}!=expected: raise RuntimeError('Unexpected deployment files')
    tree=[]
    for file in files:
        blob=api('/git/blobs','POST',{'content':base64.b64encode(file.read_bytes()).decode(),'encoding':'base64'})
        tree.append({'path':file.name,'mode':'100644','type':'blob','sha':blob['sha']})
    tree=api('/git/trees','POST',{'tree':tree})
    commit=api('/git/commits','POST',{'message':'Publish standalone offline GPS simulator','tree':tree['sha'],'parents':[branch['object']['sha']] if branch else []})
    if branch: api('/git/refs/heads/simulator-pages','PATCH',{'sha':commit['sha'],'force':False})
    else: api('/git/refs','POST',{'ref':'refs/heads/simulator-pages','sha':commit['sha']})
    if not pages:
        pages=api('/pages','POST',{'source':{'branch':'simulator-pages','path':'/'},'build_type':'legacy'})
    print(json.dumps({'commit':commit['sha'],'url':pages.get('html_url'),'private':api('')['private']}))


if __name__=='__main__':
    try: main()
    except urllib.error.HTTPError as error:
        print(f'GitHub HTTP {error.code}: {error.read().decode()}')
        raise SystemExit(1)
