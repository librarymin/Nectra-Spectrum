# Prism Spectrum Studio v0.22.1 — Color Preset Gallery

v0.11의 C++20/Qt 6/D3D12, FFT Dynamics, 고급 출력, 레이어/타임라인을 유지하면서 디자인 편집을 확장했습니다. 이전 버전은 보존됩니다.


## v0.22.1 — 색상 프리셋 갤러리

- 기존 6종 색상 디자인을 유지하고 12종을 추가했습니다: Glacier, Sakura, Deep Ocean, Jade, Champagne, Crimson, Neon Circuit, Moonlight, Electric Lime, Rose Gold, Daybreak, Lavender Mist.
- 디자인 프리셋 목록과 갤러리에서 총 18종을 선택할 수 있습니다. 갤러리의 썸네일은 Prism CPU 레퍼런스 엔진으로 렌더링한 원형 스펙트럼 예시이며 실제 프로젝트의 음원, 배경, 설정에 따라 결과가 달라집니다.
- 미리보기 30/60 FPS, 프로젝트 형식, DirectX 12 및 FFmpeg 출력 파이프라인은 그대로 유지합니다.
- Windows Actions의 아티팩트 경로를 버전에 독립적인 패턴으로 변경했습니다. 기존 저장소에서 `.github/workflows/windows-build.yml`도 함께 업데이트하세요.

## v0.22 — 미리보기 FPS 및 Windows 배포 안정화

- 미리보기 상단에서 30/60 FPS를 선택합니다(기본 60). 영상 출력 FPS와 독립적이며 PC 환경설정에 저장됩니다.
- 단조 시간 기반의 정밀 타이머를 사용해 목표 FPS를 유지하고, 프레임 생성이 늦으면 지나간 스케줄을 건너뜁니다. 밀린 프레임을 쌓아서 음악과 화면이 어긋나지 않도록 합니다.
- 플레이어가 전달하는 재생 위치 변화 사이를 최대 120ms까지 보간합니다. 오디오 위치가 정체되면 보간을 제한하고 명시적 seek/재생 상태 전환 시 기준을 초기화합니다. 오디오가 없는 데모도 실제 시간에 따라 이동합니다.
- 미리보기에서 실제 생성 FPS 및 평균 프레임 생성 시간(ms)을 1초 단위로 표시합니다. GPU 쿼리 시간이나 화면 주사율과는 다른 값입니다. 느린 PC나 무거운 효과에서는 목표 60FPS를 달성하지 못할 수 있습니다.
- 기존 오프라인 영상 해상도, FPS 및 품질, HLSL 셰이더, DirectX 12, FFmpeg NVENC 파이프라인은 변경하지 않았습니다. 프로젝트 JSON v8을 유지합니다.
- MSVC 헤더, Qt signals 매크로 및 QML 타임라인 속성 충돌 수정 사항을 유지합니다. Windows 포터블 패키지에 낡은 D3DCompiler_47.dll을 동봉하지 않아 Windows 10/11의 시스템 컴파일러를 사용하도록 했습니다. 시스템 파일 자체는 수정하지 않습니다.
- Windows GUI 스모크 테스트에 미리보기 목표 전환 및 실측값 생성 검사를 추가했습니다. 실제 PC에서 60FPS 지속 가능 여부와 D3D12 GPU 출력은 배포 후 테스트해야 합니다.

### GitHub 업데이트
기존 main 브랜치에 변경 파일을 덮어쓰고 커밋하면 Windows portable build가 실행됩니다. Artifacts의 Nectra-Spectrum-Windows-x64 ZIP을 다운로드해 전체 압축을 해제한 다음 PrismSpectrum.exe를 실행하세요. 이전 버전 폴더에 DLL을 부분적으로 덮어쓰지 말고 새 폴더에 풉니다.

## v0.21 신규 기능 — 세션 관리 및 배포

### 프로젝트 작업 관리
- 편집된 프로젝트는 제목에 * 표시, 하단에 변경 상태를 표시합니다. 색상, 디자인, 레이어, 키프레임, 노드 라우팅, 이미지와 출력 설정 변경을 추적합니다.
- 60초 주기 및 정상 종료 시 변경된 프로젝트를 사용자 앱 데이터 경로에 자동 저장합니다. QSaveFile을 통한 원자적 저장을 사용하며 원본 JSON은 덮어쓰지 않습니다.
- 이전 세션 자동 저장본이 있으면 하단 복구 버튼과 프로젝트 메뉴가 활성화됩니다. 복구본을 열거나 삭제하기 전에는 덮어쓰지 않습니다. 프로젝트를 불러올 때 변경 사항이 있으면 확인합니다.
- 복구본에는 로컬 음원 경로를 기록해 복구 시 파일이 남아 있으면 재분석합니다. 파일이 없으면 수동으로 다시 연결합니다. 일반 프로젝트는 기존과 동일한 JSON v8 형식이며 음원은 별도로 관리합니다.
- 최근 프로젝트 최대 10개를 프로젝트 메뉴에서 다시 열 수 있습니다. 경로와 테마는 PC에 저장됩니다. Ctrl+S로 저장 대화상자를 엽니다.
- 자동 저장 주기 사이에 강제 종료되면 마지막 변경 사항 일부가 유실될 수 있습니다. 동일한 사용자 계정에서 여러 앱 인스턴스를 동시에 사용하는 것은 지원하지 않습니다.

### Windows 포터블 빌드

**이 ZIP은 소스 배포이며 실제 EXE/DLL은 아직 포함하지 않습니다.**

방법 A: Windows PC에 Qt 6.5+ MSVC x64, Qt Multimedia, Visual Studio 2022 C++ 데스크톱 개발, CMake가 이미 있다면:
1. 압축을 풀고 `Build-Prism.bat`을 실행합니다. C:\Qt의 일반적인 설치 경로를 자동 탐색합니다.
2. 다른 위치라면 `Build-Prism.bat "C:\Qt\6.8.3\msvc2022_64"` 형태로 실제 경로를 지정합니다.
3. 성공하면 dist 안의 PrismSpectrum 폴더에 EXE/DLL, 그리고 Windows x64 포터블 ZIP이 생성됩니다.
4. `Run-Prism.bat` 또는 배포 폴더의 `PrismSpectrum.exe`를 실행합니다.

방법 B: 로컬 PC에 Qt나 VS 빌드 도구를 설치하지 않으려면:
1. ZIP 안의 프로젝트 폴더 **내용 전체**를 GitHub 저장소 루트에 추가하고, 숨김 경로 `.github/workflows/windows-build.yml`이 포함되었는지 확인합니다.
2. Actions → Windows portable build → Run workflow를 실행합니다(main/master push 시 자동 실행).
3. 성공한 작업의 Artifacts에서 Windows-x64 결과를 받고 내부 포터블 ZIP까지 압축을 풉니다.
4. EXE와 동봉된 DLL/QML 폴더를 함께 유지하고 실행합니다.

두 방법 모두 CMake Release 빌드 → CTest → windeployqt → 배포본 GUI 및 복구 smoke test → ZIP 생성을 진행합니다. FFmpeg 실행 파일은 재배포하지 않으므로 PATH에 설치하거나 EXE 옆에 배치합니다. 선택적으로 `Install-FFmpeg.bat`을 실행해 설치합니다. Qt 라이브러리 배포 조건은 PORTABLE-README.txt를 참고하세요. 표준 빌드에서는 NVIDIA SDK 직접 인코더가 비활성화되며 FFmpeg NVENC를 사용할 수 있습니다.

### 검증
- 기존 코어 C++20 회귀 테스트 17/17 통과(Linux GCC, CPU 경로).
- Windows용 테스트에 실제 Controller 자동 저장/재시작/복구/수동 저장/최근 프로젝트 재열기/이전 복구본 보호 및 QML root 로드 스모크 테스트 추가.
- 현재 환경에서 Qt 6 / MSVC / Windows를 사용할 수 없으므로 신규 QML, 복구 및 Windows CI/패키징 실행 자체는 아직 검증하지 못했습니다.
- 렌더링 대기열, 사용자 프리셋 라이브러리, 전역 Undo/Redo, 다국어 지원은 후속 단계입니다.

## v0.20 신규 기능 — 편집 작업 공간 개편

v0.19의 렌더링 엔진과 프로젝트 JSON v8을 유지하면서 Qt Quick 편집기 작업 흐름을 정리했습니다.

### 작업 화면

- 세로 분할 작업 공간: 미리보기/재생 컨트롤과 타임라인/노드/라우팅 패널 사이의 핸들을 드래그해 높이를 재조절합니다.
- 오른쪽 Inspector를 **스펙트럼 / 모션 / 디자인 / 출력** 탭으로 구분했습니다. 기존 슬라이더, 색상, 텍스트 편집 기능을 유지합니다. 디자인 탭의 기본 팔레트에 색상 그라데이션 미리보기를 추가했습니다.
- 상단에서 Dark / Light / Pastel Sky 전환. 패널 및 그리드 색상 정리. 재생 시간코드(HH:MM:SS:FF), 정지 상태의 이전/다음 프레임 버튼을 추가했습니다. 오디오 플레이어의 밀리초 seek 특성상 영상 프레임 완전 일치까지 보장하지는 않습니다.
- 최소 창 크기 1160×780. 기존 프로젝트를 그대로 열어도 됩니다.

### 타임라인 편집

