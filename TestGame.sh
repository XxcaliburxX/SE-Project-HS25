#!/bin/bash
set -e
trap "kill 0" EXIT

N_CLIENTS="${1:-4}"   # default: 4 clients

mkdir -p build
cd build

cmake ..
make -j8

echo "Starting server..."
./server &            # background server
SERVER_PID=$!

echo "Starting $N_CLIENTS clients..."
for ((i=1; i<=N_CLIENTS; i++)); do
    if (( i == 1 )); then
        ./client &
    else
        ./client -ns &
    fi
done


wait "$SERVER_PID"