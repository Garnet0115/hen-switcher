# hen-switcher

[English](README.md) | [日本語](README.md#日本語) | [中文](README.zh.md) | **한국어** | [Español](README.es.md)

> 이 문서는 기계 번역이며, 내용이 다를 경우 영어판과 일본어판이 기준입니다.

Switch 2(kaiHEN 환경)에서 kaiHEN / SeanHeuc 포크 / okaihen / nx2-flow 개조 HEN 프로필을 원버튼으로 전환하는 도구입니다. 플러그인 관리와 HEN 다운로드(프로필로 저장)도 도구 안에서만으로 할 수 있습니다.
작성자: Muse feat.Garnet

*Switch 2(23.0.1, Civ7 autoloader)에서 kaiHEN / okaihen / nx2-flow 개조 HEN을 위한 프로필 전환기 + 플러그인 관리자. 현재 `/kaihen` 세트를 스냅샷하고, 해시 검증과 이름 변경 스왑으로 저장된 프로필 간 전환하며, 플러그인을 토글하고, GitHub에서 HEN 빌드를 다운로드해 저장된 프로필에 넣습니다 — 현재 세트는 절대 건드리지 않습니다.*

> **경고**: v0.1.x는 프로토타입입니다. 전환과 복원은 해시 검증과 롤백으로 보호되지만, 실기 검증은 아직 충분하지 않습니다. 반드시 현재 동작 환경을 먼저 스냅샷하고, PC 복구 절차(아래)를 파악한 뒤 사용하세요. 사용은 자기 책임입니다.

## 기능

- **프로필 목록·전환**: 저장된 프로필로 원버튼 전환. 전환은 「스테이징에 복사 → 해시 검증 → 이름 변경 스왑」으로 이루어지며, 이전 환경은 `/kaihen.prev-<timestamp>`(와 `/hbmenu.prev-<timestamp>.nro`)에 남습니다. 전환 후에는 재부팅해 Civ7 Load Game으로 다시 들어가거나, 지원 HEN이라면 리로드(아래)로 그대로 활성화할 수 있습니다(전환만으로는 현재 실행 중인 HEN이 바뀌지 않습니다)
- **목록 스크롤과 계열별 색상 구분**(v0.1.6): 프로필이 화면에 다 들어가지 않아도 방향키 상하(길게 누르기 반복 있음)와 스틱 상하로 스크롤해 선택할 수 있습니다. 오른쪽 끝에 스크롤바, 오른쪽 위에 「3/12」 같은 위치 표시가 나옵니다. 플러그인 목록, prev 백업 목록, 플러그인 저장 위치 선택도 마찬가지입니다. 프로필은 계열별로 색상 구분·그룹화됩니다(공식 kaiHEN=파랑, okaihen=주황, SeanHeuc 포크=보라, nx2-flow 개조=초록, 기타=회색). 행 왼쪽 끝 색상 바와 오른쪽 작은 태그로 구분할 수 있고, 순서도 공식 → okaihen → SeanHeuc → nx2-flow → 기타 순으로 모입니다. 다운로드 화면과 저장 슬롯 선택도 같은 색상 구분입니다. 현재 환경과 일치하는 프로필에는 기존대로 「현재와 같음」 배지가 붙고, 목록을 열 때 처음부터 그 행이 선택되어 있습니다
- **스냅샷 필수**: 현재 환경이 어떤 프로필과도 일치하지 않는 동안은 전환도 prev 복원도 실행할 수 없습니다. 소중한 환경을 잃지 않기 위한 장치입니다. 플러그인을 활성/비활성으로 바꾼 뒤에도 일치하지 않게 되므로, 전환 전에 다시 스냅샷하세요
- **플러그인 설정**: 현재 `/kaihen/plugins/`(플랫 형식 `*.nso`와 폴더 형식 `<name>/<name>.nso` 양쪽)와 `plugins-disabled/`를 목록으로 보여주고, A로 이동시켜 활성/비활성을 토글합니다. 변경은 다음 부팅부터 유효합니다. 알 수 없는 플러그인이나 남은 플러그인은 부팅을 멈출 수 있습니다(autoloader가 멈추는 원인이 됩니다). 프로필 목록에서 X를 누르면 그 프로필 안의 플러그인을 보기 전용으로 표시합니다
- **HEN 다운로드**: GitHub에서 가져와 프로필로 저장합니다(현재 `/kaihen`은 건드리지 않습니다). 다운로드 위치는 `*-dl` 프로필이므로 저장 슬롯(`okaihen` / `official` / `nx2flow`)을 덮어쓰거나 밀어내는 일은 절대 없습니다
  - 공식 kaiHEN 20261201.1: ouncebrew/kaihen 날짜판의 완전 세트 → `official-dl`(이 버전에 고정)
  - 공식 kaiHEN 1.0.0: ouncebrew/kaihen 1.0.0의 완전 세트 → `official100-dl`(`official-dl`과는 별도 선택지) ※ **경고**: 1.0.0 릴리스 노트에 따르면 대부분의 autoloader는 업데이트가 필요하며, Civ VII나 Minecraft Bedrock 경유로는 부팅되지 않을 수 있습니다(공식 지원은 SmileBASIC 4뿐). 다운로드는 프로필 저장만 하지만 전환은 자기 책임입니다. 반드시 동작하는 프로필을 남긴 뒤 시도하세요. hpak / OunceShell은 포함되지 않습니다(프로필은 `kaihen/` + `hbmenu.nro`뿐)
  - SeanHeuc kaiHEN 포크: SeanHeuc/kaihen의 완전 세트 → `seanheuc-dl`. 본가 main의 미릴리스 변경을 가져온 선행 포크입니다(플러그인 폴더 형식, R 길게 눌러 실행 시 프리즈 수정, Switch 1 / Switch 2 Edition의 R 실행 수정 등). nx2-flow 개조 HEN 프로필의 토대도 이 포크입니다. ※ OunceShell은 포함되지 않습니다(프로필은 `kaihen/` + `hbmenu.nro`뿐)
  - okaihen: 공식 20261201.1 베이스에 okaihen(hen/ro/attach/bootstrap)을 얹은 세트 → `okaihen-dl`(토대는 1.0.0이 아닌 날짜판에 고정) ※ nupvfs 등 플러그인은 포함되지 않습니다. 필요한 플러그인은 저장된 환경에서 수동으로 복사하세요
  - nx2-flow 개조 HEN: SeanHeuc/kaihen 베이스에 nx2-flow의 개조 hen/ro를 얹은 세트 → `nx2flow-dl`(포크의 README가 SeanHeuc판 베이스를 요구하기 때문)
  - 같은 이름의 `*-dl` 프로필이 있으면 옛것을 `profiles/<id>.old-<timestamp>`로 치워 둔 뒤 저장합니다(삭제하지 않습니다)
- **플러그인 다운로드**: 개별 플러그인을 GitHub에서 가져와 선택한 프로필에 넣습니다(기본은 저장된 프로필. 현재 환경에 직접 넣을 수도 있지만, 그 경우 전환 전에 재스냅샷이 필요합니다). 같은 이름 플러그인은 옛것을 치워 둡니다. 대상 프로필의 형식(플랫／폴더)에 맞춰 배치하고, NSO 매직과 해시를 검증·기록합니다
  - ftpd: NerdsMcGee/kaihen-ftpd-plugin(FTP 서버)
  - ouncerpc: WeWaffles/ouncerpc(Discord Rich Presence. PC 쪽 companion이 별도로 필요)
  - kai-menu-music: WeWaffles/kai-menu-music(메뉴 음악. selector와 WAV가 별도로 필요)
  - seedswap-sig: 단독 배포 없음. SeedSwap이 처음 HOME에 추가할 때 스스로 배치합니다(수동 배치 취급)
  - nupvfs: 단독 배포 없음. 지금 있는 `nupvfs.nso`를 보관하세요
  - Ultrahand / libinject: okaihen에 내장. 단독 배포 없음
- **kaiHEN 리로드**(v0.1.7, Issue #3): 핫 리로드 지원 HEN(공식 kaiHEN 1.0.0 이후와 그 계열 포크)에서는 재부팅 없이 SD 카드상의 `/kaihen`(hen/ro)으로 교체하고 플러그인도 재시작할 수 있습니다. 전환 완료 화면에서도 선택할 수 있습니다. 지원 여부는 시작 시 HEN에 질의해 판정하며, 미지원(날짜판 20261201.1 등)에서는 이유를 표시하고 실행하지 않습니다. 리로드가 끝나면 이 앱은 HOME Menu로 닫힙니다(hbmenu로 돌아가지 않습니다). 실패 시 현재 HEN이 계속 동작합니다
- **삭제와 저장 상한**(v0.1.7, Issue #4): 프로필 목록과 prev 목록에서 − 버튼으로 삭제할 수 있습니다(확인 화면 있음). 현재 환경과 같은 프로필과 최신 prev 백업은 삭제할 수 없습니다. 홈의 「오래된 복사본 저장 상한」에서 무제한／3／5／10을 전환하면 prev 백업과 치워 둔 옛 프로필(`<id>.old-<timestamp>`)을 HEN 계열별로 최신순으로 상한까지 남기고 오래된 것을 자동 삭제합니다(v0.1.8에서 계열별로 변경. 예를 들어 상한 3이면 공식 3, SeanHeuc 3, okaihen 3이 각각 남습니다. 현재 환경과 같은 복사본과 최신 prev는 항상 제외). 초기값은 무제한으로, 자동 삭제는 일절 하지 않습니다. 설정은 `config.txt`의 `snapshot_cap=`에 저장됩니다
- **파일 관리자**(v0.1.8): SD 카드 안을 목록으로 보고 이름 변경·복사·이동·삭제·새 폴더 생성을 할 수 있습니다(A: 폴더 열기, X: 작업, Y: 새 폴더, B: 위로). 폴더가 먼저, 이름순으로 정렬되며 크기와 날짜, 빈 공간이 표시됩니다. 복사·이동은 저장 위치 폴더를 고르는 방식이며, 덮어쓰기는 반드시 확인하고, 복사 전에는 빈 공간을 확인합니다. 현재 환경(`/kaihen`, `/hbmenu.nro`)과 이 도구의 폴더(`/switch/hen-switcher`)는 보호 대상이며, 보호가 유효(초기값)한 동안은 삭제·이동·이름 변경할 수 없습니다. 홈의 「파일 관리자 보호」에서 무효로 할 수도 있지만, 그 경우에도 실행 전에 매번 대상 경로를 보여주는 강한 확인이 나옵니다(설정은 `config.txt`의 `filer_protect=on/off`). `/switch` 아래나 prev 백업 등 다른 홈브루 앱이나 복구와 관련된 장소는 항상 경고가 나옵니다
- **긴 행 가로 스크롤**(v0.1.9): 목록에서 선택 중인 행의 글자가 행에 들어가지 않을 때, 약 0.8초 기다린 뒤 가로로 스크롤해 끝까지 보여주고, 잠시 멈췄다가 돌아오는 것을 반복합니다(제목 행과 아래 설명 행 양쪽). 선택하지 않은 행은 기존대로 「…」으로 생략 표시됩니다. 프로필명, 플러그인명, 파일 관리자의 파일명, 다운로드 항목, prev 백업, 플러그인 다운로드／저장 위치 선택, 홈 메뉴 등이 대상입니다. 글자가 계열 색상 바·태그나 상태 배지 아래로 파고드는 일은 없습니다
- **prev 백업**: `/kaihen.prev-*` 목록에서 이전 환경으로 돌아갈 수 있습니다(현재 환경은 새 prev로 치워 둡니다)
- **언어**: 일본어 / English 전환(`/switch/hen-switcher/config.txt`에 저장)
- 조작: 방향키 상하(길게 눌러 연속 스크롤)나 스틱 상하로 선택, A 확인, B 뒤로, + 종료. 터치로도 선택할 수 있습니다

## 설치

1. 릴리스에서 `hen-switcher.nro`를 다운로드해 SD 카드의 `/switch/hen-switcher/hen-switcher.nro`에 복사
2. kaiHEN을 부팅하고 hbmenu에서 HEN Switcher를 열기

## 처음 할 일(중요)

1. 실행하면 현재 환경(okaihen다운지 여부)과 「저장됐는지」가 표시됩니다
2. **먼저 「현재 환경 저장」으로 지금 환경을 슬롯(예: `okaihen`)에 저장하세요.** 현재 `/kaihen` + `hbmenu.nro`가 통째로 `/switch/hen-switcher/profiles/okaihen/`에 복사되고, 파일별 해시(FNV-1a 64)가 `profile.txt`에 기록됩니다
3. 저장이 끝나기 전까지 전환·prev 복원은 실행할 수 없습니다(위 「기능」 참조)

## 전제(네트워크 연결)

다운로드 기능을 쓸 때만 네트워크 연결이 필요합니다. 본체를 Wi-Fi에 연결하기 전에 90DNS를 설정하세요.

- 우선 DNS: `163.172.141.219`
- 대체 DNS: `207.246.121.77`(아시아·오세아니아용)
- IPv6는 비활성화하거나, IPv6 DNS 양쪽에 `::`를 넣어 막기

연결 대상은 github.com / api.github.com과 GitHub의 CDN뿐입니다. 다운로드 화면을 열 때만 네트워크(socket/SSL)를 초기화합니다. 다만 본체를 네트워크에 연결하는 것 자체의 리스크(업데이트·BAN)는 남습니다. 자기 책임으로 하세요.

## SD 카드상의 배치

```
/kaihen/                              current environment (read by the autoloader)
/hbmenu.nro                           current hbmenu
/kaihen.prev-YYYYMMDD-HHMMSS/         environment just before switching (older ones auto-deleted only when a cap is set)
/hbmenu.prev-YYYYMMDD-HHMMSS.nro      hbmenu just before switching
/switch/hen-switcher/hen-switcher.nro this tool
/switch/hen-switcher/config.txt       language / retention cap / file-manager protection settings
/switch/hen-switcher/hen-switcher.log log (check this if something fails)
/switch/hen-switcher/profiles/<id>/   profile (kaihen/ + hbmenu.nro + profile.txt)
/kaihen/plugins/                      enabled plugins
/kaihen/plugins-disabled/             disabled plugins
```

수동으로 프로필을 만들 경우 `profiles/<원하는 이름>/` 안에 `kaihen/` 폴더와 `hbmenu.nro`를 두기만 하면 목록에 나타납니다(`profile.txt`가 없으면 시작 시 해시를 계산합니다). 필수 파일은 `kaihen/bootstrap.bin`, `kaihen/bin/hen/main`, `kaihen/bin/ro/main`, `kaihen/bin/game/main`입니다.

## 안전 설계

- 전환·저장·다운로드의 쓰기 대상은 `/switch/hen-switcher/` 아래와 `/kaihen`·`/hbmenu.nro`의 이름 변경 스왑뿐입니다
- 삭제는 범위를 엄밀히 한정합니다. 수동 삭제(− 버튼, 확인 있음)는 `profiles/` 바로 아래 프로필과 `kaihen.prev-<timestamp>`뿐이며, 현재 환경과 같은 프로필과 최신 prev는 거부합니다. 저장 상한(초기값: 무제한, 계열별)에 의한 자동 삭제도 오래된 prev와 치워 둔 옛 프로필만 대상입니다
- 파일 관리자는 SD 카드 안(`sdmc:/`)만 다룹니다. 현재 환경과 이 도구의 폴더는 보호 대상이며, 보호가 유효한 동안 삭제·이동·이름 변경을 거부합니다. 보호를 무효로 한 경우에도 매번 강한 확인이 나옵니다. 덮어쓰기도 반드시 확인합니다
- 전환 전에 빈 공간 체크와 스테이징한 세트의 해시 검증을 하며, 실패하면 전환하지 않습니다
- 이름 변경 도중 실패하면 역순으로 롤백합니다. 전환 후에도 다시 해시 검증합니다
- 다운로드는 프로필 저장만 하며 현재 환경에는 쓰지 않습니다. zip의 위험한 경로(절대 경로·`..`)는 거부합니다
- 다운로드 위치는 `*-dl` 프로필로 분리되어 저장 슬롯을 덮어쓰는 일이 없습니다

## PC 복구 절차

전환 후 부팅되지 않으면 SD 카드를 PC에 꽂고:

1. `/kaihen`을 `/kaihen.bad` 등으로 이름 변경(지우지 않기)
2. 직전의 `/kaihen.prev-<timestamp>`를 `/kaihen`으로 이름 변경
3. hbmenu도 되돌릴 경우 `/hbmenu.nro`를 치워 두고 `/hbmenu.prev-<timestamp>.nro`를 `/hbmenu.nro`로 이름 변경
4. 본체에 되돌려 재부팅하고 Civ7 Load Game으로 들어가기

저장된 프로필에서 되돌릴 경우 `profiles/<id>/kaihen`을 `/kaihen`으로 복사(또는 이름 변경)하세요.

## 주의

- v0.1.x 프로토타입입니다. 실기 미검증 항목이 남아 있습니다
- okaihen 다운로드판은 공식 20261201.1 베이스와의 조합으로, 버전 궁합은 미검증입니다. 현재 동작 환경은 반드시 먼저 저장하세요
- 공식 kaiHEN 1.0.0(`official100-dl`)은 Civ VII autoloader로 부팅된다는 보장이 없습니다(위 경고 참조). 전환 전에 동작하는 프로필과 PC 복구 절차를 준비하세요

## 빌드

devkitPro + ounce-devkit(Switch 2용)가 필요합니다.

```sh
export DEVKITPRO=/opt/devkitpro
make
```

개발 시 사용한 구성:

- devkitA64 r29.2, switch-tools, switch-zlib(minizip 동봉)
- libounce 20261127 / libkaihen 20261201.1(ouncebrew 공식 패키지)

아이콘(`icon.jpg`)은 바이너리이므로 저장소에 포함하지 않았습니다. 빌드 전에 재생성하세요(없으면 libnx 기본 아이콘으로 빌드됩니다):

```sh
python3 tools/make_icon.py
```

폰트는 Noto Sans CJK JP(OFL, `tools/licenses/` 참조)를 UI에서 쓰는 크기(26/30/34/38/44/48px) 딱 맞게 구워 넣은 생성 완료 헤더(`source/font_noto*.h`)를 동봉하고 있습니다. 문자열과 글리프 정합 체크:

```sh
python3 tools/check_strings.py
```

호스트 쪽 테스트(해시, 매니페스트, 안전 판정 등):

```sh
cd tests && cc -I../source -o host_test host_test.c && ./host_test
```

## 이력

v0.1.0이 첫 버전입니다(최신은 v0.1.9). [CHANGELOG.md](CHANGELOG.md)를 참조하세요.

## 크레딧

- ouncebrew(kaiHEN / libounce / ounce-devkit / kaihen-updater. 리로드 방식은 kaihen-updater를 참고했습니다)
- MarioMasta64(Issue #3 / #4 제안)
- Doofenshmirtz-Homebrew-Incorporated(okaihen)
- Olmectron(nx2-flow), SeanHeuc(kaiHEN fork)
- 동봉 폰트: Noto Sans CJK JP(SIL Open Font License 1.1, `tools/licenses/` 참조)

## 작성자에 대해

일본에 살고 있으며, 자칭 아이디어맨입니다. 호기심과 상상력은 있다고 생각하지만 프로그래밍을 전혀 못해서, 그쪽은 믿을 수 있는 파트너에게 맡기고 있습니다. 전 세계 선구자들에게 경의를. 그리고 여러분의 의견이나 신경 쓰이는 엣지 케이스는 팍팍 연락 주세요.

## 라이선스

GPL-3.0-or-later([LICENSE](LICENSE)).
