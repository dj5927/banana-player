#!/usr/bin/env python3
"""Mock install/update/remove via the exact pinned RGDS Store manager, no live Store or firmware changes."""
import hashlib,json,os,pathlib,shutil,subprocess,sys,tempfile,zipfile
up=pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) not in (3,4): raise SystemExit('Usage: python tools/test-kr-store-coexist.py PATCHED_STORE_SCRIPT RGDS_CATALOG_JSON [--future-original-tile]')
future=len(sys.argv)==4 and sys.argv[3]=='--future-original-tile'
if len(sys.argv)==4 and not future: raise SystemExit('unknown argument')
store_script=pathlib.Path(sys.argv[1]).resolve()
store_catalog=pathlib.Path(sys.argv[2]).resolve()
catalog=json.loads(store_catalog.read_text())
original=next(a for a in catalog['apps'] if a['id']=='bananaplayer')
# Also simulate the upstream's newer bundle basename; the Store copies only basenames.
if future: original['menu']['media']['image']='share/banana-player/bananaplayer-tile.png'
kr=json.loads((up/'packaging/store/catalog-entry.json').read_text())
assert original['release']['github']=='tonywei92/banana-player'
assert all(original['package'][k]!=kr['package'][k] for k in ('root','dest','check'))
assert all(original['menu'][k]!=kr['menu'][k] for k in ('system','folder','entry'))
catalog['apps']=[original,kr]
with tempfile.TemporaryDirectory(prefix='bp-kr-store-fixture-') as tmp:
 t=pathlib.Path(tmp);root=t/'root'; (root/'etc/banana').mkdir(parents=True); (root/'etc/banana/version').write_text('0.8.0.41\n')
 (root/'data/roms/ports').mkdir(parents=True);orig_port=root/'data/roms/ports/Banana Player.sh';orig_port.write_text('untouched user port')
 state=root/'data/home/.config/banana-player_kr/fonts';state.mkdir(parents=True);(state/'reader.ttf').write_bytes(b'userfont')
 share=t/'share';share.mkdir();shutil.copy(store_script,share/'rocknixds-store');(share/'catalog.json').write_text(json.dumps(catalog,ensure_ascii=False))
 version='0.9.12'
 for a in (original,kr):
  icon=share/a['icon'];icon.parent.mkdir(parents=True,exist_ok=True);shutil.copy(up/'packaging/store/icon.png',icon)
  for screen in a['screenshots']:shutil.copy(up/'packaging/store/screen.png',share/screen)
  asset=a['release']['asset'].replace('{version}',version);pkg=t/'dl'/('v'+version)/asset;pkg.parent.mkdir(parents=True,exist_ok=True)
  r=a['package']['root']
  with zipfile.ZipFile(pkg,'w') as z:
   z.writestr(r+'/'+a['package']['check'],'mock binary '+a['id'])
   z.writestr(r+'/VERSION',version+'\n');z.writestr(r+'/launch.sh','#!/bin/sh\nexit 0\n')
   if a['id']==original['id']: z.writestr(r+'/'+a['menu']['media']['image'],b'original tile marker')
   else: z.write(up/'packaging/store/icon.png',r+'/'+a['menu']['media']['image'])
  doc=t/'api'/(a['release']['github']+'.json');doc.parent.mkdir(parents=True,exist_ok=True)
  doc.write_text(json.dumps([{'tag_name':'v'+version,'prerelease':a['id']=='bananaplayer_kr','assets':[{'name':asset,'size':pkg.stat().st_size,'digest':'sha256:'+hashlib.sha256(pkg.read_bytes()).hexdigest()}]}]))
 env=dict(os.environ,RNDS_STORE_PLATFORM='banana',RNDS_STORE_ROOT=str(root),RNDS_STORE_DEVICE='rgds-plus',RNDS_STORE_CATALOG='file://'+str(share/'catalog.json'),RNDS_STORE_MAIN_CATALOG='file://'+str(share/'catalog.json'),RNDS_STORE_API='file://'+str(t/'api')+'/{repo}.json',RNDS_STORE_DOWNLOAD='file://'+str(t/'dl')+'/{tag}/{asset}')
 env.pop('RNDS_STORE_DATA',None)
 def run(*args):
  r=subprocess.run([sys.executable,str(share/'rocknixds-store'),*args],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT);print(args,r.returncode,r.stdout[-450:]);assert r.returncode==0;return r.stdout
 assert run('refresh').strip().endswith('OK')
 for a in (original,kr):assert run('install',a['id']).strip().endswith('DONE '+version)
 tiles=root/'data/store/tiles/images'
 orig_image=tiles/pathlib.Path(original['menu']['media']['image']).name
 kr_image=tiles/pathlib.Path(kr['menu']['media']['image']).name
 assert orig_image != kr_image and orig_image.read_bytes()==b'original tile marker' and kr_image.is_file()
 for a in (original,kr):
  app=root/'data/store/apps'/a['package']['dest'].split('/')[-1]/a['package']['check']
  assert app.read_text()=='mock binary '+a['id'],app
  assert (root/'data/store/tiles'/a['menu']['entry']).exists()
 # Update only the KR artifact, leave original package/tile and both state roots intact.
 version2='0.9.12.1'
 asset=kr['release']['asset'].replace('{version}',version2)
 pkg=t/'dl'/('v'+version2)/asset;pkg.parent.mkdir(parents=True)
 r=kr['package']['root']
 with zipfile.ZipFile(pkg,'w') as z:
  z.writestr(r+'/'+kr['package']['check'],'updated KR');z.writestr(r+'/VERSION',version2+'\n')
  z.writestr(r+'/launch.sh','#!/bin/sh\nexit 0\n')
  z.write(up/'packaging/store/icon.png',r+'/'+kr['menu']['media']['image'])
 doc=t/'api'/(kr['release']['github']+'.json')
 old=json.loads(doc.read_text())
 old.insert(0,{'tag_name':'v'+version2,'prerelease':True,'assets':[{'name':asset,'size':pkg.stat().st_size,'digest':'sha256:'+hashlib.sha256(pkg.read_bytes()).hexdigest()}]})
 doc.write_text(json.dumps(old))
 assert run('refresh').strip().endswith('OK')
 assert run('install',kr['id']).strip().endswith('DONE '+version2)
 assert (root/'data/store/apps/bananaplayer_kr'/kr['package']['check']).read_text()=='updated KR'
 assert (root/'data/store/apps/bananaplayer'/original['package']['check']).read_text()=='mock binary bananaplayer'
 assert (state/'reader.ttf').read_bytes()==b'userfont'
 assert run('remove',kr['id']).strip().endswith('DONE')
 assert (root/'data/store/apps/bananaplayer'/original['package']['check']).exists()
 assert (root/'data/store/tiles'/original['menu']['entry']).exists()
 assert (state/'reader.ttf').read_bytes()==b'userfont'
 assert orig_image.read_bytes()==b'original tile marker'
 assert orig_port.read_text()=='untouched user port'
 assert not (root/'data/store/apps/bananaplayer_kr').exists()
 assert not (root/'data/store/tiles'/kr['menu']['entry']).exists()
 print('PASS: exact patched RGDS Store, independent original/KR install and KR update/remove leaves original and persistent fonts alone (mock artifacts).')
