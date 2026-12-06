#!/usr/bin/env python3
"""Test report of a CI run, posted on the pull request (.github/workflows/ci.yml).

Reads what the earlier steps left in build/ci/ and writes one markdown report:
the unit tests (checks run, failed checks), the firmware build (flash size
against the CH552's 14 KB of code space) and a link to the run with its
firmware download.

    tools/ci_report.py            report to stdout (local dry run)
    tools/ci_report.py --post     also write the job summary and, on a pull
                                  request, create or update the report comment

Inputs, in build/ci/:
    tests.log, tests.exit         output and exit code of tests/run.sh
    build.log, build.exit         output and exit code of `make all`

Environment (set by GitHub Actions): GITHUB_TOKEN, GITHUB_REPOSITORY,
GITHUB_SERVER_URL, GITHUB_RUN_ID, GITHUB_SHA, PR_NUMBER, HEAD_SHA,
GITHUB_STEP_SUMMARY. Without GITHUB_TOKEN or PR_NUMBER nothing is posted.

The comment carries a hidden marker: the next run edits it instead of adding
a new one, so a pull request keeps one report, always the latest.
"""

from __future__ import annotations   # int | None on Python 3.9 (macOS system python3)

import json
import os
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path

MARKER = "<!-- mythic-keys-ci-report -->"
CODE_SIZE = 0x3800          # Makefile: CODE_SIZE, the space left by the bootloader
CI_DIR = Path("build/ci")
BIN = Path("build/3keys_1knob.bin")
CHECK_BIN = Path("build/check.bin")   # the hardware check firmware (docs/hardware-check.md)


def read(name: str) -> str:
    path = CI_DIR / name
    return path.read_text(errors="replace") if path.exists() else ""


def exit_code(name: str) -> int | None:
    text = read(name).strip()
    return int(text) if text.lstrip("-").isdigit() else None


def tests_section() -> tuple[bool, str, str]:
    log, code = read("tests.log"), exit_code("tests.exit")
    # tests/run.sh runs several programs: "== test_x" then "N checks, M failed" for each
    suites = re.findall(r"== (\S+)\n(?:.*\n)*?(\d+) checks, (\d+) failed", log)
    totals = re.findall(r"(\d+) checks, (\d+) failed", log)
    expected = len(re.findall(r"^== ", log, re.M)) or 1
    fails = [line[5:] for line in log.splitlines() if line.startswith("FAIL ")]
    if code is None:
        return False, "⚪ not run", ""
    if len(totals) < expected:              # one did not compile, or crashed
        tail = "\n".join(log.strip().splitlines()[-20:])
        return False, "❌ did not run to the end", f"<details><summary>Unit tests output</summary>\n\n```\n{tail}\n```\n</details>\n"
    checks = sum(int(c) for c, _ in totals)
    failed = sum(int(f) for _, f in totals)
    ok = code == 0 and failed == 0
    cell = f"✅ {checks} checks passed" if ok else f"❌ {failed} of {checks} checks failed"
    if suites:
        cell += " (" + ", ".join(f"{name} {c}" for name, c, _ in suites) + ")"
    detail = ""
    if fails:
        shown = "\n".join(f"- `{f}`" for f in fails[:30])
        more = f"\n- … and {len(fails) - 30} more" if len(fails) > 30 else ""
        detail = f"**Failed checks**\n\n{shown}{more}\n"
    return ok, cell, detail


def build_section(binary: Path = BIN) -> tuple[bool, str, str]:
    log, code = read("build.log"), exit_code("build.exit")
    if code is None:
        return False, "⚪ not run", ""
    if code != 0 or not binary.exists():
        errors = [l for l in log.splitlines() if "error" in l.lower()][-20:]
        tail = "\n".join(errors or log.strip().splitlines()[-20:])
        return False, "❌ build failed", f"<details><summary>Build errors</summary>\n\n```\n{tail}\n```\n</details>\n"
    size = binary.stat().st_size
    pct = 100 * size / CODE_SIZE
    ok = size <= CODE_SIZE
    # warnings 356 / 357 ("should be const") are upstream's, on every descriptor (356 in
    # SDCC 4.2, 357 in 4.4+): not counted. One log for both firmwares: counted once.
    warnings = 0 if binary != BIN else len(
        [l for l in log.splitlines() if re.search(r"warning (?!35[67])\d+", l)])
    cell = f"{'✅' if ok else '❌'} {size:,} bytes, {pct:.0f} % of {CODE_SIZE // 1024} KB"
    note = f" · {warnings} compiler warnings" if warnings else ""
    return ok, cell + note, ""