- 음원을 로드하면 실제 PCM 최소/최대 피크를 최대 8192개 구간에 저장합니다(약 64 KiB). 파형을 48px 높이 전용 레인에 표시하며 확대/이동에 맞춰 현재 구간을 최대 2048열로 집계합니다. 확대가 매우 크면 캐시 구간의 해상도로 제한됩니다.
- 타임라인 자를 확대율에 따라 적응시켰으며 1~32배 확대를 지원합니다. 파형과 비트 마커는 별도로 표시/숨김할 수 있습니다.
- 속성을 선택하고 해당 레이어의 다이아몬드를 드래그하면 이동 예정 위치와 시간을 표시합니다. 마우스 버튼을 놓을 때 한 번만 실제 키 이동을 적용합니다. 출력 FPS에 스냅하며 Snap을 켜면 가까운 비트 마커에도 스냅합니다. 대상 키 충돌은 거부합니다.
- 타임라인 실행 취소/다시 실행 최대 32개 편집 단계. 레이어 추가·복제·삭제·정렬·속성 변경, 키 생성·이동·삭제·초기화, 비트 자동 키 생성이 대상입니다. 타임라인 툴바의 ↶/↷ 또는 Ctrl+Z / Ctrl+Y를 사용합니다. 편집기 문서 내 실행 취소이며 전역 렌더링/색상 설정, 노드 배치, 이미지 교체는 이번 버전 범위에 포함하지 않습니다. 새 프로젝트/음원 로드 시 기록을 초기화하며 프로젝트에는 기록을 저장하지 않습니다.
- 설정/프리셋과 노드 라우팅은 기존 방식으로 작동합니다. 한글/영어 완전 전환, 렌더링 대기열은 아직 미구현입니다.

### 검증 결과

- GCC C++20 17종 회귀 테스트 통과. 신규 편집 테스트는 실행 취소/다시 실행, 분기 후 redo 삭제, 충돌 무시, 32개 상한, 자동 키 생성의 일괄 취소, 파형 극값/확대/무음/유효성 검사를 포함합니다.
- ASXD2 4~6초, 640×360/30fps, Aurora/Off 60프레임 SHA-256이 v0.19와 동일합니다.
- QML 소스 구조 검증 및 기존 40개 settingKey 바인딩 유지 확인. Qt 6.5 GUI 실기 빌드/실행 도구가 없는 환경이므로 실제 레이아웃, 드래그 입력, Qt signal 연결 및 Windows D3D12/NVENC은 사용자 PC에서 검증해야 합니다. 실행 파일이 아니라 빌드 가능한 것을 목표로 작성한 소스 배포입니다.

## v0.19 신규 기능 — 렌더링 최적화 및 안정화

- **FFT 공유:** 한 시점의 PCM FFT/파형을 레이어 간 공유. 최대 6개 레이어가 각자 FFT를 수행하던 구조를 최대 1회로 축소했습니다. 분석 입력만 공유하며 AGC, 엔벨로프, BPM/온셋, 파티클, 모션 잔상 상태는 각 레이어에 독립적으로 유지됩니다. 각 레이어의 개별 감도, 색상, 모션, 키프레임은 그대로 작동합니다.
- **미리보기 분석 캐시:** 최대 64개 프레임(약 1.5 MiB의 DB/파형 데이터 + 메타데이터)을 정수 샘플 중심 위치 기준 LRU로 보관합니다. 정지 미리보기에서 설정을 바꾸거나 같은 구간을 재탐색할 때 중복 FFT 계산을 줄입니다. 새 음원을 성공적으로 로드하면 캐시를 초기화합니다. 불변 PCM 사용 계약으로 주소/크기 변경 시에도 무효화합니다. 일반 CLI/출력은 전체 곡 사전 저장 없이 한 시점의 FFT만 공유합니다.
- **CPU 병렬 렌더링:** 래스터 및 Bloom을 서로 겹치지 않는 행 단위 작업으로 분배. 최대 6개 작업 스레드(호출 스레드 포함), 기본 자동 선택, 작은 화면(350,000 픽셀 미만)은 순차 처리. 각 픽셀의 프리미티브 합성 순서 및 부동소수점 연산 순서를 보존합니다. 행 작업마다 별도 전체 이미지 버퍼를 만들지 않습니다.
- 첫 레이어 프리미티브를 제자리 변환 후 벡터를 이동해 추가 복사/할당 감소. FFT 객체는 공유 모드에서 레이어별로 생성하지 않습니다.
- 명령줄에서 `--threads=1..6`, `--legacy-fft`로 비교 가능. 기본값은 공유 FFT + 자동 스레드. `prism-opt-bench`는 1/3/6 레이어 분석+장면 생성 및 해상도별 CPU 래스터/Bloom을 분리 측정하고 각 결과의 픽셀 일치를 확인합니다.
- 렌더링 입력 크기/시간 유효성 검사, Qt 출력 작업의 최상위 예외 처리 추가. 프로젝트 스키마 v8 유지. 기존 D3D12 전송/Native NVENC 경로는 그대로이며 GPU 최적화/RTX 속도 향상 검증은 이번 버전 범위에 포함되지 않습니다.

### 벤치마크

`prism-opt-bench 120 8` (3회 실행의 중앙값, 120 분석 프레임 및 8 raster 프레임/반복)

- `benchmarks/v0.19-optimization.csv` 기준: 6개 레이어의 분석+geometry 0.835 → 0.377 ms/frame (2.22x); 3개 레이어 0.473 → 0.230 ms/frame (2.06x).
- 1920×1080 CPU 래스터/Bloom 73.67 → 19.15 ms/frame (3.85x); 3840×2160 275.02 → 61.75 ms/frame (4.45x). 같은 구현의 순차 모드와 자동 병렬 모드를 비교했으며 전체 영상 출력 FPS가 아닙니다. 720p의 효과는 상대적으로 작습니다. 환경의 CPU/스레드 스케줄링에 따라 성능 변동 가능.
- 16종 GCC 휴대 가능 테스트(독립 FFT vs 공유 FFT, 6 레이어 모션 상태/geometry, LRU 재사용·무효화·상한, 순차/병렬 픽셀 정확 일치, 기존 40개 랜덤 장면 포함).
- ASXD2 4~6초 Aurora/Off 60 RGB 프레임의 이전 SHA-256 일치. 720p 2 레이어 Orbit 30 프레임의 독립 FFT+순차 CPU vs 공유 FFT+자동 CPU 바이트 단위 일치.
- ASXD2 4~6초, 4K 60fps H.264/AAC 120프레임 CLI/FFmpeg 출력 및 전체 디코딩 성공. 2초 샘플을 실제 약 35.8초에 생성했습니다(동시 작업이 있었던 CPU 환경, 전체 성능 벤치마크와 별개).
- Windows Qt/DirectX 12/NVENC 실기 검증 미수행. 전체 곡 장시간 4K60 출력의 안정성 및 실시간 렌더링 성능을 보장하지 않습니다.

## v0.18 신규 기능 — 비트 싱크와 자동 키프레임

음원을 재생하지 않고 전체 PCM을 분석하고, 타임라인 마커와 편집 가능한 키를 생성합니다. 외부 AI 모델/서비스나 음원 분리가 필요하지 않습니다.

### 분석 방식

- 기존 FFT 4096-point 스펙트럼을 480 sample(10 ms) hop으로 분석. 저역/중역/고역의 양의 로그 스펙트럼 변화량을 결합하고 적응 임계값을 적용하여 온셋을 검출합니다.
- 60~200 BPM 후보에 대한 평균 중심 정규화 자기상관을 계산하고, 반복 주기/온셋 위상을 추정하여 일정 템포 그리드를 만듭니다.
- **온셋**은 실제 음량/스펙트럼 변화 지점이며 모든 온셋이 박자는 아닙니다. **그리드**는 일정 템포 가정의 추정 박자입니다. 2배/절반 BPM, 변박, 템포 변화, 타격음이 약하거나 복잡한 음악에는 오차가 있을 수 있습니다. 별도의 다운비트/마디/곡 구조 검출이나 자동 템포 맵은 제공하지 않습니다.
- 신뢰도는 자기상관과 위상 일치도를 결합한 휴리스틱 지표(0~1)이지 정답 확률이 아닙니다. 불충분한 증거에서는 BPM 그리드 미생성. 음원 로딩 후 분석 버튼을 눌러 백그라운드 스레드에서 실행하며 진행률 및 취소를 지원합니다. 분석 데이터는 현재 로드한 음원에만 연동되며 새 음원을 성공적으로 불러오면 초기화됩니다.

### UI / 자동 생성

1. 음원 로딩 → 레이어 / 타임라인 → **비트 분석**. 연한 초록은 온셋, 파란색은 그리드 마커입니다. 자동 키 생성 대화상자에서 소스를 전환하며 눈금의 마커 근처를 클릭하면 해당 시간으로 이동합니다.
2. **자동 키 생성**에서 대상 레이어, 온셋/그리드, 크기 펄스/글로우 펄스/둘 다, 적용 간격(1/2/4/8/16개마다), 강도(5~100%), 시작/종료 시간을 지정합니다. 출력 구간을 기본으로 사용하며 레이어의 활성 범위와 교차시킵니다.
3. 각 마커 주변에 기준값 → 피크 → 기준값 키를 생성합니다. 45ms 어택, 170ms 릴리즈(최소 1프레임)와 Ease Out 보간. 마커 강도에 따른 펄스, 가까운 펄스는 겹치지 않도록 건너뜁니다. 선택한 출력 FPS에 스냅하고 구간 바깥은 기본값으로 유지합니다.
4. 생성된 키는 일반 v0.17 키와 동일하게 수정하고 저장할 수 있습니다. 기존 대상 트랙에 키가 하나라도 있으면 전체 생성 요청을 거부합니다. 빈 트랙을 선택하거나 사용자 확인을 거쳐 기존 트랙을 초기화합니다. 512개/속성 제한을 넘으면 기존 상태를 유지하고 실패하므로 구간을 축소하거나 간격을 늘리세요.
5. 프로젝트 스키마 v8 유지. 생성된 키는 저장되지만 분석 캐시는 저장하지 않으므로 마커를 다시 표시하려면 음원을 재분석해야 합니다. 기존 프로젝트와 CLI 기본 렌더링은 자동 키 생성 전까지 영향을 받지 않습니다.

