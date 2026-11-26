# vr-client (Unreal 비주얼 프로토타입)

실제 전시장의 사람 위치를 가상 공간의 돼지로 바꾸고, 헤드셋(FPV 고글) 화각 안의 돼지만 보여주는 프로토타입입니다.
지금은 **가짜 사람 시뮬레이터 + 엔코더 대체 키보드 입력**으로 시각 검증만 합니다. 천장 카메라와 MCU 엔코더는 아직 연결하지 않았습니다.

## 파일

```
vr-client/
  Source/GreenPig/
    GreenPig.Build.cs     모듈 설정
    PigActor.h / .cpp     돼지 placeholder (엔진 기본 도형 조합)
    PigVisualizer.h / .cpp  시뮬레이션, 좌표 변환, 화각 판정, 디버그 선
```

## 설치 절차 (Mac 또는 PC 공통)

1. 언리얼 엔진 5.x 실행 → **New Project** → **Games** → **Blank** 선택
   - C++ 프로젝트로 생성 (Blueprint Only가 아니라 **C++**)
   - 프로젝트 이름은 **GreenPig** (모듈 이름이 맞아야 함)
2. 프로젝트 폴더의 `Source/GreenPig/` 안 파일을 이 폴더의 `Source/GreenPig/` 파일로 **덮어쓰기**
   - `GreenPig.Build.cs`는 템플릿 것을 이 파일로 교체
3. 프로젝트 파일(`GreenPig.uproject`) 우클릭 → 프로젝트 파일 생성
   - Mac: **Generate Xcode Project** (Xcode 필요)
   - Windows: **Generate Visual Studio project files**
4. 에디터에서 컴파일 (에디터 실행 시 "Would you like to rebuild?" → Yes)
5. 맵: 빈 레벨 생성 (Empty Level)
6. **Place Actors** 패널에서 `PigVisualizer` 검색 → 레벨에 드래그

## 조작

| 키 | 동작 |
|---|---|
| ← / → | 시선 회전 (엔코더 대체) |
| Space | 자동 회전 on/off (30°/s) |

Play 버튼으로 실행합니다. 키 입력은 뷰포트를 클릭해서 포커스를 준 뒤에 동작합니다.

## Details 패널에서 조정할 값

| 항목 | 의미 |
|---|---|
| FovDeg | 고글 수평 화각. 실측값으로 맞추기 (기본 45) |
| MarginDeg | 화각 가장자리 페이드 구간 (기본 5) |
| Scale (s) | 실제 1m를 가상 몇 m로 볼지 |
| PhiDeg (φ) | 가상 벽·격자 기준 회전 오프셋 |
| EncoderSign | 회전 방향이 반대로 보이면 -1 |
| NumPeople | 시뮬레이션 사람 수 |
| bDebugDraw | 노란 선: 시야 경계와 전시장 외곽, 회색: 격자, 빨간 십자: 플랫폼 |

## 확인 포인트 (이 프로토타입의 검증 목적)

1. 시선을 돌리면 돼지가 화각 가장자리에서 **부드럽게 페이드**되는지 (튀지 않는지)
2. 사람이 플랫폼 기준 오른쪽에 있을 때 **오른쪽 화면**에 돼지가 나타나는지 (회전 부호 확인)
3. 돼지가 움직이는 방향을 바라보는지
4. `Scale`, `PhiDeg`를 바꿔도 **화각 안에 들어오는 돼지 수는 변하지 않는지** (φ와 s는 위치 기준만 바꾸고 방위각은 바꾸지 않음)

## 다음 단계와 연결 지점

- **MCU 엔코더**: UART 수신 스레드에서 `SetEncoderRaw(Angle)`을 호출 (키보드 입력 대체)
- **천장 카메라**: `Walkers` 대신 Pi/융합 서버에서 받은 사람 목록을 `Pos`에 넣기
- **돼지 모델**: `PigActor` 내부만 실제 메시로 교체

## 주의

- 이 코드는 Unreal 5.x 기준으로 작성했고, 이 환경에서는 컴파일하지 않았습니다. 엔진 버전에 따라 API 이름이 다를 수 있으니 컴파일 에러 로그를 공유해 주세요.
- 돼지 색이 바뀌지 않으면 `PigActor.cpp`의 `ApplyColor`에서 머티리얼 파라미터 이름("Color")을 확인하세요.
- 바이너리 에셋(.uasset, .umap)을 나중에 추가하면 Git LFS를 사용하세요.
