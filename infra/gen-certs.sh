#!/usr/bin/env bash
# Génère une CA et un certificat serveur auto-signés pour Mosquitto.
# Usage : ./gen-certs.sh [IP_ou_nom_du_broker]
set -euo pipefail
cd "$(dirname "$0")/mosquitto/certs"

HOST="${1:-$(hostname -I 2>/dev/null | awk '{print $1}')}"
HOST="${HOST:-localhost}"
if [[ "$HOST" =~ ^[0-9.]+$ ]]; then SAN="IP:$HOST"; else SAN="DNS:$HOST"; fi

openssl req -x509 -newkey rsa:2048 -nodes -days 365 \
  -keyout ca.key -out ca.crt -subj "/CN=SAE52 CA"

openssl req -newkey rsa:2048 -nodes \
  -keyout server.key -out server.csr -subj "/CN=$HOST"

printf "subjectAltName=%s\n" "$SAN" > san.ext
openssl x509 -req -in server.csr -CA ca.crt -CAkey ca.key -CAcreateserial \
  -out server.crt -days 365 -extfile san.ext

rm -f server.csr san.ext
chmod 644 server.key   # lisible par l'utilisateur mosquitto du conteneur
echo "Certificats créés pour $HOST ($SAN). Copier ca.crt dans firmware/tag/main/."