### CLI 및 샘플

`prism-cli input.f32 output.rgb 640 360 30 0 4 8 --preset=0 --motion=0 --beat-sync=1 --beat-strength=85 --beat-report=report.json`

- --beat-sync=0 (onsets) / 1 (grid), --beat-every=1..16, --beat-strength=1..100.
- --beat-report=report.json 은 분석 BPM/신뢰도, 온셋/그리드 시각·강도 및 첫 레이어 키를 JSON으로 내보냅니다. --beat-sync 생략 시 분석만 하고 렌더링에는 미적용. --automation-demo는 이미 크기 키가 있으므로 함께 사용하면 기존 키 보호 규칙으로 거부됩니다.
- `examples/ASXD2-beat-sync.prism.json`에는 샘플 영상 4~12초의 실제 생성 키 154개가 있으며 `examples/ASXD2-beat-markers.csv`에는 전체 음원 분석 마커가 있습니다. 원본 음원은 별도입니다.

### 검증

- 합성 90, 120, 160 BPM 클릭: 89.9866, 120, 159.996 BPM 검출. 120 BPM 온셋 오차 55ms 이내 및 그리드 65ms 이내 테스트 통과. 조용한 클릭, 무음, 취소, 키 충돌·상한 보호, 프레임 스냅, 기준값 복원 및 렌더링 회귀 검사. C++ 테스트 총 15종 통과.
- ASXD2 21.984초: 131개 온셋, 67개 추정 그리드 마커, 185.978 BPM, 신뢰도 지표 0.5883(실제 BPM 정답과 비교하지 않았음). 4~12초 그리드 25회 펄스 / 154개 자동 키 생성.
- 비트 싱크 미사용 4~6초의 CLI RGB SHA-256은 이전 검증과 완전 일치. 샘플은 좌우 원본/비트 싱크 비교, CPU 기준 렌더러 + FFmpeg H.264/AAC 8초.
- Qt 6/Windows SDK/CMake 설치 환경 및 RTX 실기기 검증이 없어 GUI 실행/스레드 실기 검증, DirectX 12 및 Native NVENC는 미검증 상태입니다. 이전 Native NVENC 실험 제한사항 유지.

## v0.17 신규 기능 — 타임라인 자동화

기존 레이어 타임라인의 8개 속성을 유지하고 7개 트랙을 추가하여 레이어당 총 15개 속성을 편집합니다. 최대 6개 레이어, 속성별 최대 512개 키프레임.

| 신규 트랙 | 범위 / 동작 |
|---|---|
| 색상 Hue | -360~360도, 선택한 기본 팔레트의 모든 스펙트럼 색상의 색조 회전 (채도/명도/알파 유지) |
| 모션 프리셋 | 상속(-1), Off(0), Drift(1), Orbit(2), Impact(3), Glitch(4). Hold 전환 |
| 줌 / 흔들림 / 잔상 / 글리치 | 각각 -100~100, 현재 기본 설정 또는 프리셋에 더하는 강도 오프셋 |
| 회전 속도 | -200~200 오프셋, 최종 강도 -100~100으로 제한 |

- 기존 투명도, 크기, X/Y 위치, 회전 각도, 감도, 반경, 글로우 트랙 유지.
- Hold, Linear, Smooth(smoothstep), Ease In(제곱), Ease Out(역제곱) 보간. 키의 보간 설정은 **해당 키부터 다음 키까지** 적용. 첫 키 이전/마지막 키 이후에는 가장 가까운 키의 값을 유지합니다. 모션 프리셋은 이산값이라 항상 Hold입니다.
- 기존 색상 선택은 그대로 가능하며 색상 키프레임은 기본 팔레트 대비 hue만 조정합니다. 개별 RGB 색상값/배경 이미지/텍스트 애니메이션 트랙은 아직 제공하지 않습니다.
- 1/2/4/8/16배 타임라인 확대, 구간 스크롤, 이전/다음 키 이동, 선택 키 수정·삭제·시간 이동, 속성 트랙 초기화(확인 대화상자). 동일 시간 키는 갱신, 이동 대상에 이미 다른 키가 있으면 충돌을 거부하여 기존 키를 보호합니다.
- 기본값은 트랙에 키가 없을 때 적용됩니다. 새 키/시간 이동은 설정된 출력 FPS의 프레임에 맞춰 스냅됩니다. 기존 키 수정은 기존 시간을 유지합니다.
- 새 JSON 프로젝트 스키마 v8, v2~v7 읽기 및 이전 속성 인덱스 유지. 신규 트랙 기본값은 원본 모션/색상 상속. 디자인 프리셋은 타임라인을 덮어쓰지 않습니다. v8 프로젝트는 v0.16에서 열 수 없으므로 이전 버전을 별도 보관하세요.
- 공통 LayeredEngine에서 시간에 따른 Settings를 평가하므로 CPU CLI, GUI 미리보기, 기존 D3D12/FFmpeg 출력 코드 경로에 연결됩니다. 순차 재생과 seek의 에코/파티클 히스토리 차이는 남아 있습니다. 정지 상태 미리보기는 에코 자동화가 있을 때 최대 약 1초의 이력을 예열합니다. 실제 Windows/Qt/D3D12 검증은 별도 필요.

### 사용법

1. 음원을 불러온 뒤 하단 **레이어 / 타임라인**을 엽니다.
2. 레이어와 속성을 선택한 후 재생 위치를 설정합니다.
3. 수치 또는 모션 프리셋과 보간을 선택하고 **◆ 적용**을 눌러 키를 추가합니다.
4. 다른 시간으로 이동해 다음 키를 추가합니다. 기존 키는 다이아몬드를 클릭하여 선택 후 수정할 수 있습니다.
5. 선택 키 시간을 변경하려면 초 단위 입력 후 **이동**. **새 키**는 선택을 해제합니다. **트랙 초기화**는 선택 속성의 키를 모두 삭제하고 기본값으로 복원합니다.
6. 설정을 저장하고 기존 출력 메뉴에서 영상으로 내보냅니다.

### 샘플 프로젝트

`examples/ASXD2-automation.prism.json` 파일과 ASXD2 원본 음원을 불러오면 4~12초 구간의 색조/크기/회전/모션/잔상/글리치 키를 수정할 수 있습니다. 영상은 CPU CLI로 출력한 것이며 Qt GUI 화면과 픽셀 단위 일치까지 검증하지는 않았습니다.

`prism-cli input.f32 output.rgb 640 360 30 0 4 8 --preset=0 --motion=0 --automation-demo`

### v0.17 검증

- GCC C++20 14종 통과, 신규 automation 테스트: 기본 상속, easing, HSV 색상, 프리셋 Hold, 강도 제한, 키 이동 충돌, 트랙 초기화, 복제/normalize, 렌더링 색상.
- 자동화 미사용 시 ASXD2 4~6초 Aurora/Off 60프레임 RGB SHA-256 v0.16과 동일.
- ASXD2 4~12초 640×360 30fps 240프레임, H.264/AAC 출력 및 전체 디코딩 성공.
- 이 환경에는 CMake 및 Qt 6/Windows SDK/RTX 실기 테스트 환경이 없어 GCC로 직접 컴파일했습니다. Qt GUI 구문 검사/실행, 프로젝트 JSON GUI round-trip, DirectX 12와 NVENC은 실제 Windows에서 검증해야 합니다.

## v0.16 신규 기능

| 효과 | 설정 |
|---|---|
| 파티클 이동 | 방사형(기존), 궤도 회전, 중심 흡입, 비트 분출 |
| 파티클 크기/수명 | 각각 25~300%, 25~200% |
| 카메라 줌 | 저음과 비트 강도에 따른 스펙트럼 확대 (0~100) |
| 카메라 흔들림 | 비트 파형에 따른 부드러운 X/Y 움직임 (0~100) |
| 회전 | -100~100, 역방향/정지/정방향; 최대 약 40도/sec 추가 회전 |
| 스펙트럼 에코 | 실제 이전 스펙트럼 형상, 100~1000ms, 강도 0~100 |
| RGB 글리치 | 비트 시 선택된 수평 영역의 짧은 바 이동과 빨강/청록 분리 (0~100) |

- **모션 프리셋 5종:** Off (기존 v0.15 동작), Drift (부드러운 회전/잔상), Orbit (회전하는 파티클), Impact (비트 분출/줌/흔들림), Glitch (흡입 파티클/비트 색 분리). 색상·디자인 프리셋, 분석 감도·기존 노드 라우팅과 독립입니다. 파티클 효과는 기존 Particles 노드의 라우팅/강도 및 밀도·속도 설정에도 영향을 받습니다.
- 에코는 이전 화면을 통째로 저장하지 않고 레이어마다 최대 4개 시점, 시점당 최대 384개 spectrum primitive를 저장합니다. 현재 형상 뒤에 감쇠시켜 합성하므로 재귀적인 잔상이 없습니다. 높은 밀도에서는 이전 형상의 일부를 샘플링합니다. 비트 글리치는 전체 화면 점멸이 아니라 최대 256개 추가 geometry로 제한됩니다.
- 카메라 효과는 스펙트럼/파티클 형상 및 중심 이미지 위치·반경을 조정하며 텍스트는 읽기 쉽게 유지합니다. 배경 이미지는 회전하지 않습니다. 타임라인 레이어 변환은 카메라/에코 처리 이후 적용하므로 전체 화면의 픽셀 모션 블러는 아닙니다.
- 시간 기반 파라미터, 고정 시드 파티클, seek/resize 시 에코 초기화. 같은 설정/시간 순서에서 결정적으로 렌더링됩니다. 30/60fps 및 미리보기 시작 시점에 따라 역사적 샘플은 달라질 수 있습니다.
- 기존 프로젝트 v7에 additive 필드를 저장하며 새 모션 필드가 없는 이전 프로젝트를 열면 기본 Off 상태로 초기화합니다. 디자인 파일에 사용자 모션 설정도 저장됩니다. 예전 프리셋에 없는 새 필드는 현재 설정을 유지합니다.
- 기존 CPU/Qt/D3D12 및 투명·고급 출력 경로는 공통 geometry를 이용합니다. v0.15 Native NVENC의 실험적 상태 및 단색/텍스트·이미지 제한은 그대로입니다.

