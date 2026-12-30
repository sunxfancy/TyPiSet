#!/usr/bin/env bash
# Copy bibliography coverage probes from ../ and build PDFs with biblio-full.bib.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
EXAMPLES="$(cd "$ROOT/.." && pwd)"
CLI="${TYPISET_CLI:-}"
if [[ -z "$CLI" ]]; then
  BUILDDIR="$(cd "$EXAMPLES/../build" && pwd)"
  CLI="$BUILDDIR/typiset"
fi
REC="${1:-/tmp/biblio-recheck}"
OUT="${2:-$REC}"
mkdir -p "$OUT"
cp "$EXAMPLES/biblio-full.bib" "$OUT/"
PROBES=(
  biblio-coverage.md
  biblio-coverage-author.md
  biblio-fr.md
  biblio-styles.md
  biblio-brackets.md
  biblio-numeric.md
  biblio-disambig.md
  natmore.md
  crefs.md
  cleveref-en.md
)
export_one() {
  local md="$1" base="$2" bib="$3" scss="${4:-}"
  cp "$EXAMPLES/$md" "$OUT/"
  local stem="${md%.md}"
  local typs="$OUT/${base}.typs"
  local pdf="$OUT/${base}.pdf"
  local args=("$CLI" build "$OUT/$md" "$typs" --bib "$OUT/$bib")
  if [[ -n "$scss" ]]; then
    cp "$EXAMPLES/$scss" "$OUT/"
    args+=(--style "$OUT/$scss")
  fi
  (cd "$OUT" && "${args[@]}")
  "$CLI" export "$typs" "$pdf" --target "${TARGET:-700x900}" --format pdf
}
export_one biblio-coverage.md cov biblio-full.bib
export_one biblio-coverage-author.md author biblio-full.bib biblio-author.scss
for md in biblio-fr biblio-styles biblio-brackets biblio-numeric biblio-disambig natmore crefs cleveref-en; do
  export_one "$md.md" "$md" biblio-full.bib
done