#!/bin/bash
set -e
trap "kill 0" EXIT

# Usage: ./run.sh [-ns] [N_CLIENTS]
NO_SOUND=0
if [[ "$1" == "-ns" ]]; then
    NO_SOUND=1
    shift
fi

N_CLIENTS="${1:-4}" # default: 4 clients

echo N_CLIENTS="$N_CLIENTS"

mkdir -p build
cd build

cmake ..
make -j8

echo "Starting server..."
./server &
SERVER_PID=$!

echo "Starting $N_CLIENTS clients..."
for ((i=1; i<=N_CLIENTS; i++)); do
    if (( NO_SOUND == 1 )); then
        ./client -ns &
    else
        if (( i == 1 )); then
            ./client &
        else
            ./client -ns &
        fi
    fi
done

wait "$SERVER_PID"