### 사용법

1. 디자인 프리셋으로 색상과 기본 스타일을 선택합니다.
2. 오른쪽 설정에서 **모션 그래픽** → Drift / Orbit / Impact / Glitch 중 선택 후 적용합니다.
3. 저음·비트 줌, 흔들림, 회전, 에코, 글리치를 독립적으로 조절합니다.
4. 파티클 이동/수명/크기 및 기존 Particles 노드 연결을 조정합니다.
5. 원래 v0.15 모션으로 돌아가려면 Off를 선택합니다. Off는 기존 노드에서 발생하는 기본 효과와 Bloom을 제거하지 않습니다.

### 검증 및 샘플

- GCC C++20/Linux 휴대 가능 회귀 테스트 13종 통과. 신규 테스트는 Off 정확한 픽셀 일치, 카메라, 에코 상한과 seek/resize 초기화, 결정적 glitch/particle, 5개 프리셋 및 10개 시각화 모드, 다층 알파/Bloom을 검사합니다.
- ASXD2 4~6초, 640×360 30fps, Aurora, Off의 CLI RGB 60프레임 SHA-256은 v0.15와 동일: `c492213364896435cc5197fea3b069927e89f44d55280e6d43366a1f50f301c4`.
- 비교 영상은 같은 ASXD2 4~9초 구간, Aurora 4개 패널 (Original/Orbit/Impact/Glitch), 1280×720 30fps 150프레임, H.264/AAC. CPU CLI 렌더링을 FFmpeg로 합성했으며 실제 GPU/Qt UI 녹화가 아닙니다.
- CLI 재현: `prism-cli input.f32 output.rgb 640 360 30 0 4 5 --preset=0 --motion=2`. --motion=0..4 (Off/Drift/Orbit/Impact/Glitch).
- 이 환경에는 Windows SDK/Qt/실제 RTX GPU가 없으므로 Windows GUI 빌드와 D3D12/Native NVENC 실기기 렌더링은 미검증입니다. 새 모션은 기존 primitive 계약을 이용하며 실제 GPU 성능 향상이나 프레임률을 주장하지 않습니다.

## v0.15 신규 기능 — Native NVENC (실험적)

기존 FFmpeg NVENC 경로는 D3D12 RGBA 레이어를 CPU로 readback한 뒤 Qt 합성 및 raw RGBA pipe를 사용합니다. 새 경로는 단색 배경과 스펙트럼의 premultiplied alpha/Bloom을 HLSL로 GPU에서 합성하고, 동일 D3D12 device의 RGBA8 default-heap 텍스처를 NVENC에 등록합니다. raw RGBA를 CPU로 복사하지 않고 압축 비트스트림만 CPU에 가져옵니다. FFmpeg는 비디오 재인코딩 없이 stream-copy하고 오디오 AAC 및 MP4/MKV mux를 담당합니다. 압축 elementary stream 임시 파일만 사용하며 원본 영상 프레임 파일은 생성하지 않습니다.

- **지원 범위:** 실험적 H.264/HEVC 8-bit, MP4/MKV, 짝수 출력 크기, 60fps 이하, 불투명 단색 배경, 제목 OFF, 배경 이미지/중앙 이미지 없음, D3D12 그래픽. 원형 바, 색상, 레이어, 타임라인, Bloom은 그대로 이용할 수 있습니다.
- AV1/10-bit, 이미지, 제목, 움직이는 배경, 투명/ProRes/PNG 출력은 기존 경로에서 계속 지원합니다. Native 선택 시 호환되지 않는 장면/빌드/그래픽/드라이버 또는 직접 인코딩 실패는 전체 구간을 기존 FFmpeg NVENC 경로로 다시 렌더링합니다. 기존 strict NVENC 정책에 따라 CPU로 조용히 바뀌지 않습니다. PNG/ProRes는 기존 CPU 전용 정책이며 Native 메뉴는 숨겨집니다.
- SDK가 설치되지 않은 일반 빌드에서는 Native backend stub을 사용하고 기본 Auto/CPU/NVENC 기능은 유지됩니다. Native 항목은 실험적 opt-in이며 Auto는 새 경로를 자동 시도하지 않습니다.
- NVENC SDK 13.x의 리소스 등록/매핑, D3D12 graphics/input fence 및 encoder/output fence, 비트스트림 lock/unlock, EOS 및 리소스 해제를 구현했습니다. DLL은 Windows System32의 NVIDIA 드라이버 설치본을 동적으로 로드합니다. SDK 헤더/라이브러리/드라이버는 배포 ZIP에 포함하지 않습니다.
- 이 버전의 Native 경로는 **단일 GPU 텍스처를 동기 재사용**합니다. 프레임 순서와 리소스 수명을 우선하여 B-frame/Lookahead/AQ를 끄고 P4/low-latency CQP 23/19/15를 사용합니다. 기존 FFmpeg의 VBR CQ와 동일한 화질/비트레이트를 뜻하지 않습니다. 완전 무복사·GPU-encoder 비동기 파이프라인이나 실측 속도 향상을 주장하지 않습니다.
- 기존 v0.14 다중 버퍼 경로는 기존 출력에 그대로 유지됩니다. 새 경로의 HLSL 합성/색 변환은 Qt/FFmpeg와 양자화 차이가 있을 수 있습니다.

### Windows SDK 빌드 및 시험

