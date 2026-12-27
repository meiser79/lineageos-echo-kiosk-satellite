#!/usr/bin/env bash
# Turn a device's newest build into a GitHub release in the form the Echos'
# system updates look for: tagged <device>-<release>, titled
# "<device name> <release>", with lineageos-echo-kiosk-satellite-<release>-<device>.zip,
# its .sig and its .sha256. See docs/releasing.md.
#
#   DEVICE=rook scripts/release.sh       or   make release DEVICE=rook
#
# The release is the one the device's changelog names on top, and the
# commit it points at is HEAD, which must be clean, on GitHub and no newer
# than the build. The release stays a draft, which no Echo installs, unless
# PUBLISH=1. GH_REPO=<owner>/<repo> releases somewhere other than origin's
# repository.
#
# The notes take upstream's form: SUMMARY="This release ..." opens them,
# the changelog's section follows as Changes, then Updating, the device's
# Requirements (scripts/release-requirements/<device>.md) and Download.
# NOTES=<file> replaces them. NOTES_ONLY=1 RELEASE=<release> SUMMARY=...
# only rewrites the notes of a release that exists, from its checksum and
# the commit its tag points at.
set -euo pipefail

REPO_ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORKSPACE_DIR="$(realpath "${ECHO_WORKSPACE:-$REPO_ROOT/workspace}")"
TREE="$(realpath "${LINEAGE_TREE:-$WORKSPACE_DIR/lineage-18.1}")"
DEVICE="${DEVICE:-}"
# NOTES_ONLY=1 takes the release from RELEASE, the changelog's top one by default.
NOTES_RELEASE="${RELEASE:-}"
OUT="$TREE/out/target/product/$DEVICE"

die() { echo "ERROR: $*" >&2; exit 1; }

case "$DEVICE" in
  athena|biscuit|cannoli|cheesecake|checkers|cronos|crown|donut|radar|rook) ;;
  *) die "set DEVICE to athena, biscuit, cannoli, cheesecake, checkers, cronos, crown, donut, radar or rook" ;;
esac
for tool in gh git openssl sha256sum unzip; do
  command -v "$tool" >/dev/null || die "$tool is not installed"
done
gh auth status >/dev/null 2>&1 || die "gh is not logged in (gh auth login)"

CHANGELOG="$REPO_ROOT/CHANGELOG-$DEVICE.md"
NAME="$(bash -c "$(sed -n '/^device_name()/,/^}/p' "$REPO_ROOT/scripts/build.sh"); device_name $DEVICE")"
[[ -n "$NAME" ]] || die "scripts/build.sh has no device_name for $DEVICE"

