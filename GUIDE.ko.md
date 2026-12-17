# APEX 27 · 플레이와 개발 가이드

[게임 열기](https://harok7054-gif.github.io/Apex27/?lang=ko) · [처음 화면으로](README.md) · [PvP 바로가기](https://harok7054-gif.github.io/Apex27/?lang=ko&pvp=1)

2027년 24개 그랑프리를 달리는 3D 레이싱 게임이다. Unreal Engine 5.6용 C++ 프로젝트와 바로 열 수 있는 브라우저 실행판을 함께 제공한다. 두 버전은 같은 C++ 물리·AI·트랙·기록·메뉴 코드를 쓴다. 화면 출력, 입력 장치, 저장 위치는 플랫폼별로 분리했다. PvP는 웹에서 진행하며 Unreal의 PvP 버튼은 외부 브라우저로 대기실을 연다.

**먼저 달려 보려면** [Play/Apex27.html](Play/Apex27.html)을 Chrome 또는 Edge로 연다. 오른쪽 위 **한국어**를 누른 다음 **연습 시작**을 선택한다. 다섯 개의 빨간 불이 꺼지면 W를 누른다. 처음에는 조향과 제동 보조가 켜져 있다. A와 D로 차선을 옮기고 직선에서 가속 중 Space를 눌러 부스트를 쓴다.

**검증 범위**는 Windows에서 컴파일한 독립 C++ 코어, 배포 HTML의 WebAssembly, 브라우저의 WebGL 화면과 입력이다. 제작 PC에 Unreal Editor와 UnrealBuildTool이 없어 Unreal 전용 모듈의 컴파일·실행, Windows 및 Android 패키징, 실물 휴대폰의 멀티터치와 센서는 확인하지 못했다. HTML은 WebGL 2 실행판이다. Unreal 실행은 아래 별도 절차를 따른다.

- [차량 물리와 4대 역학](PHYSICS.md)
- [2027 일정, 선수 명단, 서킷·섹터별 근거와 한계](Data/SOURCES.md)
- [라운드별 시뮬레이션 결과](Tests/telemetry.json)

## 플레이 방법

|기능|PC|모바일 · 가로 화면|
|---|---|---|
|가속 · 제동|W · S 또는 ↑ · ↓|오른쪽 가속 · 제동|
|좌우 조향|A · D 또는 ← · →|왼쪽 조이스틱, 방향키 또는 기기 기울기|
|부스트|가속 중 Space 또는 왼쪽 Shift|오른쪽 부스트를 누르고 유지하면 가속도 함께 적용|
|피트 예약 · 취소|P|피트 버튼|
|다음 타이어|T|피트 옆 컴파운드 이름|
|카메라|C|시점 버튼|
|일시정지 · 계속|Esc, Unreal에서는 Tab도 사용 가능|위쪽 II 버튼|
|재도전|R|일시정지 → 다시 시작 또는 결과 → 재도전|
|모드 선택|차고에서 숫자 1 · 2 · 3, 웹에서 4는 PvP|왼쪽 모드 탭|
|시작|Enter|붉은 시작 버튼|

주행 중에는 추적·온보드·높은 추적 시점을 순환한다. 설정에서는 시점, 보조 강도, 소리, 터치 버튼, 조향 방식을 바꿀 수 있다. UI는 한글과 영어를 전환한다. 고유명사와 일부 레이싱 약자는 영문으로 표시한다.

**연습**에서는 서킷 카드의 지도나 이름을 눌러 전체 일정을 열 수 있다. 오른쪽 화살표로 코스를 순서대로 바꿀 수도 있다. 단독, AI 5대, 11대, 21대 중 하나를 고르고 팀·선수·난이도·타이어를 정한다. 연습은 끝나는 시간이 없으며 일시정지 메뉴에서 베스트 랩을 보고 차고로 나간다.

**스토리**는 바레인부터 아부다비까지 22대가 출전하는 챔피언십이다. 첫 경기를 마치면 그 시즌의 팀·선수·난이도가 고정된다. 매 라운드 5분, 10분, 20분 중 하나를 고른다. 카운트다운 종료부터 시간이 흐른다. 시간이 끝나는 순간 총 주행거리순으로 순위를 정하고 1~10위에 25·18·15·12·10·8·6·4·2·1점을 지급한다. 동점은 명단 순으로 표시한다. 다음 라운드와 포인트가 기기에 저장된다. 경기 중 차고로 나가면 진행 중인 경기는 처음부터 다시 시작한다. 시즌 초기화는 확인 화면을 거치며 타임어택 기록은 유지한다.

**타임어택**에서는 닉네임 옆 수정을 누르고 한 랩 최단 시간 또는 3랩 합산을 고른다. 닉네임은 UTF-8로 31바이트까지 입력할 수 있다. 브라우저 입력창은 최대 20자다. 결승선 100 m 전에서 움직이는 상태로 출발하며 첫 선 통과 시 계측을 시작한다. 세 구간을 순서대로 통과해야 랩이 인정된다. 피트 이용 또는 큰 벽 충돌로 랩이 무효가 되면 해당 도전은 순위표에 등록되지 않는다. 서킷 및 종목별로 10위까지 닉네임·시간·출발 타이어·팀·드라이버 약자를 저장하고 새 기록을 강조한다. 같은 시간은 먼저 등록된 기록이 위에 남는다.

## 친구와 PvP 대전

1. 닉네임, 차량, 서킷, 5·10·20분 중 경기 시간, 타이어를 고른 뒤 **방 만들기**를 누른다. 닉네임은 한글 10자 또는 영문 20자까지 권장한다. 공백만 있는 이름과 중복 닉네임은 사용할 수 없다.
2. **링크 복사**로 초대하거나 8자리 방 코드를 전달한다. 친구는 링크를 열고 닉네임과 차량을 확인한 다음 **참가**를 누른다. 입장 시 맵과 시간은 방의 설정을 따른다. 로비 참가자 누구나 변경하고 **변경 적용**을 누를 수 있다.
3. 2~6명이 모인 뒤 각자 **준비**를 누른다. 명단 또는 설정이 바뀌면 모두 다시 준비한다. 방장만 **경기 시작**을 누를 수 있다.
4. 출발등이 꺼지면 가속한다. 전원에게 조향·제동 보조가 적용된다. 종료 시 누적 주행거리로 순위를 정한다. 방장은 결과 화면에서 같은 방의 다음 경기를 준비할 수 있다.
5. Esc 또는 **나가기**는 기권 확인 창을 연다. 확인 중에도 시간은 흐른다. 방장이 나가면 방이 닫힌다. 호스트 탭을 전면에 유지하고 절전 모드를 피한다.

방 생성·참가 시 [PeerJS](https://peerjs.com/client/api/peer)의 공개 연결 중개 서비스와 WebRTC를 사용한다. 데이터 채널로 게임 정보만 교환하며 카메라와 마이크는 사용하지 않는다. 참가자 사이에 닉네임, 차량, 조작 및 주행 상태가 전송되며 연결 과정에서 네트워크 주소가 노출될 수 있다. 아는 사람에게만 링크를 전달한다. 회사나 학교의 방화벽, 통신사 환경 또는 중개 서비스 상태에 따라 연결이 어려울 수 있다. 다른 네트워크에서 다시 시도한다.

방장은 120 Hz 고정 시간 간격으로 물리 연산을 하고 최대 초당 20회 상태를 전달한다. 게스트는 시간 사이의 위치와 속도를 보간한다. 끊긴 입력은 제동으로 전환한다. 온라인 경기는 시즌과 타임어택 기록에 영향을 주지 않는다. 공개 매칭, 서버 검증 순위, 장기 보존되는 온라인 기록은 제공하지 않는다.

## 주행과 피트

- 입문·중급·전문가 난이도는 AI 목표 속도를 바꾼다. 보조 설정은 난이도와 별개다. **조향 + 제동**은 가속과 추월 위치를 운전자가 정하고 코너 감속을 돕는다. **조향 보조**에서는 코너 전에 직접 감속해야 한다. **수동**에서는 직접 조향과 제동을 담당한다.
- 화면 왼쪽 위는 내 순위와 인접 차량, 오른쪽 위는 현재 랩 및 최고 기록과 S1·S2·S3 기록이다. 미니맵의 흰 원이 내 차다. 하단 중앙은 속도·단수·ERS, 타이어 패널은 현재 컴파운드·온도·잔여 수명·손상을 보여준다. 피트 옆 타이어 버튼은 **다음 교체 타이어**다.
- P로 정비를 예약하고 T로 교체할 타이어를 정한다. 피트 진입선을 이미 지나쳤다면 다음 바퀴에 들어간다. 진입 전 감속하고 분리된 피트 경로로 자동 조향한다. 게임 내 제한은 모나코·캐나다·싱가포르 60 km/h, 나머지 80 km/h다. 박스에 정차하면 2.6~6.8초 동안 타이어 교체와 수리를 진행하고 막대가 차면 재출발한다. 출구에서 직접 운전을 이어간다.
- 소프트는 빠른 접지와 높은 마모, 미디엄은 중간 특성, 하드는 긴 수명이 특징이다. 날카로운 코너에서 반복적으로 한계까지 조향하면 온도와 마모가 빨리 올라간다. 마모가 심하면 최고속과 코너 접지력이 함께 떨어진다.

## 웹 그래픽과 프레임 확인

- 우측 상단 **FX** 또는 **F2**로 패널을 연다. 주행 중 **자동**은 각 서킷의 기본 시간대를 선택한다. **낮**, **노을**, **야간**은 사용자가 지정한 시간대를 유지한다. 차고에서는 스튜디오 조명의 색과 방향을 미리 볼 수 있다.
- **셰이더 강도**를 0~140%로 조절한다. **초기화**로 자동과 100%로 복귀한다. 설정은 현재 탭을 새로 고칠 때까지 유지된다. 다른 참가자의 화면이나 경기 기록은 바뀌지 않는다.
- 패널을 열어도 경기가 진행된다. 패널이 열린 동안 **Esc**는 패널만 닫는다. 화살표로 슬라이더를 조작했다면 **Enter**로 게임에 키보드 초점을 돌린다.
- FPS, 평균 프레임 시간, 느린 프레임을 판단하는 P95, 실제 렌더링 해상도를 확인할 수 있다. **경량** 표시가 뜨면 블룸과 스파크를 생략한다. 자세한 내용은 [웹 장면 구현과 검수](Data/SCENES.md)를 참고한다.

## 휴대폰에서 사용하기

1. [게임](https://harok7054-gif.github.io/Apex27/?lang=ko)을 열고 세로 화면의 **전체화면** 또는 가로 화면 우측 상단의 **⛶**를 누른다. [브라우저의 전체화면 전환](https://developer.mozilla.org/en-US/docs/Web/API/Element/requestFullscreen)에는 직접 누르는 동작이 필요하다.
2. 차고, 주행 중, PvP 대기실에서도 같은 아이콘을 사용할 수 있다. 전체화면에서 [가로 방향 고정](https://developer.mozilla.org/en-US/docs/Web/API/ScreenOrientation/lock)이 지원되지 않으면 기기를 직접 돌린다. 버튼을 다시 누르면 전체화면을 종료한다.
3. 앱 안에서 링크를 열어 전체화면이 차단되면 기기의 브라우저에서 직접 연다. iPhone에서는 [Apple의 웹 앱 설치 안내](https://support.apple.com/ko-kr/guide/iphone/iphea86e5236/ios)에 따라 Safari의 **공유 → 홈 화면에 추가 → 웹 앱으로 열기**를 켜고 추가한다. Android에서는 브라우저 메뉴에서 **홈 화면에 추가**나 **앱 설치**를 선택할 수 있다.

홈 화면 아이콘으로 실행하면 [웹 앱 표시 모드](https://developer.mozilla.org/en-US/docs/Web/Progressive_web_apps/Manifest/Reference/display)에 따라 브라우저 도구 모음 없이 열릴 수 있다. 상태 표시줄과 제스처 영역은 기기에 따라 남는다. 별도 앱으로 열린 경우 브라우저 탭과 저장한 기록이 분리될 수 있다. 설치된 앱의 전체화면은 기기의 홈 제스처로 나간다.

휴대폰을 가로로 돌리고 **설정 → 조향 방식**에서 조이스틱·방향키·기기 기울기를 바꾼다. 가속과 조향을 서로 다른 손가락으로 조작할 수 있다. 가속과 부스트를 동시에 누르기 어려울 때는 부스트만 눌러도 된다. 기울기 모드에서는 편안한 자세에서 **기울기 보정**을 누른다. 센서가 없는 기기에서는 방향키를 함께 쓸 수 있다.

브라우저 실행판은 별도 서버 없이 한 파일로 구성했다. 휴대폰의 파일 미리보기 앱에서는 스크립트가 실행되지 않을 수 있다. 그 경우 같은 HTML을 본인이 관리하는 HTTPS 환경에서 열거나 Android 빌드를 사용한다. 센서 입력은 보안 연결, 브라우저 권한과 기기 지원에 따라 달라진다. 일반 HTTP로 연결한 다른 기기에서는 조이스틱이나 방향키를 권장한다. 터치 버튼이 보이지 않으면 설정에서 터치를 켠다.

## Unreal Engine에서 실행하기

Windows에서 Unreal Engine 5.6, Visual Studio 2022의 C++ 게임 개발 도구와 Windows SDK가 필요하다. [Epic의 개발 환경 안내](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-your-development-environment-for-cplusplus-in-unreal-engine?application_version=5.6)와 [프로젝트 빌드 안내](https://dev.epicgames.com/documentation/en-us/unreal-engine/compiling-game-projects-in-unreal-engine-using-cplusplus?application_version=5.6)를 참고한다.

압축을 풀고 `Apex27.uproject`가 들어 있는 폴더에서 PowerShell을 연다. 기본 설치 위치는 레지스트리 또는 `C:\Program Files\Epic Games\UE_5.6`에서 찾는다.

```powershell
.\Unreal.ps1 -Mode Check
.\Unreal.ps1 -Mode Play
```

엔진이 다른 위치에 있다면 설치 폴더를 지정한다.

```powershell
.\Unreal.ps1 -Mode Play -EngineRoot "D:\Epic\UE_5.6"
```

- `Check`는 에디터 및 빌드 스크립트 경로만 검사한다. `Play`는 에디터 타깃을 컴파일하고, 첫 실행 때 내장 PythonScriptPlugin으로 양면 버텍스 컬러 머티리얼을 만든 뒤 `-game` 창으로 실행한다. 게임 자체는 Python 설치나 네트워크를 요구하지 않는다.
- `Editor` 모드는 같은 준비 후 에디터를 연다. Play 메뉴에서 Standalone Game을 권장한다. PIE에서 Esc가 에디터 재생을 끝내는 경우 Tab을 사용한다.
- `Win64`와 `Android` 모드는 RunUAT를 통해 `Builds` 아래에 Development 패키지를 만든다. Android는 UE 5.6과 호환되는 SDK·NDK·JDK와 플랫폼 지원 도구가 필요하다. Android 빌드는 가로 화면, ARM64, ASTC로 구성했다. iOS는 가로 화면 설정을 넣었으며 별도 Mac 빌드·서명 환경이 필요하다.
- 시작 맵은 엔진의 `/Engine/Maps/Entry`다. 실행 시 게임 모드가 C++로 월드·차량·카메라와 HUD를 만든다. 에디터에서 재생 전 맵이 비어 보이는 것이 정상이다. 프로젝트를 직접 열 때 생성 머티리얼이 없으면 엔진 기본 머티리얼로 대체한다.
- `Tools/material.py`는 [Unreal MaterialEditingLibrary](https://dev.epicgames.com/documentation/en-us/unreal-engine/python-api/class/MaterialEditingLibrary?application_version=5.6)로 `Content/ApexAssets`에 배경용 `M_ApexVertex`와 차량용 `M_ApexBody`를 만든다. 차량 버텍스 색의 RGB는 표면색, 알파는 거칠기로 사용한다. 생성에 실패하면 `Saved/Logs/Apex27.log`에서 PythonScriptPlugin과 자산 저장 오류를 확인한다. [Procedural Mesh Component](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/ProceduralMeshComponent?application_version=5.6)는 프로젝트에서 활성화했다.

## 기록과 복구

Unreal 버전은 프로젝트 저장 디렉터리의 `SaveGames/Apex27-0.sav`, `Apex27-1.sav`에 번갈아 저장한다. 브라우저는 해당 출처의 로컬 저장소 `apex27.v3.0`, `apex27.v3.1`을 쓴다. 두 버전의 저장소는 서로 독립적이다. 브라우저에서 파일의 위치, 출처 또는 프로필이 바뀌거나 사이트 데이터를 지우면 예전 기록이 보이지 않을 수 있다.

저장할 때 버전과 순번, FNV-1a 검증값을 기록한다. 불러올 때 길이, 버전, 검증값, 닉네임 인코딩, 옵션 범위, 순위 정렬을 확인한다. 손상된 슬롯은 건너뛰고 유효한 최신 저장본을 연다. 둘 다 손상됐으면 기본값을 사용하고 화면에 경고한다. 저장 오류가 나면 현재 세션의 상태는 유지한다. 로컬 검증값은 우발적인 손상을 감지하는 용도다.

## 코드 구조

|위치|담당|
|---|---|
|`Source/Apex27/Core/Physics.h`|동역학, 공력, ERS, 온도·마모, 충돌 손상|
|`Source/Apex27/Core/Track.h`, `Routes.inl`|팀·드라이버, 곡률, 권장 속도, 24개 코스 좌표|
|`Source/Apex27/Core/Race.h`|경기 시계, AI, 추월·충돌, 피트, 섹터 및 랩|
|`Source/Apex27/Core/Profile.h`|세션 전환, 순위표, 시즌 진행, 저장 검증|
|`Source/Apex27/Core/Mesh.h`, `World.h`|차량, 바퀴, 카메라, 트랙, 시설의 3D 메시|
|`Source/Apex27/Core/Screens.h`, `Language.h`|메뉴, HUD, 터치 영역과 한국어 표시|
|`Source/Apex27/ApexGameMode.cpp`|Unreal의 메시 업로드, 카메라, 터치·키보드·센서, Slate 닉네임 입력, 오디오, 파일 저장|
|`Tools/Web.cpp`, `Player.js`, `Player.html`|같은 코어를 WebAssembly, WebGL 2, Web Audio에 연결|
|`Tools/Scenery.inl`, `Render.js`|서킷별 풍경, 원거리 차량, 광원, 그림자 맵, 렌더링 순서|
|`Tools/World.vert`, `Finish.frag`, `Grain.frag`|표면 재질, 러버, 차량 반사, 타이어와 접지 그림자|
|`Tools/Air.glsl`, `Sky.frag`, `Sparks.vert`, `Post.frag`|대기 산란과 원경, 스파크, 블룸, 색상 변환과 속도 효과|
|`Tools/ScenePanel.html`, `ScenePanel.js`|한영 그래픽 패널과 성능 수치|
|`Tools/Fullscreen.js`, `docs/manifest.webmanifest`|모바일 웹 전체화면, 가로 전환, 홈 화면 실행 설정|
|`Tools/Lobby.html`, `Online.js`, `Room.js`, `Multiplayer.inl`|초대, 준비 상태, 호스트 검증, WebRTC와 C++ 차량 상태 동기화|
|`Data/circuits.json`, `Tools/routes.py`|좌표 데이터와 C++ 변환기|

## 재빌드와 시험

배포한 HTML로 바로 시험하려면 Node.js에서 `node Tests/player.js`를 실행한다. 소스에서 HTML을 다시 만들려면 Python 3.7 이상, Zig 0.13.0과 Node.js를 사용한다. Zig를 PATH에 두거나 `ZIG` 환경변수에 실행 파일 경로를 지정한다. Unreal 빌드에는 이 세 도구가 필요하지 않다.

```powershell
python Tools/routes.py
python Tools/build.py
node Tests/player.js
node Tests/online.js
node Tests/graphics.js
node Tests/fullscreen.js
python Tools/build.py --test
zig c++ -std=c++20 -O2 -I Source/Apex27/Core Tests/native.cpp -o Tools/cache/native.exe
.\Tools\cache\native.exe
```

- `Tests/player.js`는 배포 HTML에서 실제 WebAssembly를 읽어 메뉴 전환, 메시 좌표, 닉네임, 단일 랩 및 3랩, 재도전, 손상된 저장본 복구, 터치 페달과 시즌 재개를 검사한다.
- `Tests/online.js`는 방 인원과 입력 검증, 설정 변경 후 재준비, 두 개의 독립적인 게임 인스턴스, 5분 대전, 피트, 순위, 기권, 6인 차량 상태를 확인한다. WebRTC 서비스는 실제 브라우저 두 곳에서 별도로 확인한다.
- `Tests/graphics.js`는 두 HTML 사본과 24개 서킷의 노면 연결, 조명, 재질, 차량 메시를 확인한다. `--ref be75f56` 옵션을 추가하면 그래픽 변경 전의 입력 재생 결과와 비교한다.
- `Tests/fullscreen.js`는 전체화면 API와 WebKit 동작을 모의해 진입·종료, 가로 고정 실패, 대기실, 미지원 안내를 시험하고 앱 아이콘 크기를 확인한다.
- `Tests/drive.cpp`와 `Tests/drive.js`는 보조 조향·제동을 켜고 각 트랙에서 단독 완주, 피트 정비, AI 21대와 5분 주행을 수행한다. 바레인에서 10분과 20분도 검사한다. 결과는 `Tests/telemetry.json`에 기록한다.
- `Tests/native.cpp`는 별도의 Windows C++ 실행 파일에서 물리, 충돌, 에너지, 순위표, 24라운드 진행과 지오메트리를 확인한다. Unreal 전용 모듈을 검증하는 시험은 별도로 필요하다.

설치된 엔진 없이 게임 규칙을 시험하기 위해 WebAssembly 실행판을 추가했다. 지형과 피트레인, 팀 도색은 자체 제작한 간략한 3D 모델이다. 공식 시즌 데이터 및 과거 계측을 바탕으로 한 근사치의 범위는 [시즌 자료](Data/SOURCES.md)에 정리했다.