1. VS 2022 C++/Windows SDK/CMake, NVIDIA Video Codec SDK 13.x(공식 사이트에서 별도 다운로드) 및 SDK에 대응하는 NVIDIA 드라이버 준비. [NVIDIA SDK](https://developer.nvidia.com/video-codec-sdk), [NVENC API Guide](https://docs.nvidia.com/video-technologies/video-codec-sdk/13.1/nvenc-video-encoder-api-prog-guide/index.html).
2. Qt 없이 먼저 `Build-Native-NVENC.cmd "C:\SDK\Video_Codec_SDK_13.x"` 실행.
3. FFmpeg/ffprobe PATH 설정 후 `Test-Native-NVENC.cmd` 실행: H.264/HEVC 각 60프레임 실제 텍스처 인코딩, MKV stream-copy, 디코딩/프레임 수 확인.
4. 앱 빌드: `Build-Native-NVENC.cmd "C:\SDK\Video_Codec_SDK_13.x" "C:\Qt\6.x.x\msvc2022_64"`. `build-native\Release\PrismSpectrum.exe` 실행.
5. 단색 배경, 제목 OFF, 이미지 없음, H.264 또는 HEVC 8-bit 선택 → Native NVENC (실험적) 선택 → 출력. Native 완료 표시가 나오는지 확인합니다. 실패 시 기존 FFmpeg NVENC 경로와 실패 원인을 표시합니다.

### 실제 검증 범위

- Linux/GCC C++20 회귀 테스트 12종 통과, SDK 미설치 stub에서 직접 인코딩을 거부하는 동작 확인.
- ASXD2 4~6초/640×360/30fps/Aurora CPU CLI 60프레임 SHA-256은 v0.14와 일치.
- **소프트웨어 생성** H.264/HEVC elementary stream (B-frame 없음)을 FFmpeg에서 비디오 stream-copy + AAC 오디오와 MP4/MKV로 mux하는 네 조합 모두 실제 파일 생성, 60프레임 디코딩 및 오디오 스트림 확인. 이 테스트는 실제 Native NVENC 출력 검증이 아닙니다.
- 이 실행 환경에는 Windows SDK/Qt/NVIDIA Video Codec SDK/RTX GPU가 없습니다. 신규 Windows 코드의 컴파일, GPU 렌더 타깃 등록, NVENC 하드웨어 인코딩, 색상 및 출력 FPS는 미검증입니다. 실험적 기능이며 Windows의 실제 SDK 빌드/스모크 테스트를 먼저 수행해야 합니다. 드라이버별 인코딩 지연/오류·시간 초과 시 리소스 정리도 추가 실기기 검증이 필요합니다.

## v0.14 신규 기능

- DirectX 12 렌더러에 `submit(scene)` / `collect()` API를 추가했습니다. 명령 제출 후 즉시 반환하고, FIFO 앞 프레임의 완료 fence를 기다린 뒤 해당 슬롯의 읽기 버퍼만 CPU로 회수합니다. 슬롯별 명령 할당기, 명령 리스트, primitive upload, readback, timestamp 및 fence 번호를 분리합니다.
- 공유 렌더 타깃과 Bloom 타깃은 동일한 Direct Queue의 순서에 따라 재사용됩니다. 모든 명령 리스트의 끝에서 렌더 타깃 상태를 복원합니다. 여러 GPU 큐의 동시 렌더링이나 NVENC zero-copy는 아닙니다.
- 읽기 버퍼 행 정렬(256바이트)을 고려해 64 MiB 예산으로 1~3개 슬롯을 선택합니다. 720p/1080p/세로 FHD는 3개, UHD 4K는 2개입니다. 현재 지원 출력 해상도 기준이며 최댓값을 넘는 임의의 대형 단일 프레임은 예산보다 클 수 있습니다. 공유 렌더 타깃, 업로드 버퍼, Qt 이미지, v0.13의 별도 인코더 큐는 이 예산에 포함되지 않습니다.
- 오프라인 export producer는 최대 슬롯 수만큼의 장면을 **시간 순서대로 분석 → GPU 제출 → FIFO 순서 회수/Qt 합성 → FFmpeg 큐 전송**합니다. 마지막 부분 배치도 순서대로 처리합니다. Auto 모드에서 GPU 오류가 발생하면 아직 인코더에 게시하지 않은 배치 전체를 저장된 장면으로 CPU 재렌더링(FFT/타임라인 분석 재실행하지 않음). 강제 D3D12 모드는 오류를 표시하고 중단합니다.
- 실시간 미리보기는 지연을 줄이기 위해 기존 동기 방식으로 유지합니다. GPU 오류 이후 Auto 모드는 1프레임 CPU 처리로 전환합니다.
- 호환성 테스트: 명령 프롬프트에서 `set PRISM_GPU_SYNC=1`을 설정하고 앱을 실행하면 오프라인 GPU 경로에서도 동기식 프레임 처리로 되돌릴 수 있습니다. `set PRISM_GPU_SYNC=`으로 해제합니다. 기본값은 비동기입니다.
- 디자인, 오디오 분석, 프리셋, v7 프로젝트 스키마, H.264/HEVC/AV1/ProRes/PNG 출력 설정은 변경하지 않았습니다.

### v0.14 검증

- Linux GCC C++20: 기존 10개 회귀 테스트와 신규 `prism-frame-slots-test`, 총 11개 실행 파일 통과.
- 새 FIFO 테스트: 깊이 1/2/3, 30,000회 무작위 전이에서 재사용 충돌, 순서, 누락/중복, full/empty 거부, drain 및 해상도별 row pitch 예산 검사.
- ASXD2 4~6초/640×360/30fps/Aurora의 60프레임 CLI RGB SHA-256은 v0.13과 일치: `c492213364896435cc5197fea3b069927e89f44d55280e6d43366a1f50f301c4`. 이는 CPU CLI의 회귀 검증이고 실제 GPU 비동기 픽셀 검증이 아닙니다.
- Windows용 `prism-gpu-test --warp` 또는 `--hardware`에 11개 서로 다른 장면의 동기/비동기 전체 RGBA 바이트 비교, Bloom 토글, 홀수 이미지 크기, 슬롯 재사용, 큐 full/empty, 크기 변경 및 drain 검사를 추가했습니다.
- `Benchmark-GPU.cmd`는 720p/FHD/4K에서 각각 동일 장면의 동기/비동기 배치 처리 ms/frame과 속도 비율, 전체 RGBA 일치 여부를 측정합니다.
- 실행 환경에 Windows SDK, Qt, CMake, D3D12/NVENC GPU가 없어 Windows 코드 컴파일/실행과 실제 GPU 성능은 미검증입니다. 하드웨어 속도 향상 숫자를 제시하지 않습니다. GPU fence 시간 초과 시 기존 방식대로 사용 중지 및 제한된 시간 동안 정리를 시도하며, GPU 정지 상황은 Windows에서 추가 검증해야 합니다.

### Windows 테스트 절차

1. VS 2022 C++ Desktop Development + Windows SDK + CMake 설치.
2. `Build-GPU-Test.cmd` 실행 (Qt 없이 C++ 코어, WARP, 실제 GPU 테스트).
3. `Benchmark-GPU.cmd` 실행 (동기/비동기 속도 비교, 출력 결과 보관).
4. Qt 6.5 이상에서 `Build-Prism.cmd` 실행 후, 같은 프로젝트를 기본값과 `PRISM_GPU_SYNC=1`로 각각 출력해 프레임 수, 영상 품질, 출력 속도를 비교합니다.

## v0.13 신규 기능

- CPU 레퍼런스 링을 래스터화할 때 빈 원 내부/외부 계산을 건너뜁니다. 실제 coverage/안티앨리어싱/합성 수식은 그대로입니다.
- CPU Bloom의 완전히 비어 있는 샘플과 결과에 영향을 줄 수 없는 합성 처리를 건너뜁니다. 동일한 수식, 해상도, 필터 및 시각 효과를 유지합니다.
- 오프라인 출력은 순서대로 분석/렌더하는 단일 producer와 FFmpeg 파이프를 전담하는 consumer로 분리했습니다. 1~3 프레임의 bounded FIFO (지원 해상도에서는 큐만 최대 64 MiB, 4K 2프레임; 제작 중 프레임 및 인코더 메모리는 별도). FFmpeg 입력은 1 MiB 청크, 전송 30초 무진행 시 오류, 취소 및 오류 시 대기 해제와 임시 파일 정리를 수행합니다.
- 출력 중 처리 FPS/예상 남은 시간(프레임 전송 기준), 완료 시 처리 FPS와 큐 사용량을 표시합니다. 인코더의 최종 flush/파일 저장 시간은 전송 FPS에 포함되지 않습니다.
- D3D12에서 Bloom 보조 텍스처는 첫 사용 시 생성하고 해상도 변경 전까지 재사용합니다. 읽기 행이 정렬된 경우 단일 memcpy로 CPU에 복사합니다. GPU fence 대기 및 CPU 경유 FFmpeg 입력은 남아 있으므로 GPU zero-copy는 아닙니다.
- 프로젝트 스키마 v7과 v0.12 디자인/테마/출력 설정을 유지합니다.

### 실측: CPU reference + Bloom (프레임 렌더 단계만)

동일한 238 primitives 장면, 10회 측정, GCC C++20 -O3, Linux 실행 환경의 두 번째 측정. GPU·Qt 합성·DSP·인코딩·디스크 I/O 제외. 같은 실행 환경에서도 성능 변동 가능.

| 해상도 | v0.12 ms/frame | v0.13 ms/frame | 속도 비율 |
|---|---:|---:|---:|
| 1280×720 | 82.5813 | 27.8225 | 2.97x |
| 1920×1080 | 191.305 | 48.9205 | 3.91x |
| 3840×2160 | 795.591 | 188.295 | 4.23x |

각 크기에서 샘플링 checksum 동일. 추가로 40개 무작위 장면 전체 RGBA를 이전 알고리즘과 byte 단위 비교하여 일치했습니다. ASXD2 4~6초, 640×360/30fps, Aurora 프리셋 60프레임 CLI RGB 결과도 전체 byte 단위 일치(SHA-256 c492213364896435cc5197fea3b069927e89f44d55280e6d43366a1f50f301c4). CLI 렌더+raw 파일 쓰기 실측 2.302초 → 0.948초. 별도 FFmpeg H.264/AAC 영상 60프레임, 2초 디코딩 성공. 원본 음원은 소스 ZIP에 포함하지 않습니다.

### 검증 및 재현

- GCC C++20으로 기존 8개 회귀 테스트 및 새 performance/frame-queue 테스트(총 10개 실행 파일) 통과.
- 새 테스트: `tests/performance_test.cpp` (v0.12 참조 알고리즘과 전체 픽셀 비교), `tests/frame_queue_test.cpp` (FIFO/백프레셔/종료/취소/용량 제한).
- 원시 측정: `benchmarks/v0.13-cpu-benchmark.csv`. 두 버전의 `prism-render-bench --cpu WIDTH HEIGHT 10`으로 재현 가능.
- 이 환경에는 CMake/Qt/Windows SDK/RTX GPU가 없어 실제 Windows Qt 빌드, D3D12 및 NVENC, GUI 병렬 파이프의 종단간 성능은 검증하지 못했습니다. Windows에서 Build-Prism.cmd로 빌드하고 동일 프로젝트를 실제 출력해 비교해야 합니다. CUDA/NVENC 직접 텍스처 연동은 다음 단계입니다.


## v0.12 신규 기능

- 편집기 UI 테마: Dark, Light, Pastel Sky. 타임라인/노드 패널도 테마 색상을 사용하며 QSettings에 저장합니다. UI 테마는 영상 출력 색상과 독립입니다.
- 6개 디자인 프리셋: Aurora (민트/블루), Powder Sky (흰 배경과 하늘색·라벤더), Ember (오렌지·레드), Violet (보라·핑크), Ink (밝은 배경/어두운 바), Sunset (피치·라벤더). 적용하면 색상, 그라데이션, 바 두께·방향, Bloom, 배경 스타일을 변경하지만 오디오 분석, 선택한 시각화 모드 및 타임라인은 유지합니다.
- 2색 기본, 3색 원형, 3색 주파수, 3색 레벨 색상 모드. 시작/중간/끝 색상과 중간색 위치, 원형 그라데이션 회전 설정. 색상 선택 대화상자 및 HEX 직접 입력. 주파수/레벨 모드는 스펙트럼 바·파형·레이더 등에서 해당 위치/신호에 대응하며, 구체는 깊이 기반으로 대응합니다.
- 원형/직선 바의 두께 및 최소 간격 설정. 둥근 끝과 평평한 끝. 원형 바 방향은 기본(더블 바 스타일의 기존 동작 유지), 안쪽, 양방향. 일반 원형 파형은 두께/간격 설정에 반응하며 바 끝 모양과 방향은 바 스타일용입니다.
- 평평한 바는 새 primitive ID 3으로 CPU 레퍼런스, CPU RGB raster, Qt QPainter, HLSL D3D12 경로에 연결했습니다. 기존 인스턴스 구조 크기 48바이트 유지.
- 기본 헤일로/단색/움직이는 그라데이션 배경. 배경색, 이동 속도 및 강도 조절. 배경 이미지는 우선하고 투명 배경 출력은 배경을 제외합니다. 밝은 단색/그라데이션 배경에서 중앙 이미지가 없을 때 제목의 대비를 조정합니다.
- 사용자 디자인 프리셋 JSON 저장/불러오기: 스타일, 모양, 색상, 배경 및 시각화 효과 설정만 저장합니다. 음원, 이미지, 출력 설정, 타임라인, 분석 감도, UI 테마는 변경하지 않습니다. 프로젝트 JSON v7는 새로운 디자인 설정을 저장하고 v2~v6의 기본 디자인을 유지하도록 구현했습니다.

### 사용 순서
1. 편집기 테마에서 Pastel Sky를 선택하면 흰색/하늘색 계열의 UI로 변경됩니다.
2. 디자인 프리셋에서 원하는 장면 스타일을 선택하고 적용합니다. 예: Powder Sky.
3. 색상 및 이미지 섹션에서 그라데이션, 세 색상 및 배경 스타일을 세부 조정합니다.
4. 디자인 프리셋 저장 버튼으로 `.prismdesign.json`을 저장한 후 다른 프로젝트에서 불러올 수 있습니다.
5. 기존의 영상 또는 PNG 시퀀스 출력을 사용합니다.



## v0.11 신규 기능

- **Enhanced / Legacy 분석 모드**: 새 프로젝트 기본 Enhanced. v2~v5 기존 JSON 프로젝트는 Legacy를 기본으로 가져와 기존 반응을 유지합니다. v6에 분석 설정을 저장합니다. 언제든 모드 전환 가능.
- 기존 Blackman 4096-point FFT를 사용하되, Enhanced에서는 주파수 로그 간격의 대역별 power 평균과 peak를 합산합니다. 좁은 대역은 인접 bin의 power 보간. Blackman coherent gain 및 단측 진폭 보정(+13.56 dB). 단일 정현파 기준이며 대역별 RMS 음압을 의미하지 않습니다.
- 자동 감도: 활성 대역 90백분위에 대한 제한된 gain(-18~+12 dB), 상승 1.6초/감쇠 220ms 시간 상수, RMS가 -55 dBFS 이하일 때 새로운 증폭 목표 금지. 자동 감도 해제 가능. 화면에 첫 활성 레이어의 보정 dB 표시.
- 독립 Attack 5~250ms (기본 35ms), Release 20~1500ms (기본 180ms). 프레임 간격에 따른 지수 보간으로 FPS 변경 시 시간 상수를 유지합니다. 기존 Smooth 슬라이더는 Legacy 전용.
- 노이즈 게이트 -100~-45dBFS (기본 -80), 고역 틸트 0~6dB/oct (기본 2). 진폭 보정된 스펙트럼 bin에 적용하는 시각화 제어입니다. 오디오 자체에는 EQ/압축을 적용하지 않습니다.
- 시각화용 압축 곡선과 완만한 rational soft-knee: 0.58부터 완만하게 압축, 0.995에 점근. 강한 입력에서 값이 서로 뭉치는 것을 줄이고 최대 반경의 여유를 확보합니다.
- 노드 오디오 에너지 및 기존 onset/BPM 분석은 유지. 현재 FFT 해상도는 11.72Hz이며 극저음에는 여전히 한계가 있습니다. 정확한 악기 분리 및 CQ 변환은 미구현입니다.

### 조절 방법
1. 초기 추천: Enhanced, 감도 95%, 헤드룸 18dB, 자동 감도 켜기, Attack 35ms / Release 180ms.
2. 빠르게 반응하게 하려면 Attack을 줄이고, 잔상이 길다면 Release를 줄입니다.
3. 바가 너무 크게 올라오면 감도를 낮추거나 헤드룸을 올립니다. 자동 감도 해제 시 음원의 절대 레벨 차이가 더 잘 드러납니다.
4. 고음이 너무 약하면 고역 보정을 올리고, 작은 신호까지 과하게 나타나면 노이즈 게이트를 높이세요.

### ASXD2 비교
원본 음원 약 21.97초, 30fps 659프레임, 144개 바, 기존과 동일한 기본 라우팅. 과부하 프로필은 두 모드 모두 감도 220%, 헤드룸 0, Spectrum 라우트 강도 100%로 고정합니다.

| 설정 | Legacy P95 | Enhanced P95 | 95% 이상 바 비율 (Legacy → Enhanced) |
|---|---:|---:|---:|
| 기본 감도 95% | 45.85% | 60.39% | 0% → 0% |
| 과부하 220% | 99.13% | 85.65% | 25.17% → 0% |

P95는 전체 프레임의 정규화된 바 레벨 95백분위(픽셀 길이가 아님); 과부하 평균 바 레벨은 78.02% → 75.80%입니다. 단일 음원 측정이며 모든 음악에서 동일할 보장은 없습니다. 원본 음원은 ZIP에 포함하지 않습니다. `benchmarks/ASXD2-spectrum-metrics.csv`에 원시 통계가 있습니다.



## v0.10 신규 기능

| 출력 형식 | 색 깊이 / 알파 | 오디오 |
|---|---|---|
| H.264 MP4/MKV | 8-bit, 불투명 | AAC |
| HEVC MP4/MKV | 8/10-bit, 불투명 | AAC |
| AV1 MP4/MKV | 8/10-bit, 불투명 | AAC |
| ProRes MOV (4444 / 4444 XQ) | 10-bit 인코더 입력, 선택형 알파 | PCM 24-bit |
| PNG 시퀀스 | RGB8 또는 RGBA8 무손실 | 없음 |

- 오른쪽 출력 섹션에서 코덱 선택 후 ProRes 4444/MOV 또는 PNG 시퀀스를 선택하면 투명 배경 체크박스가 표시됩니다. 이 두 형식은 CPU 인코더이며 그래픽 렌더러(D3D12/CPU)는 독립입니다. ProRes 최고 품질은 4444 XQ를 선택합니다.
- 투명 배경에서는 배경 이미지와 배경 그라데이션을 제외하지만 중앙 이미지, 스펙트럼, Bloom 및 제목/아티스트는 유지합니다. 미리보기 체크무늬는 출력에 포함되지 않습니다. 기존 GPU/CPU premultiplied RGBA를 straight alpha로 변환해서 인코더에 전송합니다.
- PNG 시퀀스는 상위 폴더를 선택하면 새로운 Prism-Sequence-날짜시간 폴더에 frame_000000.png, frame_000001.png ... 및 sequence.json을 저장합니다. JSON에 FPS, 해상도, 원본 구간, 투명 여부 및 프레임 수를 기록합니다. 오디오는 포함되지 않으므로 편집기에서 원본 음원과 별도로 합성하세요. 4K/60fps PNG는 매우 큰 저장 공간을 사용할 수 있습니다.
- 임시 디렉터리에서 프레임을 내보낸 뒤 프레임 수를 확인하고 최종 이름으로 이동합니다. 실패/취소 시 임시 파일 정리를 시도합니다. 기존 파일이나 폴더는 덮어쓰지 않습니다.
- HEVC/AV1은 10-bit 설정에서 CPU yuv420p10le, NVENC p010le 사용. HEVC에는 Main10 프로필을 지정합니다. 동일한 코덱/비트 깊이를 유지한 채 인코더만 폴백합니다. H.264는 8-bit만 제공합니다.
- **현재 렌더러와 Bloom 내부 정밀도는 RGBA8입니다.** 10-bit 및 ProRes는 8-bit 프레임을 변환해 코덱/편집 호환성을 제공할 뿐 원본 색 정밀도가 늘어나지 않으며 HDR도 아닙니다. 네이티브 10-bit/float 렌더 타깃은 추후 작업입니다.
- 프로젝트 JSON v5에 bitDepth와 transparent 설정을 추가하고 이전 버전 v2/v3/v4를 읽도록 구현했습니다. 이전 프로젝트는 기본 8-bit 불투명 설정입니다.



## v0.9 신규 기능

| 코덱 | NVIDIA NVENC | CPU 인코더 | 컨테이너 |
|---|---|---|---|
| H.264 / AVC | h264_nvenc | libx264 | MP4, MKV |
| H.265 / HEVC | hevc_nvenc | libx265 | MP4, MKV |
| AV1 | av1_nvenc | libsvtav1 → libaom-av1 | MP4, MKV |

- 출력 섹션에서 해상도 / 30·60fps / 품질 / 그래픽 렌더러 / 코덱 / 컨테이너 / 인코딩 장치를 독립 선택합니다.
- Auto는 실제 출력 해상도·프레임레이트와 코덱/컨테이너로 작은 시험 영상을 만들어 해당 인코더를 검사합니다. 실패 시 같은 코덱의 다음 후보로 이동합니다. CPU와 NVENC 강제 모드는 각각 해당 장치만 시험합니다. 이미 시작된 본 렌더링 중 실패하면 자동 재시작하지 않습니다.
- 선택한 실제 인코더 이름을 진행률·완료 메시지에 표시합니다. 코덱 선택을 임의로 변경하지 않습니다.
- HEVC MP4는 hvc1 태그 지정, MP4 faststart, MKV는 Matroska muxer 사용. 모두 8-bit YUV420p + AAC 320k로 구현합니다.
- 3단계 품질 프리셋은 코덱마다 다른 CRF/CQ를 사용합니다. 수치가 같아도 코덱별 품질·비트레이트가 동일하지 않습니다.
- JSON v4에 코덱/컨테이너를 저장하고 v2/v3 프로젝트는 기본 H.264/MP4로 가져오도록 구현했습니다.
- 프레임 출력은 기존 오프라인 방식입니다. GPU 렌더링과 NVENC는 독립적이며 GPU→NVENC zero-copy는 아직 미구현입니다.

### 사용 방법
1. 음원 및 스펙트럼 레이어 설정.
2. 오른쪽 오프라인 출력에서 코덱과 컨테이너 선택. RTX 4070 Ti SUPER에서는 우선 Auto를 선택하고 실제 인코더 표시 확인.
3. 영상 렌더링 버튼으로 새 파일에 저장. 기존 파일을 덮어쓰지 않습니다.
4. 재생기/편집기에서 HEVC 또는 AV1을 지원해야 합니다. 호환성이 우선이면 H.264/MP4 사용.

위는 v0.9 당시의 기능입니다. v0.10에서 10-bit 인코딩/투명 배경/PNG 시퀀스를 추가했습니다.

## v0.7 신규 기능
- 최대 6개의 스펙트럼 레이어: 순서, 표시, 이름, 복제, 삭제, 개별 스타일 및 활성 시간 설정. 타임라인의 위쪽 레이어가 먼저 그려지고 아래쪽 레이어가 나중에 합성됩니다.
- 각 레이어의 투명도, 크기, X/Y 위치, 회전, 감도, 반경, 글로우에 키프레임을 추가합니다. 위치는 화면 크기의 %, 회전은 도 단위입니다. 감도·반경·글로우는 프로젝트 기본값에 대한 비율입니다.
- Hold/Linear/Smoothstep 보간, 프레임 단위 키 시간 스냅, 512개의 키/속성. 첫 키 이전 및 마지막 키 이후에는 해당 경계 키 값을 유지합니다. 속성에 키가 존재하면 기본값보다 키 값이 우선합니다.
- Qt 편집기의 하단 탭: 레이어/타임라인, 노드 그래프, 오디오 라우팅. 출력 포트 선택 후 입력 포트를 클릭해 연결하고, 입력만 클릭하면 해제합니다. 노드 이름 영역을 드래그해서 원하는 위치에 배치합니다.
- v3 프로젝트 JSON에 레이어/키프레임/노드 위치를 저장합니다. v2 프로젝트를 열 때 기본 단일 레이어와 초기 노드 배치를 사용하도록 구현했습니다. 음원은 별도로 로드합니다.
- 미리보기 및 오프라인 출력은 동일한 LayeredEngine/키 평가를 사용합니다. 모션을 관리하는 엔진 상태는 레이어별로 독립적입니다.

### 편집 순서
1. 음원을 로드하고 레이어 추가 버튼으로 두 번째 스펙트럼을 만듭니다.
2. 레이어를 선택하고 스타일, 표시 여부, 시작/종료 시간(초)을 지정합니다. 종료 -1은 곡 끝을 의미합니다.
3. 타임라인을 클릭하여 원하는 시간으로 이동합니다. 재생을 멈춘 상태에서 속성, 값, 보간 방식을 선택하고 ◆ 추가를 누릅니다.
4. 다른 시간에서 다른 값을 입력해 키를 추가합니다. ◆ 삭제는 현재 속성의 가장 가까운 키(±0.06초)를 삭제합니다.
5. 노드 그래프에서 오디오 신호와 효과를 연결하고 라우팅 탭에서 강도를 조절합니다. 프로젝트를 저장한 뒤 오프라인 MP4 출력을 실행합니다.

제약: 실제 그래프는 6개의 오디오 출력 → 8개의 효과 입력(입력마다 최대 한 연결)의 구조입니다. 임의의 효과 연쇄나 신규 노드 생성, 레이어별 오디오 분리/색상/별도 이미지·영상 트랙, 타임라인 확대/축소 및 곡선 편집기는 아직 없습니다. 배경·제목·앨범 이미지와 Bloom 후처리는 장면 전체에 한 번 적용됩니다. 레이어마다 FFT/모션 처리를 수행하므로 레이어 수가 늘면 성능 비용도 늘어납니다.

## v0.6 기반 기능

- HLSL 기반 half-resolution Bloom: 밝은 영역 추출 + 가로 Blur → 세로 Blur → 원본 레이어 합성. 3개의 fullscreen postprocess draw로 구현합니다.
- Bloom 켜기/끄기, 강도, 밝기 임계값 및 반경 조절. 기존 오디오 Bloom 노드의 신호가 강도에 연결됩니다.
- premultiplied RGBA8 레이어 합성, 홀수 크기·리사이즈·Bloom 비활성화 경로.
- CPU 참조 Bloom 및 좌표 보간 사전 계산 최적화. DirectX 12 사용 불가 시 CPU 폴백에서도 후처리 유지.
- 파티클 밀도·속도·잔상 제어, 최대 512개 파티클, D3D12 인스턴스 배치로 그려지는 도트/트레일. 입자 위치와 수명 계산은 아직 CPU 담당입니다.
- 구체 디자인의 원근 투영, 후면/전면 깊이 명암, 위도/경도 wire mesh와 깊이 정렬.
- GPU timestamp query / CPU wall-clock 측정, 편집기 및 출력 진행률에서 처리 시간 표시.
- 기존 C++ FFT, 10종 시각화, 8개 반응 효과, Qt 편집기, H.264/HEVC/AV1 CPU/NVENC 오프라인 출력, v2/v3 JSON 가져오기 호환 유지. 신규 설정도 저장합니다.

## Windows 빌드

Windows 11 + Visual Studio 2022 Desktop development with C++, Windows SDK, CMake 3.21+, Qt 6.5+ MSVC x64 (Qt Quick/Quick Controls/Multimedia), FFmpeg PATH 설정이 필요합니다.

실제 Qt 키트 경로를 넣어 실행합니다.

```bat
Build-Prism.cmd "C:\Qt\6.x.x\msvc2022_64"
```

Release 빌드, 기본 CPU 테스트, windeployqt 수행 후 `Run-Prism.cmd`에서 실행합니다. RTX 4070 Ti SUPER에서는 그래픽 렌더러 Auto, 인코더 Auto를 먼저 사용하고 실제 표시되는 GPU/인코더 이름을 확인하세요.

Qt 없이 먼저 D3D12 GPU 경로를 시험하려면 `Build-GPU-Test.cmd` (Visual Studio/Windows SDK/CMake 필요)를 실행합니다. GUI 빌드 후에는 `Test-GPU.cmd`를 실행하세요.

```bat
build\Release\prism-gpu-test.exe --warp
build\Release\prism-gpu-test.exe --hardware
```

WARP와 실제 GPU 테스트에서 홀수 해상도, clear/resize/reuse, premultiplied GPU 출력 및 CPU 참조 Bloom 결과 비교를 수행합니다. CPU 테스트는 기본 CTest에 포함됩니다. WARP는 성능 검증이 아니며 실제 GPU와 별개입니다.

## 성능 측정

`Benchmark-GPU.cmd`는 1280×720 / 1920×1080 프레임의 CPU Bloom 참조 레이어와 실제 D3D12 레이어 처리 시간을 측정합니다.

```bat
build\Release\prism-render-bench.exe --hardware 1920 1080 20
```

- CPU reference + Bloom: CPU 레이어 생성·합성 시간
- GPU wall: 인스턴스 준비/upload, GPU 처리, fence 및 readback 포함 CPU 관측 시간
- GPU timestamp: 커맨드 리스트의 primitive + Bloom + 복사 실행 구간 (지원 시)
- 레이어 시간 비교는 FFT, Qt 합성, 인코딩, 디스크 I/O를 제외합니다. 프로그램 전체 렌더링 FPS와 다릅니다.

현재 Linux에서 동일 640×360 / 238 primitives / 5프레임 CPU 참조 벤치마크의 Bloom 샘플링 최적화 전후 평균은 약 69.3ms → 35.1ms였습니다. 소수 프레임의 개발 환경 측정치로, Windows 및 RTX 4070 Ti SUPER의 성능과 동일하다고 볼 수 없습니다.

## 구조

```
core/      FFT/STFT window, scene & node engine, particles, timeline/keyframes
gpu/       D3D12 offscreen, instance packing, CPU reference/Bloom, timings
shaders/   primitives.hlsl + bloom.hlsl (빌드 시 내장)
app/       Qt/QPainter composition, GPU selection, FFmpeg export
qml/       editor/settings, layer timeline, node graph
tools/     CPU CLI & renderer benchmark
tests/     core, timeline, GPU contract/comparison, Bloom contract
```

렌더링 파이프라인: C++ Scene → D3D12 primitive RGBA8 → bright/horizontal blur(half) → vertical blur(half) → composite(full) → fence/readback → QPainter 배경·이미지·텍스트 합성 → 미리보기/FFmpeg. CPU 모드는 동일 Bloom 수식의 참조 레이어를 사용합니다. CPU 폴백 미리보기는 부하 완화를 위해 최대 640×360으로 작게 그립니다.

이 버전은 **GPU에서 파티클/스펙트럼과 Bloom을 그리되**, 배경 이미지 및 제목 합성·입자 시뮬레이션·FFT는 CPU에 유지하는 하이브리드 구조입니다. GPU readback 동기화가 남아 있으므로 GPU→NVENC zero-copy, 직접 swapchain 또는 비동기 다중 프레임 파이프라인은 미구현입니다. Bloom이 켜진 RGBA 레이어는 내부용이며 MP4 내보내기 알파 채널과 다릅니다.

## 포터블 테스트

```sh
g++ -std=c++20 -pthread -O2 -Icore -Igpu core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp gpu/packing.cpp gpu/bloom.cpp gpu/stub.cpp tests/bloom_test.cpp -o prism-bloom-test
./prism-bloom-test
g++ -std=c++20 -pthread -O2 -Icore -Igpu core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp gpu/packing.cpp gpu/bloom.cpp gpu/stub.cpp tests/gpu_test.cpp -o prism-gpu-test
./prism-gpu-test
g++ -std=c++20 -pthread -O2 -Icore core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp tests/core_test.cpp -o prism-core-test
./prism-core-test
g++ -std=c++20 -pthread -O2 -Icore core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp core/timeline.cpp core/analysis_cache.cpp tests/timeline_test.cpp -o prism-timeline-test
./prism-timeline-test
```

CPU CLI는 premultiplied 레이어와 Bloom을 합성한 raw RGB24를 출력합니다. Qt 전용 이미지/제목 합성은 미포함입니다. 위 예제의 --layered-demo는 CLI에서 두 번째 도트 레이어에 회전/크기 키를 적용하는 내장 시연 설정이며 Qt 프로젝트 파일 로더는 아닙니다.

```sh
g++ -std=c++20 -pthread -O2 -Icore -Igpu core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp gpu/packing.cpp gpu/bloom.cpp gpu/stub.cpp core/timeline.cpp core/analysis_cache.cpp core/beat_sync.cpp tools/cli.cpp -o prism-cli
ffmpeg -i input.mp3 -ac 1 -ar 48000 -f f32le analysis.f32
./prism-cli analysis.f32 - 1280 720 30 6 0 5 --layered-demo | ffmpeg -f rawvideo -pix_fmt rgb24 -s 1280x720 -r 30 -i pipe:0 -i input.mp3 -map 0:v:0 -map 1:a:0 -c:v libx264 -pix_fmt yuv420p -c:a aac -t 5 sample.mp4
```

## 검증과 남은 작업

v0.7: Linux GCC에서 타임라인 코어 및 기존 회귀 테스트를 실행했습니다. 합성 테스트 음원의 두 레이어/키프레임 320×180, 30fps, 24프레임 H.264/AAC 렌더링 및 전체 디코딩 성공.

이전 v0.6 검증: Linux에서 GCC C++20 컴파일 및 테스트: FFT/soft-knee/라우팅/10개 모드, instance layout, premultiplied alpha, Bloom off/zero strength, 가로/세로 halo, threshold, 홀수/1픽셀 해상도 및 empty surface, perspective orb. Bloom 계약 테스트는 ASan/UBSan도 통과했습니다 (환경 제약으로 누수 검사 제외). CPU CLI로 Bloom이 합성된 3D orb 320×180/30fps H.264/AAC MP4 15프레임 생성 및 전체 디코딩 확인.

**Windows SDK, Qt 6, D3D12 GPU 및 HLSL 컴파일러가 없는 환경에서 Windows 빌드, Qt GUI, QML 실행 및 v4 프로젝트 파일 실제 저장/불러오기, 실제 GPU Bloom 셰이더 컴파일·실행 및 NVIDIA NVENC는 미검증입니다.** 따라서 이 ZIP은 개발 소스이며 Windows 실행파일, 실제 GPU 성능 보증은 포함하지 않습니다. 위 WARP/하드웨어 검증을 로컬에서 수행해야 합니다.

네이티브 UI에는 v0.3 장면 프리셋 버튼/브라우저 실시간 녹화가 아직 이식되지 않았습니다. AI 음원 분리는 보류했습니다. 투명 배경/PNG 시퀀스는 v0.10에서 추가했습니다.

ASXD2 제공 음원으로 두 레이어(원형 바 + 회전/확대 도트)의 480×270/30fps 4초 H.264/AAC 시연 영상을 생성했습니다. 120프레임 디코딩 확인. 이 시연은 CPU CLI 출력으로 Qt GUI 및 D3D12의 실제 실행 검증은 아닙니다.

## v0.9 인코더 테스트

Qt 없이 공유 인코더 설정 코드와 FFmpeg 통합 테스트를 실행할 수 있습니다.

```sh
g++ -std=c++20 -pthread -O2 -Icore core/encoding.cpp tests/encoding_test.cpp -o prism-encoding-test
./prism-encoding-test
g++ -std=c++20 -pthread -O2 -Icore core/encoding.cpp tools/encoding_plan.cpp -o prism-encoding-plan
python tests/test_encoding_integration.py ./prism-encoding-plan
```

Linux에서 위 단위 테스트와 8개 CPU 인코딩 조합(H.264, HEVC, AV1 두 인코더 × MP4/MKV)을 통과했습니다. FFprobe로 코덱, 프레임 수, 해상도, 픽셀 포맷, AAC, HEVC hvc1 태그를 점검하고 전체 디코딩도 확인했습니다. 기존 ASXD2 음원 4초를 동일한 480×270/30fps raw 프레임으로 렌더링한 뒤 libx265 및 libsvtav1으로 각각 MP4 120프레임을 생성하고 디코딩했습니다. 샘플은 품질 동등 조건의 압축률/성능 벤치마크가 아닙니다.

실제 Windows Qt UI와 작업 스레드, D3D12, NVIDIA NVENC, 프로젝트 JSON 저장/불러오기 및 사용자 PC의 지원 코덱은 미검증입니다. 본 테스트는 공유 인코딩 옵션과 독립 FFmpeg 실행을 검증한 것으로 GUI의 자동 폴백 동작 자체를 실기 테스트한 것은 아닙니다.

## v0.10 검증

```sh
g++ -std=c++20 -pthread -O2 -Icore core/encoding.cpp tests/encoding_test.cpp -o prism-encoding-test
./prism-encoding-test
g++ -std=c++20 -pthread -O2 -Icore core/encoding.cpp tools/encoding_plan.cpp -o prism-encoding-plan
python tests/test_advanced_export.py ./prism-encoding-plan
python tests/test_encoding_integration.py ./prism-encoding-plan
g++ -std=c++20 -pthread -O2 -Icore -Igpu core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp gpu/packing.cpp gpu/bloom.cpp gpu/stub.cpp tests/alpha_test.cpp -o prism-alpha-test
./prism-alpha-test
```

Linux GCC에서 인코더 옵션, premultiplied → straight alpha 변환 및 실제 스펙트럼 알파를 검증했습니다. FFmpeg/FFprobe로 RGBA PNG 픽셀 일치, RGB PNG, ProRes 4444 MOV의 0/128/255 알파 밴드 및 PCM 오디오, 불투명 ProRes, HEVC/AV1 10-bit CPU 코덱×컨테이너 6개 조합과 이전 8-bit 8개 조합을 검증했습니다. 실제 Windows Qt/QML 실행, D3D12 및 NVENC, 프로젝트 저장/복원, GUI 작업 스레드의 시퀀스 임시 폴더 이동은 미검증입니다.

## v0.11 테스트 및 샘플 재현
```sh
g++ -std=c++20 -pthread -O2 -Icore core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp tests/dynamics_test.cpp -o prism-dynamics-test
./prism-dynamics-test
g++ -std=c++20 -pthread -O2 -Icore core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp tools/spectrum_metrics.cpp -o prism-spectrum-metrics
ffmpeg -i input.mp3 -ac 1 -ar 48000 -f f32le analysis.f32
./prism-spectrum-metrics analysis.f32 30 95
./prism-spectrum-metrics analysis.f32 30 220
```
CPU CLI에서 `--legacy`는 이전 반응, 기본값은 Enhanced, `--stress`는 비교용 과부하 프로필입니다. 기존 `--layered-demo`, `--transparent`와 조합 가능합니다. 타임라인에 진입·seek·모드 전환 시 상태를 재설정하므로 장시간 플레이한 상태와 임의 위치 미리보기의 AGC 및 잔상은 정확히 같지 않을 수 있습니다. Windows Qt GUI와 실제 D3D12/NVENC는 아직 검증하지 못했습니다.

검증 결과: C++ 코어/다이내믹스/타임라인/GPU 계약/Bloom/알파/인코딩 테스트 모두 통과. 기존 8-bit 8개 조합 및 고급 출력(10-bit 6개 조합, PNG/ProRes 알파) FFmpeg 회귀 테스트 통과. v0.10 CPU CLI와 v0.11 Legacy의 ASXD2 첫 30프레임 RGB 바이트가 동일했습니다. 6초 비교 영상(960×540/30fps/180프레임)을 생성하고 전체 디코딩을 확인했습니다. 위쪽은 기본 95%, 아래쪽은 과부하 220%; 왼쪽 Legacy, 오른쪽 Enhanced입니다.

## v0.12 검증

```sh
g++ -std=c++20 -pthread -O2 -Icore -Igpu core/prism.cpp core/motion.cpp core/dynamics.cpp core/design.cpp core/raster.cpp core/timeline.cpp core/analysis_cache.cpp gpu/packing.cpp gpu/bloom.cpp gpu/stub.cpp tests/design_test.cpp -o prism-design-test
./prism-design-test
```

CPU 디자인 테스트는 3색 스톱/원형 이음새, 두께·간격, flat cap 팩킹 및 알파 커버리지, flat line 레이어 변환, 배경 이동, 내장 프리셋 렌더링을 확인합니다. 기존 FFT/dynamics/타임라인/GPU 계약/Bloom/알파/인코딩 단위 테스트를 통과했습니다. 실제 D3D12 셰이더 컴파일/실행 및 Windows Qt UI(색상 선택, 테마, 사용자 프리셋 저장/불러오기)는 미검증입니다. CPU CLI `--preset=0..5`로 프리셋을 재현할 수 있습니다. CLI의 배경/스펙트럼은 Qt 전용 이미지/제목을 포함하지 않습니다.

추가 검증: ASXD2 3초를 6개 프리셋으로 각각 480×270/30fps 렌더링하고 3×2 비교 영상(1440×540, 90프레임, H.264/AAC)을 생성해 전체 디코딩했습니다. Windows Qt GUI 스크린샷이 아니라 실제 CPU CLI 출력입니다. 기존 8/10-bit 및 PNG/ProRes FFmpeg 통합 테스트도 통과했습니다.
