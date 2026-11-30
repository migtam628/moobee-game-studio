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

# Import an inert synthetic header only, never a real commercial package.
mkdir -p library
fixture="$(mktemp library/fixture-XXXXXX.pkg)"
trap 'rm -f "$fixture"' EXIT
printf '\177CNT' > "$fixture"
truncate -s 128 "$fixture"
chmod 644 "$fixture"
hash="$(sha256sum "$fixture" | cut -d' ' -f1)"
docker compose --profile inspect run --rm --entrypoint 'node' inspector --experimental-strip-types services/pkg-inspector/ingest.ts --authorized "$(basename "$fixture")" "CI synthetic fixture" "Generated inert bytes"
pkg="$(curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$(jq -nc --arg hash "$hash" '{sha256:$hash}')" "$base/packages/import" | jq -er .id)"
url="$base/packages/$pkg/download"
test "$(curl -s -o /dev/null -w '%{http_code}' "$url")" = 401
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Range: bytes=128-' "$url")" = 416
test "$(curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Range: bytes=0-3' "$url" | xxd -p)" = 7f434e54
test "$(curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$url" | sha256sum | cut -d' ' -f1)" = "$hash"

# Admin telemetry is private; response counters are not install/job counts.
test "$(curl -s -o /dev/null -w '%{http_code}' "$base/storage")" = 401
test "$(curl -s -o /dev/null -w '%{http_code}' "$base/transfers/status")" = 401
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$base/storage" | jq -e '(.totalBytes|tonumber)>0 and (.packageCount|tonumber)>=1'
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$base/transfers/status" | jq -e '.active==0 and .completedResponses>=2'

test "$(curl -s -o /dev/null -w '%{http_code}' "$base/catalog/native")" = 401
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$base/catalog/native" | grep -F "CI synthetic fixture"

test "$(curl -s -o /dev/null -w '%{http_code}' "$base/packages/$pkg/artwork")" = 401
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $ADMIN_TOKEN" "$base/packages/$pkg/artwork")" = 404

test "$(curl -s -o /dev/null -w '%{http_code}' "$base/transfers/history")" = 401
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$base/transfers/history" | jq -e '[.responses[]|select(.status=="completed")]|length>=2'

# Native chunk endpoint: same trusted package hash and bounded offset.
nt="$base/native-transfer/$pkg"
test "$(curl -s -o /dev/null -w '%{http_code}' "$nt/manifest")" = 401
test "$(curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$nt/manifest" | sed -n '3p')" = "$hash"
test "$(curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$nt/chunk/0/$hash" | sha256sum | cut -d' ' -f1)" = "$hash"
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $ADMIN_TOKEN" "$nt/chunk/128/$hash")" = 409
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $ADMIN_TOKEN" "$nt/chunk/0/$(printf '%064d' 0)")" = 409

# Manual installation records never invoke the console or an installer.
inst="$base/installation-requests"
test "$(curl -s -o /dev/null -w '%{http_code}' "$inst")" = 401
bad="$(jq -nc --arg p "$pkg" --arg d "$id" '{packageId:$p,deviceId:$d}')"
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$bad" "$inst")" = 404
code2="$(curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" "$base/pairing-codes" | jq -er .code)"
dev2="$(curl -fsS -X POST -H 'Content-Type: application/json' -d "$(jq -nc --arg code "$code2" '{code:$code,name:"CI manual fixture"}')" "$base/devices/pair" | jq -er .id)"
request="$(curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$(jq -nc --arg p "$pkg" --arg d "$dev2" '{packageId:$p,deviceId:$d}')" "$inst" | jq -er .id)"
curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" "$inst/$request/cancel"
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$inst" | jq -e --arg id "$request" '.mode=="manual-only" and any(.requests[]; .id==$id and .status=="cancelled")'

# Exercise the desktop CLI against the private fixture through the API container.
code3="$(curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" "$base/pairing-codes" | jq -er .code)"
desktop_token="$(curl -fsS -X POST -H 'Content-Type: application/json' -d "$(jq -nc --arg code "$code3" '{code:$code,name:"CI desktop fixture"}')" "$base/devices/pair" | jq -er .token)"
docker compose exec -T -e MOOBEE_ORIGIN=http://127.0.0.1:3000 -e MOOBEE_TOKEN="$desktop_token" -e MOOBEE_QUEUE=/tmp/moobee-ci-desktop api node --experimental-strip-types apps/desktop/cli.ts add "$pkg"
docker compose exec -T -e MOOBEE_ORIGIN=http://127.0.0.1:3000 -e MOOBEE_TOKEN="$desktop_token" -e MOOBEE_QUEUE=/tmp/moobee-ci-desktop api node --experimental-strip-types apps/desktop/cli.ts run | jq -e 'length==1 and .[0].status=="done"'

