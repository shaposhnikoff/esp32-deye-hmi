#!/usr/bin/env bash
# Run idf.py inside the pinned ESP-IDF container.
# Usage: scripts/idf.sh build | scripts/idf.sh -p /dev/ttyUSB0 flash (Linux hosts)
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
if [[ -z "${IDF_IMAGE:-}" ]]; then
    IDF_IMAGE="deye-hmi-idf:5.5.1"
    docker build -t "${IDF_IMAGE}" "${ROOT}"
fi
extra_env=(-e HOME=/tmp -e IDF_COMPONENT_CACHE_PATH=/project/.idf-cache)
if [[ -n "${SDKCONFIG_DEFAULTS:-}" ]]; then
    extra_env+=(-e "SDKCONFIG_DEFAULTS=${SDKCONFIG_DEFAULTS}")
fi
exec docker run --rm -t \
    -v "${ROOT}:/project" -w /project \
    "${extra_env[@]}" \
    -u "$(id -u):$(id -g)" \
    "${IDF_IMAGE}" idf.py "$@"