# notes FILE RELEASE SHA256 BUILD_SHA: the release notes, as upstream writes
# them. A link into the repository would not resolve on the release page,
# so it points at GitHub's copy on main.
notes() {
  local file="$1" release="$2" sha256="$3" build="$4"
  local updater noun guide headline requirements
  case "$DEVICE" in
    biscuit|cannoli|cheesecake|donut) updater=BiscuitService noun=Dot ;;
    radar) updater=BiscuitService noun=Echo ;;
    rook) updater=EchoService noun=Spot ;;
    *) updater=EchoService noun=Show ;;
  esac
  case "$DEVICE" in
    athena) guide=echo-show-8-2nd-gen.md ;;
    biscuit) guide=echo-dot.md ;;
    cannoli) guide=echo-dot-5th-gen.md ;;
    cheesecake) guide=echo-dot-with-clock.md ;;
    checkers) guide=echo-show-5-1st-gen.md ;;
    cronos) guide=echo-show-5.md ;;
    crown) guide=echo-show-8.md ;;
    donut) guide=echo-dot-3rd-gen.md ;;
    radar) guide=echo-2nd-gen.md ;;
    rook) guide=echo-spot.md ;;
  esac
  # The title says Echo Show 8 (1st gen), the headline (1st Gen).
  headline="$(sed -E 's/\(([0-9]+(st|nd|rd|th)) gen\)/(\1 Gen)/' <<<"$NAME")"
  requirements="$REPO_ROOT/scripts/release-requirements/$DEVICE.md"
  [[ -s "$requirements" ]] || die "no $requirements: write the device's requirements there or pass NOTES"
  {
    echo "## LineageOS for the $headline, Kiosk Satellite Edition $release"
    echo
    echo "$SUMMARY"
    echo
    echo "### Changes"
    echo
    # Every entry of the release's section, Added, Changed and Fixed in one
    # list.
    awk -v r="$release" '/^## / { if (n) exit; if ($2 == r) n = 1; next }
         n && /^- / { print; next } n && NF && !/^### / { print }' "$CHANGELOG"
    echo
    echo "### Updating"
    echo
    if [[ "$updater" == BiscuitService ]]; then
      echo "Install it from the $noun's **Firmware** entity in Home Assistant or from Kiosk Satellite's remote admin. BiscuitService installs it into both slots and restarts the $noun twice. Kiosk Satellite and its settings stay. Keep the $noun on its own power adapter, not a USB hub, or TWRP may not start. If your $noun cannot get online yet, install this release by hand from TWRP with the steps in the [$NAME guide](docs/$guide#installing), leaving out \`twrp wipe data\`."
    else
      echo "Install it from the $noun's **Firmware** entity in Home Assistant or from Kiosk Satellite's remote admin. EchoService downloads it, checks it and restarts the $noun into TWRP, which installs it and starts Android again. Kiosk Satellite and its settings stay. If your $noun cannot get online yet, install this release by hand from TWRP with the steps in the [$NAME guide](docs/$guide#installing), leaving out \`twrp wipe data\`."
    fi
    echo
    echo "### Requirements"
    echo
    cat "$requirements"
    echo
    echo "### Download"
    echo
    echo "\`$file\`, build \`${build:0:10}\`."
    echo
    echo "SHA-256: \`$sha256\`"
    echo
    echo "\`$file.sig\` is the release signature. $updater checks it before it installs an update. $NAME releases are tagged \`$DEVICE-\`. $updater only installs those."
  } | sed -E "s#\]\((docs/|CHANGELOG-)#](https://github.com/$GH_REPO/blob/main/\1#g"
}

# The top heading of the changelog is the release, such as
# "## 2026.11.2 - 2026-11-15". An Unreleased one means it is not named yet.
TOP="$(grep -m1 '^## ' "$CHANGELOG" | cut -c4-)"
RELEASE="${TOP%% *}"
[[ "$TOP" != Unreleased ]] || die "rename '## Unreleased' in CHANGELOG-$DEVICE.md to the release, commit and build again"
[[ "$RELEASE" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "CHANGELOG-$DEVICE.md starts with '## $TOP', not a release"
TAG="$DEVICE-$RELEASE"

GH_REPO="${GH_REPO:-$(git -C "$REPO_ROOT" remote get-url origin |
  sed -E 's#^(git@github\.com:|ssh://git@github\.com/|https://github\.com/)##; s#\.git$##')}"

[[ -n "${NOTES:-}" || -n "${SUMMARY:-}" ]] ||
  die "set SUMMARY to the notes' opening sentence, such as SUMMARY=\"This release lets you pick the microphone Kiosk Satellite hears.\""

