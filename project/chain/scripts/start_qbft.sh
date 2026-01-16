#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
CHAIN_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
DATA_DIR="${CHAIN_DIR}/qbft"
CONFIG_DIR="${DATA_DIR}/config"
NODES_DIR="${DATA_DIR}/nodes"

mkdir -p "${DATA_DIR}"

VOLUME_ARG="${DATA_DIR}:/data"
USE_MSYS_NO_PATHCONV=0
if [[ "${OSTYPE:-}" == msys* || "${OSTYPE:-}" == cygwin* ]]; then
  DATA_DIR_WIN="$(cd "${DATA_DIR}" && pwd -W)"
  VOLUME_ARG="${DATA_DIR_WIN}:/data"
  USE_MSYS_NO_PATHCONV=1
fi

run_docker() {
  if [ "${USE_MSYS_NO_PATHCONV}" -eq 1 ]; then
    MSYS_NO_PATHCONV=1 docker run --rm "$@"
  else
    docker run --rm "$@"
  fi
}

if [ ! -f "${CONFIG_DIR}/genesis.json" ]; then
  mkdir -p "${CONFIG_DIR}"
  cp "${SCRIPT_DIR}/qbft-config.json" "${DATA_DIR}/qbft-config.json"
  run_docker -v "${VOLUME_ARG}" hyperledger/besu:23.10.1 \
    operator generate-blockchain-config \
    --config-file=/data/qbft-config.json \
    --to=/data/config \
    --private-key-file-name=key
fi

mkdir -p "${NODES_DIR}"

KEY_BASE_DIR=""
KEY_SUBDIR=""
if [ -d "${CONFIG_DIR}/keys" ]; then
  KEY_BASE_DIR="${CONFIG_DIR}/keys"
  KEY_SUBDIR="keys"
elif [ -d "${CONFIG_DIR}/nodes" ]; then
  KEY_BASE_DIR="${CONFIG_DIR}/nodes"
  KEY_SUBDIR="nodes"
fi

if [ -z "${KEY_BASE_DIR}" ]; then
  echo "No key directories found under ${CONFIG_DIR}"
  exit 1
fi

mapfile -t KEY_DIRS < <(ls -1d "${KEY_BASE_DIR}/"* | sort)
if [ "${#KEY_DIRS[@]}" -lt 4 ]; then
  echo "Expected at least 4 keys under ${KEY_BASE_DIR}"
  exit 1
fi

ENODES=()
IP_BASE="172.25.0."
for i in 0 1 2 3; do
  KEY_DIR="${KEY_DIRS[$i]}"
  NODE_DIR="${NODES_DIR}/node${i}"
  mkdir -p "${NODE_DIR}"
  cp "${CONFIG_DIR}/genesis.json" "${NODE_DIR}/genesis.json"
  cp "${KEY_DIR}/key" "${NODE_DIR}/key"
  if [ -f "${KEY_DIR}/key.pub" ]; then
    cp "${KEY_DIR}/key.pub" "${NODE_DIR}/key.pub"
  fi

  PUB_KEY=""
  if [ -f "${KEY_DIR}/key.pub" ]; then
    PUB_KEY="$(sed -e 's/^0x//' "${KEY_DIR}/key.pub")"
  else
    PUB_KEY="$(run_docker -v "${VOLUME_ARG}" hyperledger/besu:23.10.1 \
      public-key export --node-private-key-file=/data/config/${KEY_SUBDIR}/$(basename "${KEY_DIR}")/key | \
      sed -n 's/.*0x//p')"
  fi
  IP_ADDR="${IP_BASE}$((i + 2))"
  ENODES+=("enode://${PUB_KEY}@${IP_ADDR}:$((30303 + i))")
done

STATIC_NODES_PATH="${DATA_DIR}/static-nodes.json"
{
  printf "[\n"
  for i in "${!ENODES[@]}"; do
    sep=","
    if [ "$i" -eq "$((${#ENODES[@]} - 1))" ]; then
      sep=""
    fi
    printf "  \"%s\"%s\n" "${ENODES[$i]}" "${sep}"
  done
  printf "]\n"
} > "${STATIC_NODES_PATH}"

for i in 0 1 2 3; do
  cp "${STATIC_NODES_PATH}" "${NODES_DIR}/node${i}/static-nodes.json"
done

(cd "${SCRIPT_DIR}" && docker compose up -d)
echo "QBFT network started. RPC: http://127.0.0.1:8545"
