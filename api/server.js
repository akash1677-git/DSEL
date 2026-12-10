
const http = require("node:http");
const path = require("node:path");
const fs = require("node:fs");
const { spawn } = require("node:child_process");

const ROOT = path.resolve(__dirname, "..");
const FRONTEND = path.join(ROOT, "frontend");
const ENGINE = path.join(ROOT, "build", "dsel_api.exe");
const PORT = Number(process.env.PORT || 3000);
const VERSION = "0.10.0";

function send(res, status, data, type = "application/json; charset=utf-8") {
  res.writeHead(status, {
    "Content-Type": type,
    "X-Content-Type-Options": "nosniff",
    "Cache-Control": "no-store"
  });

  res.end(
    type.startsWith("application/json")
      ? JSON.stringify(data)
      : data
  );
}

function runEngine(prompt) {
  return new Promise((resolve, reject) => {
    const child = spawn(ENGINE, [prompt], {
      cwd: ROOT,
      windowsHide: true
    });

    let out = "";
    let err = "";
    let outputTooLarge = false;

    child.stdout.setEncoding("utf8");
    child.stderr.setEncoding("utf8");

    child.stdout.on("data", chunk => {
      out += chunk;

      if (out.length > 200000) {
        outputTooLarge = true;
        child.kill();
      }
    });

    child.stderr.on("data", chunk => {
      err += chunk;
    });

    child.on("error", reject);

    child.on("close", code => {
      if (outputTooLarge) {
        return reject(new Error("Engine output exceeded the size limit."));
      }

      if (code !== 0) {
        return reject(
          new Error(err.trim() || `Engine exited with code ${code}`)
        );
      }

      const signatureCountMatch = out.match(
        /^\s*SIGNATURE COUNT:\s*(\d+)\s*$/m
      );

      if (!signatureCountMatch) {
        return reject(
          new Error("Could not parse signature count from engine.")
        );
      }

      const signatureCount = Number(signatureCountMatch[1]);

      if (!Number.isSafeInteger(signatureCount) || signatureCount < 0) {
        return reject(new Error("Engine returned an invalid signature count."));
      }

      const decision = out.match(
        /FINAL DECISION:\s*(ALLOW|FLAG|BLOCK)/i
      )?.[1]?.toUpperCase();

      const riskScore = Number(
        out.match(/TOTAL RISK SCORE:\s*(\d+)/i)?.[1] ?? 0
      );

      const blockingThreshold = Number(
        out.match(/BLOCKING THRESHOLD:\s*(\d+)/i)?.[1] ?? 60
      );

      const mlProbabilityMatch = out.match(
        /ATTACK probability:\s*([0-9]*\.?[0-9]+)/i
      );

      const mlThresholdMatch = out.match(
        /ML threshold:\s*([0-9]*\.?[0-9]+)/i
      );

      const mlContributionMatch = out.match(
        /ML contribution:\s*(\d+)/i
      );

      const mlResultMatch = out.match(
        /ML result:\s*(ATTACK INDICATOR|NO ATTACK INDICATOR)/i
      );

      const categories = [
        ...new Set(
          [...out.matchAll(/^[ \t]*Category:[ \t]*(.+)$/gm)]
            .map(match => match[1].trim())
        )
      ];

      const matchedPatterns = [];
      let readingSignatures = false;

      for (const line of out.split(/\r?\n/)) {
        if (/^[ \t]*Matched Signatures:[ \t]*$/.test(line)) {
          readingSignatures = true;
          continue;
        }

        if (
          /^[ \t]*Category:/.test(line) ||
          /^[ \t]*CREDENTIAL ANALYSIS/.test(line)
        ) {
          readingSignatures = false;
          continue;
        }

        if (readingSignatures) {
          const match = line.match(/^[ \t]*-[ \t]+(.+?)[ \t]*$/);

          if (match) {
            matchedPatterns.push(match[1].trim());
          }
        }
      }

      const credentialDetected =
        /Credential pattern detected\./i.test(out);

      if (!decision) {
        return reject(new Error("Could not parse detector result."));
      }

      resolve({
        decision,
        riskScore,
        blockingThreshold,
        categories,
        matchedPatterns: [...new Set(matchedPatterns)],
        credentialDetected,
        signatureCount,

        mlAttackProbability: mlProbabilityMatch
          ? Number(mlProbabilityMatch[1])
          : null,

        mlThreshold: mlThresholdMatch
          ? Number(mlThresholdMatch[1])
          : null,

        mlContribution: mlContributionMatch
          ? Number(mlContributionMatch[1])
          : null,

        mlResult: mlResultMatch
          ? mlResultMatch[1].toUpperCase()
          : null,

        engineReport: out
      });
    });
  });
}

const server = http.createServer((req, res) => {
  const url = new URL(
    req.url,
    `http://${req.headers.host || "localhost"}`
  );

  if (req.method === "GET" && url.pathname === "/api/health") {
    return send(res, 200, {
      status: "ok",
      service: "DSEL API",
      version: VERSION
    });
  }

  if (req.method === "POST" && url.pathname === "/api/scan") {
    let body = "";

    req.on("data", chunk => {
      body += chunk;

      if (body.length > 16384) {
        req.destroy();
      }
    });

    req.on("end", async () => {
      try {
        const parsed = JSON.parse(body || "{}");

        if (
          typeof parsed.prompt !== "string" ||
          !parsed.prompt.trim()
        ) {
          return send(res, 400, {
            error: "A non-empty string field named prompt is required."
          });
        }

        if (parsed.prompt.length > 4000) {
          return send(res, 413, {
            error: "Prompt exceeds 4000 characters."
          });
        }

        const result = await runEngine(parsed.prompt);

        return send(res, 200, {
          prompt: parsed.prompt,
          ...result
        });

      } catch (error) {
        if (error instanceof SyntaxError) {
          return send(res, 400, {
            error: "Invalid JSON request body."
          });
        }

        return send(res, 500, {
          error: "DSEL scan failed.",
          details: error.message
        });
      }
    });

    return;
  }

  if (req.method === "GET") {
    let name;

    try {
      name = url.pathname === "/"
        ? "index.html"
        : decodeURIComponent(url.pathname.slice(1));
    } catch {
      return send(res, 400, "Invalid URL", "text/plain");
    }

    const file = path.resolve(FRONTEND, name);

    if (!file.startsWith(FRONTEND + path.sep)) {
      return send(res, 403, "Forbidden", "text/plain");
    }

    fs.readFile(file, (error, data) => {
      if (error) {
        return send(res, 404, "Not found", "text/plain");
      }

      const ext = path.extname(file);

      const contentType = {
        ".html": "text/html; charset=utf-8",
        ".css": "text/css; charset=utf-8",
        ".js": "text/javascript; charset=utf-8"
      }[ext] || "application/octet-stream";

      send(res, 200, data, contentType);
    });

    return;
  }

  send(res, 404, { error: "Not found" });
});

server.listen(PORT, () => {
  console.log(`DSEL v${VERSION} running at http://localhost:${PORT}`);
});
