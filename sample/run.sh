#!/bin/bash

cmake -B build -S "../thirdparty/ovphysx/samples/c_samples/hello_world_c" \
    -DCMAKE_PREFIX_PATH="$(realpath ../thirdparty/ovphysx)"
cmake --build build --config Release

export PHYSX_USD_SCHEMAS_ROOT="$HOME/projects/minigine/dependencies/physx-schemas"

echo "Set $PHYSX_USD_SCHEMAS_ROOT in env"

test -f "$PHYSX_USD_SCHEMAS_ROOT/physx_usd_schemas/PhysxSchema/resources/plugInfo.json" \
    && echo "PhysX provider OK"

./build/hello_world_c
