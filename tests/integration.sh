#!/usr/bin/env bash
set -euo pipefail
base=http://127.0.0.1:8080/api/v1
curl -fsS --retry 30 --retry-all-errors --retry-delay 2 "$base/health"
test "$(curl -s -o /dev/null -w '%{http_code}' "$base/devices")" = 401
code="$(curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" "$base/pairing-codes" | jq -er .code)"
payload="$(jq -nc --arg code "$code" '{code:$code,name:"CI console"}')"
device="$(curl -fsS -X POST -H 'Content-Type: application/json' -d "$payload" "$base/devices/pair")"
id="$(jq -er .id <<< "$device")"
token="$(jq -er .token <<< "$device")"
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H 'Content-Type: application/json' -d "$payload" "$base/devices/pair")" = 403
curl -fsS -H "Authorization: Bearer $token" "$base/catalog"
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $token" "$base/devices")" = 401
curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" "$base/devices/$id/revoke"
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $token" "$base/catalog")" = 401