def report() -> tuple[bool, str]:
    t_ok, t_cell, t_detail = tests_section()
    b_ok, b_cell, b_detail = build_section()
    c_ok, c_cell, _ = build_section(CHECK_BIN)
    ok = t_ok and b_ok and c_ok
    server = os.environ.get("GITHUB_SERVER_URL", "https://github.com")
    repo = os.environ.get("GITHUB_REPOSITORY", "")
    run_id = os.environ.get("GITHUB_RUN_ID", "")
    sha = (os.environ.get("HEAD_SHA") or os.environ.get("GITHUB_SHA") or "local")[:7]
    run = f"{server}/{repo}/actions/runs/{run_id}" if repo and run_id else ""
    headline = "✅ **All green**" if ok else "❌ **Something to fix**"
    lines = [
        MARKER,
        f"### Mythic Keys CI — `{sha}`",
        "",
        headline,
        "",
        "| Check | Result |",
        "|---|---|",
        f"| Unit tests (`tests/run.sh`, on the computer) | {t_cell} |",
        f"| Firmware build (SDCC, CH552) | {b_cell} |",
        f"| Hardware check firmware (`build/check.bin`) | {c_cell} |",
        "",
    ]
    lines += [d for d in (t_detail, b_detail) if d]
    if run:
        lines.append(f"[Run]({run}) · the built firmwares (`.bin`, `.hex`, `check.bin`) are in the run's artifacts. "
                     "Not covered: the USB code and the main loop, which need a pad.")
    return ok, "\n".join(lines) + "\n"


def github(path: str, method: str = "GET", body: dict | None = None):
    req = urllib.request.Request(
        f"https://api.github.com{path}", method=method,
        data=json.dumps(body).encode() if body is not None else None,
        headers={"Authorization": f"Bearer {os.environ['GITHUB_TOKEN']}",
                 "Accept": "application/vnd.github+json",
                 "X-GitHub-Api-Version": "2022-11-28"})
    with urllib.request.urlopen(req, timeout=30) as resp:
        return json.loads(resp.read() or "null")


def post_comment(body: str) -> None:
    repo, pr = os.environ.get("GITHUB_REPOSITORY"), os.environ.get("PR_NUMBER")
    if not (os.environ.get("GITHUB_TOKEN") and repo and pr):
        print("No token or pull request: comment not posted.", file=sys.stderr)
        return
    page, existing = 1, None
    while existing is None:
        comments = github(f"/repos/{repo}/issues/{pr}/comments?per_page=100&page={page}")
        if not comments:
            break
        existing = next((c for c in comments if MARKER in (c.get("body") or "")
                         and (c.get("user") or {}).get("type") == "Bot"), None)
        page += 1
    if existing:
        github(f"/repos/{repo}/issues/comments/{existing['id']}", "PATCH", {"body": body})
        print(f"Report updated: {existing['html_url']}")
    else:
        made = github(f"/repos/{repo}/issues/{pr}/comments", "POST", {"body": body})
        print(f"Report posted: {made['html_url']}")


def main() -> int:
    ok, body = report()
    print(body)
    if "--post" in sys.argv:
        summary = os.environ.get("GITHUB_STEP_SUMMARY")
        if summary:
            with open(summary, "a") as f:
                f.write(body.replace(MARKER + "\n", ""))
        try:
            post_comment(body)
        except urllib.error.HTTPError as e:   # a fork's pull request: read-only token
            print(f"::warning::Report comment not posted: HTTP {e.code}", file=sys.stderr)
        except urllib.error.URLError as e:    # network: the summary has the report
            print(f"::warning::Report comment not posted: {e.reason}", file=sys.stderr)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
