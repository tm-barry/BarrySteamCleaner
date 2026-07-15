#!/usr/bin/env bash
set -euo pipefail

IMAGE_NAME="barrysteamcleaner-builder"
PROJECT_NAME="barrysteamcleaner"

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo "Building Docker image: $IMAGE_NAME"
docker build -t "$IMAGE_NAME" "$PROJECT_ROOT"

echo "Building AppImage..."
docker run --rm -it \
    -u "$(id -u):$(id -g)" \
    -v "$PROJECT_ROOT:/home/user/project" \
    "$IMAGE_NAME" \
    bash -c "
        cd /home/user/project &&
        qt-cmake . \
            -G Ninja \
            -B build/AppImage-Release \
            -DCMAKE_BUILD_TYPE=Release &&
        cmake --build build/AppImage-Release &&
        ./build_appimage.sh /home/user/project
    "

echo
echo "===================================="
echo "AppImage build complete"
echo "Output:"
echo "  $PROJECT_ROOT/build/AppImage-Release"
echo "===================================="