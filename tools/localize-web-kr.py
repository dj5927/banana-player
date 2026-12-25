from pathlib import Path
import re
root=Path(__file__).resolve().parent.parent
mapping=dict(line.replace(r'\s',' ').split('\t',1) for line in (root/'tools/kr-ui.tsv').read_text().splitlines() if '\t' in line)
mapping.update({
'Videos':'동영상','Music':'음악','Books':'책','Manga':'만화','Home':'홈','Settings':'설정','Welcome':'환영합니다','Recent':'최근 항목','Quick actions':'빠른 작업','Ways to start':'시작하기','Files':'파일','Browse Files':'파일 찾아보기','Handheld':'게임기','On handheld':'게임기에서','On the handheld':'게임기에서','This browser':'이 브라우저','Same Wi-Fi':'같은 Wi-Fi','Source':'소스','Upload files':'파일 업로드','Open player':'플레이어 열기','Open the player':'플레이어 열기','Open on handheld':'게임기에서 열기','Open on the handheld':'게임기에서 열기','Read here instead':'여기에서 읽기','Back to Books':'책 목록으로','Download':'다운로드','Bookmark this page':'이 페이지 책갈피','Contents and bookmarks':'목차와 책갈피','Where in the book':'책 속 위치','This book couldn’t be opened here.':'이곳에서 책을 열 수 없습니다.','This book has no contents list.':'목차가 없는 책입니다.','Nothing playing':'재생 중인 항목 없음','Recently used':'최근 사용','Finished':'완료','Liked':'좋아요','Main':'메인','Sections':'구역','Now playing':'재생 중','Search library':'라이브러리 검색','New playlist':'새 재생목록','Your handheld':'내 게임기','Sign out':'로그아웃','Reload':'다시 불러오기','Reconnecting to your handheld…':'게임기에 다시 연결하는 중…','Not encrypted: home Wi-Fi only':'암호화되지 않은 연결: 집 Wi-Fi에서만 사용','Not encrypted: use it on your home Wi-Fi only.':'암호화되지 않은 연결입니다. 집 Wi-Fi에서만 사용하세요.','OR TYPE THE PIN':'또는 PIN 입력','Quickest':'가장 빠른 방법','START':'시작','Scan the QR on your handheld':'게임기의 QR 코드 스캔',"Point your phone's camera at its bottom screen. It signs you in.":'휴대폰 카메라로 하단 화면의 QR 코드를 스캔하면 로그인됩니다.','Signed out: a new PIN was made on your handheld.':'게임기에서 새 PIN을 생성하여 로그아웃됐습니다.','You were signed out. Enter the PIN to continue.':'로그아웃되었습니다. PIN을 입력하세요.','Grid':'격자','List':'목록','View':'보기','How the two work together':'두 기기의 연동 방식','Keep play history':'재생 기록 유지','Play history is off':'재생 기록이 꺼져 있습니다','Nothing played yet':'아직 재생한 항목이 없습니다','Nothing of that kind in Recent yet.':'이 종류의 최근 항목은 아직 없습니다.','Play on':'재생 기기','Playing':'재생 중','More about Recent':'최근 항목 자세히','Network':'네트워크','Add connection':'연결 추가','From the start':'처음부터','Text':'텍스트','Smaller text':'글자 작게','Larger text':'글자 크게','Layout':'배치','Margins':'여백','Spacing':'줄 간격','Done':'완료','Back to the page':'페이지로 돌아가기','Previous part':'이전 부분','The end':'끝','This part is still on the handheld':'이 부분은 게임기에 있습니다','Try again':'다시 시도','It isn’t answering: asleep, or off Wi-Fi. Wake it and try again. Your place is sent when it is back.':'게임기가 응답하지 않습니다. 절전 또는 Wi-Fi를 확인하고 다시 시도하세요. 연결되면 읽던 위치가 동기화됩니다.','Kept in this browser. The handheld keeps its own text settings; only your place and bookmarks are shared.':'이 설정은 브라우저에만 저장됩니다. 게임기는 자체 설정을 사용하며 읽던 위치와 책갈피만 공유합니다.',
})
# Restrict replacements to markup text nodes and display-only attributes/object labels.
# No route IDs, API values, CSS classes, media metadata or icon keys.
change=0
for p in [root/'web/app.js',*(root/'web/js').glob('*.js')]:
 s=p.read_text()
 def attribute(m):
  global change
  v=m.group(3)
  if v not in mapping:return m[0]
  change+=1
  return m.group(1)+m.group(2)+mapping[v]+m.group(2)
 s=re.sub(r'(\b(?:aria-label|title|placeholder)\s*=|\b(?:label|sub)\s*:\s*)(["\'])([^"\'\n]*)\2',attribute,s)
 def textnode(m):
  global change
  v=m.group(1); key=v.strip()
  if key not in mapping:return m[0]
  change+=1
  return '>'+v[:len(v)-len(v.lstrip())]+mapping[key]+v[len(v.rstrip()):]+'<'
 s=re.sub(r'>([A-Za-z][A-Za-z0-9 ,.!?…’“”/()\-:\']{0,200})<',textnode,s)
 p.write_text(s)
p=root/'web/js/reader-text.js'
s=p.read_text()
for en,ko in {'Light':'밝게','Sepia':'세피아','Dark':'어둡게','Serif':'명조체','Sans':'고딕체','Tight':'좁게','Normal':'보통','Loose':'넓게','Narrow':'좁게','Wide':'넓게','Pages':'페이지','Scroll':'스크롤'}.items():s=s.replace(", '"+en+"']",", '"+ko+"']")
p.write_text(s)
print('Web visible labels updated:',change)

# Explicitly maintain display labels without changing routing/choice keys.
for rel in ['web/app.js','web/js/home.js','web/js/search.js','web/js/reader-pages.js','web/js/playing.js','web/js/browser-player.js']:
    p=root/rel
    s=p.read_text()
    labels=dict(mapping, **{'One':'한 페이지','Two':'두 페이지','Strip':'연속 스크롤','Left to right':'왼쪽에서 오른쪽','Right to left':'오른쪽에서 왼쪽','Page':'페이지','Width':'너비','Height':'높이','Alone':'단독','Paired':'두 페이지','Small':'작게','Medium':'보통','Large':'크게','Extra large':'매우 크게','Audio':'오디오','Subtitles':'자막','Up next':'다음 재생'})
    def option(m):
        v=m[2]
        return m[1]+"'"+labels.get(v,v)+"'"
    s=re.sub(r"(\['[a-z][a-z0-9-]*', )'([A-Z][^'\n]*)'",option,s)
    p.write_text(s)
