DSEL v0.9 integration files

Copy api and frontend folders into the root of the existing DSELG repository.

Compile from repository root:
gcc -Wall -Wextra -fanalyzer -g -Isrc\detector -Isrc\hash -Isrc\stack -Isrc\queue -Isrc\suffixtree -Isrc\rules -Isrc\context -Isrc\context\mapping api\dsel_api.c src\detector\detector.c src\hash\hash_table.c src\stack\stack.c src\queue\queue.c src\suffixtree\suffix_tree.c src\rules\rules.c src\rules\scoring.c src\context\context.c src\context\mapping\mapping.c src\context\mapping\quote_check.c src\context\mapping\obfuscation.c src\context\mapping\obfuscated_quote_check.c src\context\mapping\repeated_normalization.c src\context\mapping\repeated_quote_check.c -o build\dsel_api.exe

Start:
node api\server.js

Open http://localhost:3000

Endpoints:
GET /api/health
POST /api/scan
Body: {"prompt":"text to inspect"}

No npm dependencies required. The Node server invokes the C detector executable per scan, captures its report and returns JSON. This is a local development integration; do not expose it publicly without authentication and deployment hardening.
