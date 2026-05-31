#!/usr/bin/env bash
set -euo pipefail

BASE_URL="${BASE_URL:-http://127.0.0.1:8080}"
API_KEY="${API_KEY:-replace-with-at-least-16-chars}"

echo "Health check..."
curl -fsS "${BASE_URL}/api/health" >/dev/null

echo "Create URL..."
CREATE_RESPONSE="$(curl -fsS -X POST "${BASE_URL}/api/urls" \
  -H "Authorization: Bearer ${API_KEY}" \
  -H "Content-Type: application/json" \
  -d '{"url":"https://example.com/docs"}')"
echo "${CREATE_RESPONSE}"

SHORT_CODE="$(echo "${CREATE_RESPONSE}" | sed -n 's/.*"short_code":"\([^"]*\)".*/\1/p')"
if [[ -z "${SHORT_CODE}" ]]; then
  echo "Failed to extract short_code"
  exit 1
fi

echo "Fetch URL details..."
curl -fsS "${BASE_URL}/api/urls/${SHORT_CODE}" \
  -H "Authorization: Bearer ${API_KEY}" >/dev/null

echo "Redirect check..."
REDIRECT_LOCATION="$(curl -sI "${BASE_URL}/${SHORT_CODE}" | sed -n 's/^Location: //p' | tr -d '\r')"
if [[ "${REDIRECT_LOCATION}" != "https://example.com/docs" ]]; then
  echo "Unexpected redirect location: ${REDIRECT_LOCATION}"
  exit 1
fi

echo "Delete URL..."
curl -fsS -X DELETE "${BASE_URL}/api/urls/${SHORT_CODE}" \
  -H "Authorization: Bearer ${API_KEY}" >/dev/null

echo "Smoke test passed."
