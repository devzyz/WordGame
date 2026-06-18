#!/bin/sh
set -eu

if [ "$#" -lt 1 ]; then
    echo "Usage: $0 <dockerhub-user>/wordgame-server [version]" >&2
    echo "Example: $0 yourname/wordgame-server v0.1.0" >&2
    exit 1
fi

REPOSITORY="$1"
VERSION="${2:-v0.1.0}"
LOCAL_IMAGE="${LOCAL_IMAGE:-wordgame-server:local}"

docker tag "$LOCAL_IMAGE" "$REPOSITORY:$VERSION"
docker tag "$LOCAL_IMAGE" "$REPOSITORY:latest"
docker push "$REPOSITORY:$VERSION"
docker push "$REPOSITORY:latest"

echo "Pushed $REPOSITORY:$VERSION and $REPOSITORY:latest"
