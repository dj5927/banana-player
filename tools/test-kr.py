#!/usr/bin/env python3
"""Verify originals, coverage, names, and package coexistence, not physical handheld behavior."""
import hashlib,json,sys,zipfile,pathlib,tempfile,re
root=pathlib.Path(__file__).resolve().parent.parent
fonts={'RIDIBatang.otf':'f13a49c0815d254ac15e392953a0b056613dec08ceb378e54eeed14c4fda9a54','NanumGothic-Regular.ttf':'76f45ef4a6bcff344c837c95a7dcc26e017e38b5846d5ae0cdcb5b86be2e2d31'}
for name,sha in fonts.items():
    f=root/'assets/fonts'/name
    assert hashlib.sha256(f.read_bytes()).hexdigest()==sha
    try:
        from fontTools.ttLib import TTFont
    except ImportError:
        assert '--bundle' in sys.argv, 'fontTools is required for desktop tests'
    else:
        cmap=TTFont(f).getBestCmap()
        assert all(c in cmap for c in range(0xAC00,0xD7A4))
sd=json.loads((root/'packaging/store/catalog-entry.json').read_text())
assert sd['id']=='bananaplayer-kr' and sd['name']=='바나나플레이어'
assert sd['package']['root']=='BananaPlayer_kr'
assert sd['menu']['system']=='bananaplayerkr'
assert sd['menu']['media']['image']=='share/banana-player_kr/bananaplayer_kr-tile.png'
assert sd['package']['dest'].endswith('/bananaplayer_kr')
assert sd['menu']['folder'].endswith('/bananaplayer_kr')
assert sd['release']['github']=='dj5927/banana-player'
assert sd['release']['asset']=='BananaPlayer_kr-{version}-aarch64.zip'
assert '/data/home/.config/banana-player_kr' in (root/'src/main.cpp').read_text()
assert all(n in (root/'src/textreader.cpp').read_text() for n in fonts)
assert 'userFontsDir' in (root/'src/textreader.cpp').read_text()
assert 'TXT_FONTS = 8' in (root/'src/textreader.h').read_text()
assert 'bp_kr_s' in (root/'src/web/server.cpp').read_text()
assert 'bp_kr:' in (root/'web/js/store.js').read_text()
assert 'bp_kr-theme' in (root/'web/index.html').read_text()
assert 'bp-kr-dashboard' in (root/'web/js/onetab.js').read_text()
assert '8180' in (root/'src/web/server.h').read_text()
if '--bundle' in sys.argv:
    zip_path,=list((root/'dist').glob('BananaPlayer_kr-*-aarch64.zip'))
    expected_version=re.search(r'project\(banana-player VERSION ([0-9.]+)',(root/'CMakeLists.txt').read_text())[1]
    assert zip_path.name == f'BananaPlayer_kr-{expected_version}-aarch64.zip'
    with zipfile.ZipFile(zip_path) as z:
        names=set(z.namelist())
        assert z.testzip() is None
        assert '바나나플레이어.sh' in names
        assert 'media/box/바나나플레이어.png' in names
        assert 'BananaPlayer_kr/'+sd['menu']['media']['image'] in names
        assert 'BananaPlayer_kr/share/banana-player_kr/bananaplayer-tile.png' not in names
        for n in ('바나나플레이어.sh','media/box/바나나플레이어.png'):
            assert z.getinfo(n).flag_bits & 0x800, 'Korean path must use ZIP UTF-8 flag'
        for n in ('바나나플레이어.sh','BananaPlayer_kr/launch.sh','BananaPlayer_kr/bin/banana-player_kr'):
            assert (z.getinfo(n).external_attr >> 16) & 0o100, 'Missing executable mode: '+n
        elf=z.read('BananaPlayer_kr/bin/banana-player_kr')[:20]
        assert elf[:6] == b'\x7fELF\x02\x01' and int.from_bytes(elf[18:20],'little')==183, 'Expected little-endian AArch64 ELF'
        assert not any(n.startswith('BananaPlayer/') or n=='Banana Player.sh' for n in names)
        for n,h in fonts.items():
            assert hashlib.sha256(z.read('BananaPlayer_kr/share/banana-player_kr/fonts/'+n)).hexdigest()==h
        for n in ('RIDIBatang-OFL.txt','NanumGothic-OFL.txt'):
            assert 'BananaPlayer_kr/share/banana-player_kr/licenses/'+n in names
        with tempfile.TemporaryDirectory(prefix='bp-kr-archive-proof-') as tmp:
            z.extractall(tmp)
            rootdir=pathlib.Path(tmp)
            assert (rootdir/'바나나플레이어.sh').is_file()
            assert (rootdir/'media/box/바나나플레이어.png').is_file()
            assert not (rootdir/'Banana Player.sh').exists()
            assert (rootdir/'BananaPlayer_kr/VERSION').read_text().strip() == expected_version

print('KR FONT AND PACKAGE ISOLATION PASS')
