#!/bin/bash
# Run after build.sh. The default local mode never uploads the app.
set -euo pipefail
cd "$(dirname "$0")"
mode=${1:-local}
app=${2:-"호그와트 서바이벌.app"}
name=$(basename "$app")
out=${3:-dist}
case "$mode" in local|release) ;; *) echo 'Use local or release' >&2; exit 64;; esac
test -d "$app/Contents/MacOS" || { echo '먼저 bash build.sh 로 앱을 빌드하세요.' >&2; exit 1; }
version=$(plutil -extract CFBundleShortVersionString raw "$app/Contents/Info.plist")
binary=$(plutil -extract CFBundleExecutable raw "$app/Contents/Info.plist")
lipo -verify_arch arm64 "$app/Contents/MacOS/$binary"
codesign --verify --strict --verbose=2 "$app"
if [[ $mode == release ]]; then
    : "${SIGN_ID:?Developer ID Application 인증서 이름을 SIGN_ID로 지정하세요.}"
    : "${NOTARY_PROFILE:?키체인 프로필 이름을 NOTARY_PROFILE로 지정하세요.}"
    [[ "$SIGN_ID" == 'Developer ID Application: '* ]] || { echo 'Developer ID Application 인증서가 필요합니다.' >&2; exit 1; }
    security find-identity -v -p codesigning | grep -F "\"$SIGN_ID\"" >/dev/null || {
       echo '키체인에서 유효한 서명 인증서와 개인 키를 찾지 못했습니다.' >&2; exit 1;
    }
fi
mkdir -p "$out"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/moonward.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
copy="$tmp/$name"
ditto --norsrc --noextattr "$app" "$copy"
if [[ $mode == release ]]; then
    # Only the app is sent to the notary service. The project stays local.
    codesign --force --timestamp --options runtime -s "$SIGN_ID" "$copy"
    codesign --verify --strict --verbose=2 "$copy"
    ditto -c -k --keepParent "$copy" "$tmp/submit.zip"
    xcrun notarytool submit "$tmp/submit.zip" --keychain-profile "$NOTARY_PROFILE" --wait --output-format json > "$tmp/result.json" || { cat "$tmp/result.json" >&2; exit 1; }
    cat "$tmp/result.json"
    [[ $(plutil -extract status raw "$tmp/result.json") == Accepted ]] || exit 1
    xcrun stapler staple "$copy"
    xcrun stapler validate "$copy"
fi
archive="Hogwarts-Survival-$version-macOS-arm64-$mode.zip"
ditto -c -k --sequesterRsrc --keepParent "$copy" "$tmp/$archive"
unzip -tq "$tmp/$archive"
ditto -x -k "$tmp/$archive" "$tmp/check"
check="$tmp/check/$name"
codesign --verify --strict --verbose=2 "$check"
test -x "$check/Contents/MacOS/$binary"
if [[ $mode == release ]]; then
    xcrun stapler validate "$check"
    syspolicy_check distribution "$check"
    spctl --assess --type execute --verbose=2 "$check"
else
    echo '로컬 확인용입니다. 공개 배포용 서명과 Apple 공증은 포함하지 않습니다.'
fi
(cd "$tmp" && shasum -a 256 "$archive" > "$archive.sha256")
mv "$tmp/$archive" "$tmp/$archive.sha256" "$out/"
(cd "$out" && shasum -a 256 -c "$archive.sha256")
echo "$out/$archive"
