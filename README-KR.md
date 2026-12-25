# 바나나플레이어 (Banana Player KR)

원본 [tonywei92/banana-player](https://github.com/tonywei92/banana-player) 0.9.12 (MIT)의 독립 한글판 포크입니다. 현재 한글판 배포 버전은 **0.9.12.2**입니다(원본 v0.9.12 태그는 그대로 유지).
원본 글꼴·라이선스·개발자 출처를 유지합니다. 프로젝트의 이름 및 설치 ID는 서로 충돌하지 않습니다.

- 앱 이름: **바나나플레이어**
- Store 내부 ID: `bananaplayer-kr` (Store의 ID 규칙은 밑줄 불가), 메뉴 ID `bananaplayerkr`. 실제 설치 폴더는 `/data/store/apps/bananaplayer_kr`, 별도 배포 파일 `BananaPlayer_kr-<version>-aarch64.zip`
- Ports 설치: ZIP을 SD의 `roms/ports`에 풀면 `바나나플레이어.sh`와 `BananaPlayer_kr/`가 생깁니다. 기존 Banana Player와 함께 설치해도 경로가 겹치지 않습니다.
- 설정과 로그: `/data/home/.config/banana-player_kr/`
- 사용자 글꼴: `/data/home/.config/banana-player_kr/fonts/`에 TTF/OTF/TTC 복사. 책의 **글꼴 → 사용자 글꼴**은 `reader.ttf` 또는 `reader.otf`를 우선하고 그 외 파일은 이름 순으로 선택합니다. 앱 재시작 후 적용합니다.
- 기존 5개 읽기 글꼴 모드에 리디바탕, 나눔고딕, 사용자 글꼴을 추가했습니다. 비픽셀 모드에서 한글은 해당 글꼴로 우선 렌더링합니다. 픽셀 모드는 그대로 유지합니다.
- 작은 UI 글자는 나눔고딕 한글 대체 글꼴을 사용합니다.
- 0.9.12.2: 자막 설정에서도 리디바탕과 나눔고딕을 선택합니다. 한글 미리보기는 선택한 글꼴에 글리프가 없으면 해당 한글 대체 글꼴을 사용합니다. 한국어 CP949/EUC-KR 인코딩 옵션을 추가했습니다.
- Apps 메뉴 설치: **Apps-SD.zip**을 SD 데이터 파티션 최상위에 풀고 재부팅하세요. 기존 `store` 폴더와 병합하며 원본 및 사용자 설정을 덮지 않습니다.

## 글꼴 출처
- 리디바탕: [리디주식회사](https://ridicorp.com/ridibatang/), SIL OFL 1.1
- 나눔고딕: [Google Fonts/Nanum Gothic](https://github.com/google/fonts/tree/133ccbee9a8b408eb71f31a36ccb9116f5c695ad/ofl/nanumgothic), SIL OFL 1.1

`tools/fetch-kr-fonts.sh`가 저장소에 포함된 변경하지 않은 원본 파일의 SHA-256을 검증합니다. 리디바탕은 공식 배포와 동일한 바이트의 [고정 미러](https://github.com/koreafonts/fonts/tree/a862a201131e63141db66458dbbf85a6697cbce4/RIDIBatang)로도 검증했습니다.
설치 시 또는 앱 실행 시 다운로드하지 않습니다. 라이선스 전문은 assets/fonts/licenses/와 설치 패키지에 포함됩니다.

## 관리
원본 업데이트는 별도 브랜치에서 merge하고, `tools/localize-kr.py`와 `tools/localize-web-kr.py`의 정확한 문자열 카탈로그를 검토한 뒤 다시 적용합니다. 원본과 충돌 시 자동 릴리즈하지 않고 변경된 필드, 설명, 문자열을 수동 검토합니다. 원본과 한글판 설정 폴더는 계속 분리합니다.
테스트/ARM64 빌드가 성공하기 전에는 release/Store 배포를 하지 않습니다. 동일 원본 버전의 추가 한글판 업데이트는 숫자 네 번째 버전 요소(예: 0.9.12.1)를 사용합니다. 웹 대시보드 및 긴 설명의 일부 영문은 후속 한글화가 필요할 수 있습니다.

```sh
# 독립 검토 브랜치에서만 업데이트하여 원본과의 충돌을 검토
git remote add upstream https://github.com/tonywei92/banana-player.git # 최초 한 번
git fetch upstream
git switch -c kr/upstream-review
git merge --no-commit --no-ff upstream/main
# 충돌이 없거나 모두 직접 해결한 후:
python3 tools/localize-kr.py
python3 tools/localize-web-kr.py
bash tools/fetch-kr-fonts.sh
python3 tools/test-kr.py
# 새 코드와 라이선스, 배포 ID/경로, UI 변경을 검토하고 CI 통과 후에만 릴리즈
```