# Native progress is per active device, with admin-only pause/resume.
progress="$base/native-progress"
test "$(curl -s -o /dev/null -w '%{http_code}' "$progress")" = 401
curl -fsS -H "Authorization: Bearer $desktop_token" "$nt/manifest" >/dev/null
curl -fsS -H "Authorization: Bearer $desktop_token" "$nt/chunk/0/$hash" >/dev/null
progress_json="$(curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$progress")"
progress_device="$(jq -er --arg pkg "$pkg" '.transfers[]|select(.package_id==$pkg)|.device_id' <<< "$progress_json")"
jq -e '.transfers[0].last_chunk_end=="128" and .transfers[0].served_bytes=="128"' <<< "$progress_json"
pause_payload="$(jq -nc --arg d "$progress_device" --arg p "$pkg" '{deviceId:$d,packageId:$p,paused:true}')"
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d "$pause_payload" "$progress")" = 401
curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$pause_payload" "$progress"
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $desktop_token" "$nt/chunk/0/$hash")" = 423
# Previously durable bytes may be reconciled while paused, but new chunks remain denied.
curl -fsS -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d "$(jq -nc --arg h "$hash" '{sha256:$h,bytes:128,verified:true}')" "$nt/ack"
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$progress" | jq -e 'any(.transfers[];.paused==true and .acknowledged_bytes=="128")'
curl -fsS -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$(jq '.paused=false' <<< "$pause_payload")" "$progress"
curl -fsS -H "Authorization: Bearer $desktop_token" "$nt/chunk/0/$hash" | sha256sum | grep -F "$hash"

ack="$nt/ack"
ack_json="$(jq -nc --arg h "$hash" '{sha256:$h,bytes:128,verified:true}')"
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H 'Content-Type: application/json' -d "$ack_json" "$ack")" = 401
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H "Authorization: Bearer $ADMIN_TOKEN" -H 'Content-Type: application/json' -d "$ack_json" "$ack")" = 403
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d "$(jq '.bytes=129' <<< "$ack_json")" "$ack")" = 400
curl -fsS -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d "$ack_json" "$ack"
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$progress" | jq -e 'any(.transfers[];.acknowledged_bytes=="128" and .client_verified==true)'

test "$(curl -s -o /dev/null -w '%{http_code}' "$base/catalog/native/v2")" = 401
curl -fsS -H "Authorization: Bearer $desktop_token" "$base/catalog/native/v2" | grep -F "CI synthetic fixture"

# Versioned remote pause/resume commands are persistent and device scoped.
ctl="$nt/control"
test "$(curl -s -o /dev/null -w '%{http_code}' "$ctl")" = 401
test "$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: Bearer $ADMIN_TOKEN" "$ctl")" = 403
revision="$(curl -fsS -H "Authorization: Bearer $desktop_token" "$ctl" | sed -n '2p')"
test "$revision" = 2
test "$(curl -s -o /dev/null -w '%{http_code}' -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d '{"revision":1}' "$ctl")" = 409
curl -fsS -X POST -H "Authorization: Bearer $desktop_token" -H 'Content-Type: application/json' -d '{"revision":2}' "$ctl"
curl -fsS -H "Authorization: Bearer $ADMIN_TOKEN" "$progress" | jq -e 'any(.transfers[];.command_revision=="2" and .command_seen=="2")'

test "$(curl -s -o /dev/null -w '%{http_code}' "$base/catalog/native/v3")" = 401
curl -fsS -H "Authorization: Bearer $desktop_token" "$base/catalog/native/v3" | grep -F "MOOBEE3"

# Backward compatible v4 adds two bounded, descriptive SFO metadata fields.
test "$(curl -s -o /dev/null -w '%{http_code}' "$base/catalog/native/v4")" = 401
curl -fsS -H "Authorization: Bearer $desktop_token" "$base/catalog/native/v4" | awk -F "\t" 'NR==1 {if ($0!="MOOBEE4") exit 1;next} {if(NF!=7) exit 1;n++} END {if(n<1) exit 1}'
