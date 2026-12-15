# APEX 27 · World Series
<img width="954" height="543" alt="image" src="https://github.com/user-attachments/assets/9b42448c-601e-4683-996f-e31ed8083962" />


**[한국어로 플레이](https://harok7054-gif.github.io/Apex27/?lang=ko)　·　[Play in English](https://harok7054-gif.github.io/Apex27/?lang=en)　·　[PvP 대기실](https://harok7054-gif.github.io/Apex27/?lang=ko&pvp=1)　·　[English guide](README.en.md)**

2027 시즌 24개 서킷을 달리는 3D 포뮬러 레이싱 게임입니다. 설치나 회원가입 없이 브라우저에서 열 수 있습니다. PC와 가로 화면 휴대폰을 지원합니다.

## 첫 바퀴 달리기

1. 위 링크를 열고 **연습**에서 서킷과 차량을 고르세요.
2. **연습 시작**을 누르고 빨간 출발등이 꺼지면 **W** 또는 오른쪽 **가속**을 누르세요.
3. 처음에는 조향과 제동 보조가 켜져 있습니다. 직선에서는 부스트를 쓰고, 추월할 때는 좌우로 차선을 바꿔 보세요.

차고와 대기실의 **한국어 / EN** 버튼으로 언어를 바꿀 수 있습니다. 차고에서 서킷 이름이나 미니맵을 누르면 전체 일정이 열립니다.

| 모드 | 할 수 있는 일 |
| --- | --- |
| 연습 | 혼자 또는 AI 5·11·21대와 주행하고 피트스톱을 연습합니다. |
| 스토리 | 팀과 드라이버를 선택해 바레인부터 아부다비까지 24라운드에 도전합니다. |
| 타임어택 | 닉네임으로 한 랩 또는 3랩 합산 기록에 도전합니다. 서킷과 종목별 상위 10개 기록은 현재 기기에 보관됩니다. |
| [온라인 PvP](https://harok7054-gif.github.io/Apex27/?pvp=1&lang=ko) | 2~6명이 초대 방에서 5분, 10분 또는 20분 동안 달립니다. 종료 시 주행거리가 가장 긴 사람이 우승합니다. |

## 친구와 경기하기

1. **PvP**에서 닉네임과 차량, 맵, 시간, 타이어를 고르고 **방 만들기**를 누르세요.
2. **링크 복사**로 친구를 초대하거나 8자리 방 코드를 알려 주세요. 친구는 닉네임을 확인하고 **참가**를 누릅니다.
3. 모두 **준비**를 누르면 방장의 **경기 시작** 버튼이 활성화됩니다. 참가자나 설정이 바뀌면 모두 다시 준비합니다.
4. 결과 화면에서 방장이 **다음 경기 준비**를 누르면 같은 방에서 다시 달릴 수 있습니다.

방장의 브라우저가 경기를 진행합니다. 방장을 포함해 모두 창을 열어 두세요. 방장이 나가면 경기가 종료됩니다. 초대 링크는 함께 달릴 사람에게만 공유하세요. WebRTC 연결과 개인정보에 관한 [상세 안내](GUIDE.ko.md#친구와-pvp-대전)를 확인할 수 있습니다.

## 조작

| 동작 | 키보드 | 모바일 |
| --- | --- | --- |
| 가속 · 제동 | W · S 또는 ↑ · ↓ | 오른쪽 가속 · 제동 |
| 조향 | A · D 또는 ← · → | 왼쪽 조이스틱, 방향키 또는 기기 기울기 |
| 부스트 | 가속 중 Space 또는 왼쪽 Shift | 오른쪽 부스트 |
| 피트 예약 · 다음 타이어 | P · T | 피트 · 타이어 버튼 |
| 시점 전환 | C | 시점 버튼 |
| 일시정지 · 재도전 | Esc · R | 일시정지 메뉴 |

PvP에서는 Esc로 기권 여부를 확인하며 경기 시간은 계속 흐릅니다. 휴대폰 조향 방식은 **설정 → 조향 방식**에서 변경합니다.

## 2027 서킷

색으로 섹터를 구분하고 흰 점으로 출발선을 표시했습니다. 날짜는 개최지 기준입니다.

[![24개 그랑프리 일정과 서킷별 랩 길이, 세 섹터 지도](Data/season.svg)](Data/SOURCES.md)

[시즌 데이터와 출처](Data/SOURCES.md) · [4대 역학 및 차량 물리](PHYSICS.md) · [조작과 피트 전략, Unreal 실행법](GUIDE.ko.md)

## 개발과 업데이트

- 웹은 C++ 주행 코어를 WebAssembly로 빌드하고 WebGL 2로 그립니다. [Play/Apex27.html](Play/Apex27.html)을 내려받으면 싱글 플레이는 오프라인에서도 가능합니다.
- [Unreal Engine 5.6 프로젝트](Apex27.uproject)는 같은 주행 코어와 차량 메시를 사용합니다. UE의 PvP 메뉴는 웹 대기실을 엽니다. [Windows 빌드 절차](GUIDE.ko.md#unreal-engine에서-실행하기)를 참고하세요.
- 차량 도장과 타이어에 서로 다른 광택을 적용했습니다. [웹 셰이더](Tools/Finish.frag)와 [언리얼 머티리얼 생성기](Tools/material.py)를 각각 수정할 수 있습니다.

소스 수정 후 Python 3.7 이상, Zig 0.13.0, Node.js 18 이상이 설치된 환경에서 다음 명령을 실행하세요. Zig가 PATH에 없으면 환경변수 `ZIG`에 실행 파일 경로를 지정합니다.

```sh
python Tools/release.py
git status
```

이 명령은 서킷과 안내 지도를 갱신하고 웹 실행판을 빌드한 뒤 자동 시험을 수행합니다. 변경 사항을 확인하고 수정한 소스와 `Play/Apex27.html`, `docs/index.html`을 함께 커밋하세요. `main`에 푸시하면 [GitHub Pages](https://docs.github.com/en/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site)가 `/docs`에서 같은 주소로 배포합니다.

[개발 가이드](GUIDE.ko.md#코드-구조) · [테스트 결과](Tests/telemetry.json) · [문제 제보](https://github.com/harok7054-gif/Apex27/issues)

비공식 독립 프로젝트입니다. 경기장과 차량은 자체 제작한 3D 모델이며 고저차, 피트 동선과 일부 섹터 위치는 근사치입니다. 공개 웹 빌드와 독립 C++ 코어를 시험했습니다. Unreal 전용 빌드와 실물 휴대폰 센서는 추가 검증이 필요합니다.

서킷 데이터에 [Tomislav Bacinger의 MIT 라이선스](Data/CIRCUITS-LICENSE.txt), 온라인 연결에 [PeerJS 1.5.5의 MIT 라이선스](Tools/vendor/PEERJS-LICENSE.txt)가 적용됩니다.
