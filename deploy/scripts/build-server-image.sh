#!/bin/sh
set -eu

IMAGE_NAME="${1:-wordgame-server:local}"

SCRIPT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)"
ROOT_DIR="$(CDPATH= cd -- "$SCRIPT_DIR/../.." && pwd)"

docker build \
    -t "$IMAGE_NAME" \
    -f "$ROOT_DIR/Server/Dockerfile" \
    "$ROOT_DIR/Server"

echo "Built server image: $IMAGE_NAME"