if [[ "${NOTES_ONLY:-0}" == 1 ]]; then
  RELEASE="${NOTES_RELEASE:-$RELEASE}"
  TAG="$DEVICE-$RELEASE"
  FILE="lineageos-echo-kiosk-satellite-$RELEASE-$DEVICE.zip"
  DIST="$WORKSPACE_DIR/releases/$TAG"
  mkdir -p "$DIST"
  if [[ -n "${NOTES:-}" ]]; then
    cp "$NOTES" "$DIST/notes.md"
  else
    gh release view "$TAG" --repo "$GH_REPO" >/dev/null 2>&1 || die "$GH_REPO has no release $TAG"
    grep -q "^## $RELEASE " "$CHANGELOG" || die "CHANGELOG-$DEVICE.md has no section $RELEASE"
    SHA256="$(gh release download "$TAG" --repo "$GH_REPO" --pattern "$FILE.sha256" --output - | cut -d' ' -f1)"
    # A draft has no tag yet, only the commit it will tag.
    if [[ "$(gh release view "$TAG" --repo "$GH_REPO" --json isDraft --jq .isDraft)" == true ]]; then
      BUILD="$(gh release view "$TAG" --repo "$GH_REPO" --json targetCommitish --jq .targetCommitish)"
    else
      BUILD="$(gh api "repos/$GH_REPO/commits/$TAG" --jq .sha)"
    fi
    [[ "$BUILD" =~ ^[0-9a-f]{40}$ ]] || die "cannot read the commit of $TAG"
    [[ "$SHA256" =~ ^[0-9a-f]{64}$ ]] || die "cannot read the checksum of $TAG"
    notes "$FILE" "$RELEASE" "$SHA256" "$BUILD" >"$DIST/notes.md"
  fi
  gh release edit "$TAG" --repo "$GH_REPO" --notes-file "$DIST/notes.md" >/dev/null
  echo "Rewrote the notes of $TAG on $GH_REPO from $DIST/notes.md."
  exit 0
fi

# The tag points at HEAD, so HEAD must be what was built and be on GitHub.
[[ -z "$(git -C "$REPO_ROOT" status --porcelain)" ]] || die "the checkout has uncommitted changes"
HEAD_SHA="$(git -C "$REPO_ROOT" rev-parse HEAD)"
gh api "repos/$GH_REPO/commits/$HEAD_SHA" --silent 2>/dev/null ||
  die "$GH_REPO does not have HEAD ${HEAD_SHA:0:10} yet: push first"
if gh release view "$TAG" --repo "$GH_REPO" >/dev/null 2>&1; then
  die "$GH_REPO already has a release $TAG"
fi

BUILT="$(ls -t "$OUT"/lineage-18.1-*-"$DEVICE".zip 2>/dev/null | head -n 1)"
[[ -f "$BUILT" ]] || die "no build of $DEVICE in $OUT: run CLEAN=1 make $DEVICE"
(( $(stat -c %Y "$BUILT") >= $(git -C "$REPO_ROOT" log -1 --format=%ct HEAD) )) ||
  die "$(basename "$BUILT") is older than HEAD: run CLEAN=1 make $DEVICE again"

# check-image.sh also fails when the image reports another release than
# the changelog's.
DEVICE="$DEVICE" "$REPO_ROOT/scripts/check-image.sh" "" "$BUILT" ||
  die "the image failed its checks"

DIST="$WORKSPACE_DIR/releases/$TAG"
FILE="lineageos-echo-kiosk-satellite-$RELEASE-$DEVICE.zip"
rm -rf "$DIST"
mkdir -p "$DIST"
cp "$BUILT" "$DIST/$FILE"
"$REPO_ROOT/scripts/sign-release.sh" "$DIST/$FILE"
(cd "$DIST" && sha256sum "$FILE" >"$FILE.sha256")
SHA256="$(cut -d' ' -f1 "$DIST/$FILE.sha256")"

if [[ -n "${NOTES:-}" ]]; then
  [[ -s "$NOTES" ]] || die "NOTES=$NOTES is empty or missing"
  cp "$NOTES" "$DIST/notes.md"
else
  notes "$FILE" "$RELEASE" "$SHA256" "$HEAD_SHA" >"$DIST/notes.md"
fi

DRAFT=(--draft)
[[ "${PUBLISH:-0}" == 1 ]] && DRAFT=()
gh release create "$TAG" "$DIST/$FILE" "$DIST/$FILE.sig" "$DIST/$FILE.sha256" \
  --repo "$GH_REPO" --target "$HEAD_SHA" --title "$NAME $RELEASE" \
  --notes-file "$DIST/notes.md" "${DRAFT[@]}"

if (( ${#DRAFT[@]} )); then
  echo "Created $TAG on $GH_REPO as a draft. Publish it with:"
  echo "  gh release edit $TAG --repo $GH_REPO --draft=false"
else
  echo "Published $TAG on $GH_REPO."
fi
