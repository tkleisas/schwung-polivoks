#!/usr/bin/env bash
# Install the module on a Move over SSH, using atomic renames for dsp.so.
#   ./scripts/deploy.sh [host]
set -euo pipefail
HOST="${1:-movedevice}"
SRC="$(cd "$(dirname "$0")/.." && pwd)"
DEST="/data/UserData/schwung/modules/sound_generators/polivoks-1982"

[ -f "$SRC/dist/polivoks-1982/dsp.so" ] || {
    echo "no dist/polivoks-1982/dsp.so — run ./scripts/build.sh first" >&2
    exit 1
}

ssh "$HOST" "mkdir -p '$DEST'"
scp -q "$SRC/dist/polivoks-1982/dsp.so" "$HOST:$DEST/dsp.so.new"
scp -q "$SRC/dist/polivoks-1982/module.json" "$HOST:$DEST/module.json.new"
scp -q "$SRC/dist/polivoks-1982/README.md" "$HOST:$DEST/README.md.new"
scp -q "$SRC/dist/polivoks-1982/LICENSE" "$HOST:$DEST/LICENSE.new"
scp -q "$SRC/dist/polivoks-1982/LICENSES/SCHWUNG-MIT.txt" "$HOST:$DEST/SCHWUNG-MIT.txt.new"
ssh "$HOST" "cd '$DEST' && \
    mv -f dsp.so.new dsp.so && \
    mv -f module.json.new module.json && \
    mv -f README.md.new README.md && \
    mv -f LICENSE.new LICENSE && \
    mv -f SCHWUNG-MIT.txt.new SCHWUNG-MIT.txt && \
    chmod 755 dsp.so && ls -l dsp.so module.json"
echo "deployed to $HOST:$DEST"
echo "Reload the slot (or restart the Shadow UI) to pick up the new code."
