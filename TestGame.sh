#!/bin/bash
set -e
trap "kill 0" EXIT

NO_SOUND=0
if [[ "$1" == "-ns" ]]; then
    NO_SOUND=1
    shift
fi

N_CLIENTS="${1:-4}"
PORT="${PORT:-12345}"

# Public IP users will connect to (for printing/logging/client args)
PUBLIC_IP="${PUBLIC_IP:-152.67.70.16}"

# What the server actually binds to on the VM
BIND_ADDRESS="${BIND_ADDRESS:-0.0.0.0}"

echo "N_CLIENTS=$N_CLIENTS"
echo "Server will BIND on ${BIND_ADDRESS}:${PORT}"
echo "Server should be reachable (externally) at ${PUBLIC_IP}:${PORT}"

mkdir -p build
cd build
cmake ..
make -j8

echo "Starting server..."
./server --bind "$BIND_ADDRESS" --port "$PORT" &
SERVER_PID=$!

echo "Starting $N_CLIENTS clients..."
for ((i=1; i<=N_CLIENTS; i++)); do
    # If your clients need to connect to a host, pass PUBLIC_IP here:
    # ./client --host "$PUBLIC_IP" --port "$PORT" ...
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
