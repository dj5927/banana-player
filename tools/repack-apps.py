#!/usr/bin/env python3
"""Repackage the verified Ports/Store bundle for direct SD root Apps installation."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import copy, hashlib, sys, stat
p=Path(sys.argv[1])
assert p.name.endswith('-aarch64.zip')
o=p.with_name(p.name.replace('-aarch64.zip','-Apps-SD.zip'))
base='store/apps/bananaplayer_kr/'
wrapper=b'#!/bin/sh\n# Banana Player KR: Apps shelf (BananaOS)\nexec \'/data/store/apps/bananaplayer_kr/launch.sh\' "$@"\n'
with ZipFile(p) as z, ZipFile(o,'w',compression=ZIP_DEFLATED,compresslevel=9) as out:
    for i in z.infolist():
        if not i.filename.startswith('BananaPlayer_kr/'): continue
        assert not stat.S_ISLNK(i.external_attr>>16)
        j=copy.copy(i); j.filename=base+i.filename[len('BananaPlayer_kr/'):]
        out.writestr(j,z.read(i),compress_type=ZIP_DEFLATED,compresslevel=9)
    def put(name,data,mode):
        i=ZipInfo(name);i.create_system=3;i.external_attr=(stat.S_IFREG|mode)<<16
        out.writestr(i,data,compress_type=ZIP_DEFLATED,compresslevel=9)
    put('store/tiles/바나나플레이어.sh',wrapper,0o755)
    put('store/tiles/media/box/바나나플레이어.png',z.read('BananaPlayer_kr/share/banana-player_kr/bananaplayer_kr-tile.png'),0o644)
with ZipFile(p) as z, ZipFile(o) as out:
    assert out.testzip() is None
    n=0
    for i in z.infolist():
        if i.filename.startswith('BananaPlayer_kr/'):
            j=out.getinfo(base+i.filename[len('BananaPlayer_kr/'):])
            assert out.read(j)==z.read(i) and j.external_attr==i.external_attr
            n+=1
    assert len(out.infolist())==n+2
    assert out.read('store/tiles/바나나플레이어.sh')==wrapper
    assert out.getinfo('store/tiles/바나나플레이어.sh').flag_bits&0x800
    assert not any('gamelist.xml' in i.filename or i.filename.startswith(('roms/ports/','home/','banana/')) for i in out.infolist())
sha=hashlib.sha256(o.read_bytes()).hexdigest()
Path(str(o)+'.sha256').write_text(f'{sha}  {o.name}\n')
print('Apps SD package verified:',o.name,sha)
