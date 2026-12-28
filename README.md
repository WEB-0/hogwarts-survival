# 호그와트 서바이벌

[**웹에서 플레이**](https://web-0.github.io/hogwarts-survival/)　·　[**Play in English**](https://web-0.github.io/hogwarts-survival/?lang=en)　·　[**Mac용 다운로드**](https://github.com/WEB-0/hogwarts-survival/releases/download/v4.3.0-mac/Hogwarts-Survival-4.3-macOS-arm64-local.zip)　·　[설치 안내와 체크섬](https://github.com/WEB-0/hogwarts-survival/releases/tag/v4.3.0-mac)

대연회장에서 검은 호수까지, 밀려오는 디멘터를 상대로 살아남으세요. 기억 조각을 모아 주문을 강화하고 은빛 사슴을 소환하세요. 레벨 10이 되면 퀴디치 경기장 앞에 있는 빗자루를 탈 수 있습니다.

**English** · [Play in your browser](https://web-0.github.io/hogwarts-survival/?lang=en) on desktop or mobile. Use the language button on the title screen or in the pause menu. The downloadable Mac build is in Korean.

## 함께 개발하기

[기여 가이드](CONTRIBUTING.md)　·　[첫 기여에 좋은 이슈](https://github.com/WEB-0/hogwarts-survival/issues?q=is%3Aopen+is%3Aissue+label%3A%22good+first+issue%22)　·　[전체 이슈](https://github.com/WEB-0/hogwarts-survival/issues)

버그 제보, 플레이 피드백, 코드 PR을 환영합니다. Mac과 웹이 같은 [Rust 전투·이동 코드](engine/src/arena.rs)와 [C++ 3D 모델](engine/src/model.cpp)을 공유합니다. [Mac 앱](engine/src/main.mm)은 Objective-C++과 Metal, [웹과 모바일](game.js)은 WebAssembly와 WebGL 2로 동작합니다.

저장소를 내려받고 최상위 폴더에서 원하는 명령을 실행하세요. 웹 미리 보기와 Rust 테스트는 별도의 원본 리소스 없이 사용할 수 있습니다.

```sh
# Rust가 설치돼 있다면 전투·비행·길 안내 테스트를 실행합니다.
bash engine/tests

# 웹 미리 보기 서버를 실행한 뒤 http://127.0.0.1:8743/ 을 엽니다.
python3 -m http.server 8743 --bind 127.0.0.1
```

[빌드와 검증 방법](CONTRIBUTING.md)에서 Mac 앱, WASM, 전체 웹 빌드 중 필요한 절차를 선택하세요. 이 저장소에는 별도의 프로젝트 전체 라이선스가 지정되어 있지 않습니다. 외부 라이브러리와 폰트의 고지는 각각 [fflate](fflate-license.txt), [Noto Serif KR](font-license.txt)에서 확인할 수 있습니다.

## Mac에서 실행하기

Mac용 4.3 테스트 빌드(81.5 MB)는 Apple Silicon과 macOS 14 이상이 필요합니다. ZIP을 풀고 앱을 응용 프로그램 폴더로 옮겨 실행하세요. 로컬 서명본으로 Apple 공증을 받지 않아 실행이 차단될 수 있습니다. 이 경우 설치 없이 [웹 버전](https://web-0.github.io/hogwarts-survival/)을 이용하세요.

## 조작법

| 동작 | 키보드와 마우스 | 모바일 |
| --- | --- | --- |
| 이동과 시점 | WASD와 마우스 | 왼쪽과 오른쪽 드래그 |
| 패트로누스 | E | 사슴 버튼 |
| 회피 | Space | 회피 버튼 |
| 지도와 강화 | Tab, 숫자 1~3 | 지도 버튼, 카드 탭 |
| 빗자루 탑승과 착륙 | R | 화면 아래 버튼 |
| 비행 중 상승, 하강, 회피 | Space, C, Q | 위아래 화살표, 회피 버튼 |

지팡이는 자동으로 발사됩니다. 지도를 보거나 주문을 고르는 중에도 전투는 계속됩니다.
