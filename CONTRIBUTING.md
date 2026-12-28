# 호그와트 서바이벌에 기여하기

첫 PR이라면 [작은 작업 목록](https://github.com/WEB-0/hogwarts-survival/issues?q=is%3Aissue+is%3Aopen+label%3A%22good+first+issue%22)에서 골라 보세요. [도움이 필요한 작업](https://github.com/WEB-0/hogwarts-survival/issues?q=is%3Aissue+is%3Aopen+label%3A%22help+wanted%22)에는 모바일 조작과 렌더링 개선도 있습니다. 재현 방법이 있는 [버그 제보나 아이디어](https://github.com/WEB-0/hogwarts-survival/issues/new)도 환영합니다.

## 1. 작업 시작하기

저장소를 [포크](https://github.com/WEB-0/hogwarts-survival/fork)하고 내 계정 이름으로 아래 명령을 실행합니다. 작업하고 싶은 이슈에 댓글을 남기면 중복 작업을 줄일 수 있습니다.

```sh
git clone https://github.com/YOUR-USERNAME/hogwarts-survival.git
cd hogwarts-survival
git switch -c improve-controls
```

아래 명령은 모두 저장소 최상위 폴더에서 실행합니다. 변경하려는 부분에 맞는 경로 하나로 시작하세요.

### 웹 화면과 조작

저장소 맨 위의 HTML, CSS, JavaScript가 GitHub Pages에서 바로 실행됩니다. WebGL 2 브라우저와 Python 3가 있으면 시작할 수 있습니다.

```sh
python3 -m http.server 8743 --bind 127.0.0.1
```

[로컬 게임](http://127.0.0.1:8743/)을 엽니다. 화면을 바꿀 때는 루트 파일을 수정하고 새로고침합니다. `file://`로 열면 모듈과 WebAssembly를 불러오지 못할 수 있습니다. 서버는 Ctrl+C로 종료합니다.

### Rust 전투와 이동

Rust 2021 에디션을 사용합니다. 별도 크레이트 의존성 없이 `rustc`로 테스트할 수 있습니다. 현재 확인한 도구는 Rust 1.100.1과 Bash입니다.

```sh
bash engine/tests
engine/bin/test --list
engine/bin/test guide::tests
```

브라우저에서 바뀐 규칙을 확인하려면 WebAssembly 타깃을 추가하고 아래 명령을 실행하세요. 기존 웹 모델을 사용하므로 Mac이나 대용량 원본 리소스 없이도 진행할 수 있습니다.

```sh
rustup target add wasm32-unknown-unknown
bash engine/build-web.sh --wasm
python3 -m http.server 8743 --bind 127.0.0.1 --directory engine/public
```

같은 [로컬 주소](http://127.0.0.1:8743/)에서 확인합니다. `--wasm`은 루트의 웹 파일을 복사한 뒤 새 `core.wasm`을 작성합니다. Rust나 웹 원본을 수정한 후 다시 실행하세요. 빌드할 때 `engine/public/`의 파일은 덮어씁니다.

### C++ 모델과 Mac 앱

Apple Silicon Mac, macOS 14 이상, Xcode Command Line Tools, Rust, Python 3.11 이상, curl을 사용합니다. Metal 렌더링 검사는 GPU가 필요합니다.

```sh
python3 engine/resources.py
bash engine/build.sh
open "engine/호그와트 서바이벌.app"
```

첫 명령은 [4.3 Mac 릴리스](https://github.com/WEB-0/hogwarts-survival/releases/tag/v4.3.0-mac)에서 ZIP 한 개를 받고 SHA-256을 대조합니다. 앱을 실행하지 않고 텍스처, 배경 지형, 소리 파일 7개만 `engine/data/`에 풉니다. 이미 받은 ZIP이 있다면 `python3 engine/resources.py "/path/to/download.zip"`으로 대신할 수 있습니다.

빌드는 Rust 테스트, C++ 모델·Metal 렌더러 컴파일, 로컬 서명 검증, 자동 전투와 이동 경로 검사를 수행합니다. 앱은 저장소 안에만 생성됩니다. 배포 인증서나 Apple 계정은 필요 없습니다.

### 웹 모델과 셰이더까지 빌드하기

위 Mac 도구와 리소스에 Node.js 22 이상, npm, Google Chrome, WebAssembly 타깃이 필요합니다. C++ 모델 생성기가 Apple의 `simd` 헤더를 사용합니다.

```sh
python3 engine/resources.py
rustup target add wasm32-unknown-unknown
bash engine/build-web.sh
```

기본 빌드는 웹용 이미지와 오디오를 재사용하고 모델, 저해상도 메시, 셰이더, WASM을 다시 만듭니다. 결과물은 `engine/public/`과 `engine/dist/Hogwarts-Survival-4.3-Web.zip`입니다. ZIP을 독립된 브라우저 프레임에 불러와 시작, 패트로누스, 지도, 설정을 검사합니다.

아이콘, 텍스처, 오디오도 다시 변환할 때만 NumPy와 WebP·MP3 인코딩을 지원하는 FFmpeg를 준비하고 `bash engine/build-web.sh --media`를 사용합니다. 새 웹 파일을 추가하면 [파일 목록](engine/web-files.txt)과 [스테이징 명령](engine/build-web.sh)도 함께 갱신합니다.

## 2. 수정할 파일 찾기

| 관심 분야 | 시작할 파일 |
| --- | --- |
| 전투, 레벨, 강화, 보스 패턴 | [arena.rs](engine/src/arena.rs), [duel.rs](engine/src/duel.rs) |
| 길 찾기, 계단, 빗자루, 비행 | [paths.rs](engine/src/paths.rs), [guide.rs](engine/src/guide.rs), [flight.rs](engine/src/flight.rs) |
| 사슴의 행동과 뼈대 | [patronus.rs](engine/src/patronus.rs), [hart.h](engine/src/hart.h) |
| 성, 운동장, 장비와 캐릭터 모델 | [model.cpp](engine/src/model.cpp), [hall.h](engine/src/hall.h), [grounds.h](engine/src/grounds.h), [pitch.h](engine/src/pitch.h), [mantle.h](engine/src/mantle.h), [nimbus.h](engine/src/nimbus.h) |
| Mac 입력, 화면, 사운드 | [main.mm](engine/src/main.mm), [hud.h](engine/src/hud.h), [echo.h](engine/src/echo.h) |
| 웹 입력, 지도, 음향 | [game.js](game.js), [map.js](map.js), [audio.js](audio.js), [style.css](style.css) |
| Metal과 WebGL | [renderer.h](engine/src/renderer.h), [duel.metal](engine/src/duel.metal), [shaders.py](engine/shaders.py), [pipeline.js](pipeline.js), [render.js](render.js) |
| 웹 모델 변환과 거리별 세부 묘사 | [bake.cpp](engine/bake.cpp), [lod.mjs](engine/lod.mjs), [scene.js](scene.js) |

Rust의 `World` 필드 순서나 배열 크기를 바꾸면 [world.h](engine/src/world.h)와 [core.js](core.js)의 메모리 배치도 확인하세요. [web.rs](engine/src/web.rs)는 WASM에서만 연결됩니다. Metal 코드의 일부를 줄 번호 기준으로 추출하므로 셰이더를 편집하면 웹 빌드에서도 검증하세요.

## 3. 변경 사항 검증하기

웹 전체 빌드 후 다음 명령으로 터치 조작과 압축 해제 경로를 별도로 검사할 수 있습니다. 아래의 터치 검사는 Chrome 에뮬레이션을 사용합니다.

```sh
(cd engine && node qa/embed.cjs touch && node qa/embed.cjs plain)
```

이동과 후반 전투는 한 터미널에서 테스트할 폴더를 8743번 포트로 제공하고, 다른 터미널에서 아래 명령으로 확인합니다. 웹 UI만 작업한다면 최초 한 번 `npm ci --prefix engine/build --ignore-scripts`를 실행하고 Chrome을 준비하면 됩니다.

```sh
(cd engine && node qa/run.cjs pc && node qa/run.cjs mob)
(cd engine && node qa/advanced.cjs pc && node qa/advanced.cjs mob)
```

후반 전투 테스트는 테스트 브라우저 안에서만 레벨과 위치를 조정합니다. 수동으로 확인할 때는 변경과 관련된 항목을 골라 주세요.

- 지도나 강화 카드를 열어도 시간이 흐르고 메뉴로 일시 정지하면 멈추는지 확인합니다.
- 레벨 10에 빗자루 안내가 나오고 획득한 뒤에는 사라지는지 확인합니다.
- 터치 조작은 이동과 시점 회전을 동시에 시도하고 화면을 회전한 뒤에도 확인합니다.
- 성능 개선은 같은 장소와 화질에서 기기, 브라우저, 측정 방법, 전후 수치를 적습니다.

[언어 파일](i18n.js)을 변경했다면 로컬 서버가 실행 중일 때 저장소 최상위 폴더에서 `node engine/qa/language.cjs`를 실행합니다. Playwright WebKit이 설치된 경우 `node engine/qa/language.cjs touch`로 터치 입력도 확인할 수 있습니다. 두 테스트 모두 새 브라우저 환경에서 언어 전환, 설정 저장, 지도 표시와 저장소 링크를 검사합니다.

## 4. PR 보내기

- 한 PR에는 하나의 변경 목적을 적고 관련 이슈가 있으면 본문에 `Closes #번호`를 넣어 주세요.
- 수정 전 상황, 변경한 동작, 실행한 테스트와 확인하지 못한 환경을 알려 주세요. 화면 변경은 전후 이미지나 짧은 영상이 도움이 됩니다.
- 일반 PR에는 원본과 테스트를 담아 주세요. 루트의 `core.wasm`, `*.bin`, `material.js` 같은 생성 파일은 배포 시 관리자가 다시 빌드해 반영합니다. 앱, ZIP, 개인 설정, 서명 키, 인증 정보는 제외합니다.
- 새 모델, 음원, 이미지, 폰트를 제안한다면 출처와 사용 조건을 적어 주세요. 기존 외부 구성 요소의 고지는 [fflate](fflate-license.txt)와 [폰트](font-license.txt)에서 확인할 수 있습니다.

내 포크에 작업 브랜치를 푸시한 뒤 원본 저장소의 `main`으로 PR을 열어 주세요. 한국어와 영어 모두 환영합니다.
