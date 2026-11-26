# vr-client (Unreal 비주얼 프로토타입)

실제 전시장의 사람 위치를 가상 공간의 돼지로 바꾸고, 헤드셋(FPV 고글) 화각 안의 돼지만 보여주는 프로토타입입니다.
지금은 **초원 맵 + 가짜 사람 시뮬레이터 + 키보드 엔코더 대체**로 시각 검증만 합니다. 천장 카메라와 MCU 엔코더는 아직 연결하지 않았습니다.

## 파일

```
vr-client/
  GreenPig.uproject              언리얼 프로젝트 파일 (이걸 열면 됨)
  Source/
    GreenPig.Target.cs           게임 타깃
    GreenPigEditor.Target.cs     에디터 타깃
    GreenPig/
      GreenPig.Build.cs          모듈 설정
      GreenPig.cpp               모듈 진입점
      GrasslandActor.h / .cpp    초원 맵 생성 (평지 10km, 풀 2만 개, 태양, 하늘)
      PigActor.h / .cpp          돼지 placeholder (엔진 기본 도형 조합)
      PigVisualizer.h / .cpp     시뮬레이션, 좌표 변환, 화각 판정
      EncoderProtocol.h / .cpp   MCU 엔코더 UART 패킷 파서 (아직 미연결)
  tests/
    EncoderProtocolTest.cpp      파서 단위 테스트 (Unreal 없이 실행)
```

## 처음 여는 방법 (Mac 또는 PC 공통)

1. 언리얼 엔진 **5.5**를 설치합니다. 다른 5.x 버전이 설치돼 있으면 `GreenPig.uproject` 우클릭 → **Switch Engine Version**으로 맞추거나, 파일의 `EngineAssociation` 값을 설치 버전으로 바꿉니다.
2. `GreenPig.uproject`를 더블클릭해서 엽니다.
   - "Would you like to rebuild the game modules?" 가 나오면 **Yes**를 누릅니다. 처음 한 번 컴파일하는 데 몇 분 걸립니다.
   - Mac: 프로젝트 파일 우클릭 → **Generate Xcode Project**가 먼저 필요할 수 있습니다 (Xcode 설치 필요).
   - Windows: 우클릭 → **Generate Visual Studio project files** (Visual Studio 2022, C++ 게임 개발 워크로드 필요).
3. 빈 레벨을 만듭니다: **File → New Level → Empty Level**.
4. **Place Actors** 패널에서 `PigVisualizer`를 검색해 레벨에 드래그합니다.
   - 초원 지면, 태양, 하늘, 풀은 `PigVisualizer`가 시작할 때 자동으로 만듭니다. 따로 배치할 필요가 없습니다.
5. **Play** 버튼을 누릅니다.

## 조작

| 키 | 동작 |
|---|---|
| ← / → | 시선 회전 (엔코더 대체) |
| Space | 자동 회전 on/off (30°/s) |

키 입력은 뷰포트를 클릭해서 포커스를 준 뒤에 동작합니다.

## Details 패널에서 조정할 값

**PigVisualizer**

| 항목 | 의미 |
|---|---|
| FovDeg | 고글 수평 화각. 실측값으로 맞추기 (기본 45) |
| MarginDeg | 화각 가장자리 페이드 구간 (기본 5) |
| Scale (s) | 실제 1m를 가상 몇 m로 볼지 |
| PhiDeg (φ) | 가상 벽·격자 기준 회전 오프셋 |
| EncoderSign | 회전 방향이 반대로 보이면 -1 |
| NumPeople | 시뮬레이션 사람 수 |
| bDebugDraw | 노란 선: 시야 경계와 전시장 외곽, 회색: 격자, 빨간 십자: 플랫폼 |

**GrasslandActor** (레벨에 직접 배치한 경우 그 값을 사용)

| 항목 | 의미 |
|---|---|
| HalfSizeM | 지면 반변 (기본 5000m, 10km x 10km) |
| TuftCount / TuftSpreadM | 풀 떨기 개수와 분포 반경 |
| ClearRadiusM | 플랫폼 주변 풀을 비울 반경 (기본 3m) |
| GroundColor / TuftColor | 지면과 풀 색 |
| SunPitchDeg / SunYawDeg | 태양 방향 |

## 확인 포인트

1. 맵이 끝없이 평평한 초원으로 보이는지 (지평선에 지면 끝이 보이지 않는지)
2. 시선을 돌리면 돼지가 화각 가장자리에서 **부드럽게 페이드**되는지
3. 사람이 플랫폼 기준 오른쪽에 있을 때 **오른쪽 화면**에 돼지가 나타나는지 (회전 부호 확인)
4. `Scale`, `PhiDeg`를 바꿔도 화각 안 돼지 수는 변하지 않는지 (φ와 s는 위치만 바꾸고 방위각은 바꾸지 않음)

## 다음 단계와 연결 지점

- **MCU 엔코더** (MCU 준비 후): UART 수신 스레드에서 `FParser::Feed()`로 파싱하고 `SetEncoderRaw(Latest().YawDeg)`를 호출
- **천장 카메라**: `Walkers` 대신 Pi/융합 서버에서 받은 사람 목록을 `Pos`에 넣기
- **돼지 모델**: `PigActor` 내부만 실제 메시로 교체
- **초원 질감**: 현재는 단색 지면과 원뿔 풀이므로, 실제 풀 머티리얼과 텍스처를 넣으면 됨

## 주의

- 이 코드는 Unreal 5.5 기준으로 작성했고, 이 환경에서는 **컴파일하지 않았습니다.** 엔진 버전이나 헤더 경로가 다르면 컴파일 에러가 날 수 있으니 로그를 공유해 주세요.
- 돼지 색이 바뀌지 않으면 `PigActor.cpp`의 `ApplyColor`에서 머티리얼 파라미터 이름("Color")을 확인하세요.
- 바이너리 에셋(.uasset, .umap)을 나중에 추가하면 Git LFS를 사용하세요.
- Windows에서 생성된 `Binaries/`, `Intermediate/`, `.sln`은 Mac에서 쓸 수 없으므로 옮기지 마세요. 소스만 옮기면 됩니다.
