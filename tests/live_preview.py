"""Check the loopback preview against a clean export, including failed edits."""
from http.client import HTTPConnection
import json
from pathlib import Path
import subprocess
import sys
import tempfile
from urllib.parse import urlsplit


with tempfile.TemporaryDirectory() as directory:
    root = Path(directory)
    source = root / "paper.md"
    style = root / "paper.scss"
    style.write_text("p { color: #123456; }")
    source.write_text("@article\n# Example\n\nFirst draft.")
    cli = sys.argv[1]
    process = subprocess.Popen(
        [cli, "preview", source, "--style", style, "--target", "420x600"],
        stdout=subprocess.PIPE, text=True,
    )
    try:
        url = urlsplit(process.stdout.readline().strip())
        assert url.hostname == "127.0.0.1" and url.port

        def get(path, expected=200, **headers):
            conn = HTTPConnection(url.hostname, url.port, timeout=10)
            try:
                conn.request("GET", path, headers=headers)
                response = conn.getresponse()
                data = response.read()
                assert response.status == expected, (response.status, data[:100])
                return response.getheader("X-Version"), data
            finally:
                conn.close()

        def state():
            return get("/state", **{"X-TyPiSet": "preview"})

        assert b"/state" in get("/")[1]
        get("/", 403, Host="untrusted.example")
        get("/state", 403)
        get("/paper.md", 404)
        assert state() == ("1", b"")
        get("/source", 403)
        headers = {"X-TyPiSet": "preview", "Accept": "application/json"}
        assert json.loads(get("/state", **headers)[1]) is None
        mapping = json.loads(get("/source", **headers)[1])
        assert mapping["text"].splitlines() == source.read_text().splitlines()
        assert any(row[:2] == [4, 0] for row in mapping["rows"]), mapping
        first = get("/preview.pdf")[1]
        assert first.startswith(b"%PDF")
        source.write_bytes(b"invalid\x01")
        version, error = state()
        assert version == "1" and b"reserved input character" in error
        issue = json.loads(get("/state", **headers)[1])
        assert issue["severity"] == "error" and issue["code"] == "source"
        assert issue["line"] == 1 and issue["column"] == 8 and issue["suggestion"]
        assert issue["source"] == "paper.md"
        assert json.loads(get("/source", **headers)[1]) == mapping
        assert get("/preview.pdf")[1] == first
        source.write_text("@article\n# Example\n\nA revised paragraph.")
        assert state() == ("2", b"")
        revised = get("/preview.pdf")[1]
        assert revised != first
        style.write_text("p { color: #654321; font-size: 16pt; }")
        assert state() == state() == ("3", b"")
        final = get("/preview.pdf")[1]
        assert final != revised
        book = root / "clean.typs"
        pdf = root / "clean.pdf"
        subprocess.run([cli, "build", source, book, "--style", style], check=True)
        subprocess.run([cli, "export", book, pdf, "--target", "420x600",
                        "--format", "pdf"], check=True)
        assert final == pdf.read_bytes()

        # A local edit changes only the affected page URL. Retired URLs
        # cannot silently serve a new page to an older browser tab.
        manuscript = "\n\n".join(f"Paragraph {i} with words." for i in range(240))
        source.write_text(manuscript)
        assert state() == ("4", b"")
        version, body = get("/pages")
        assert version == "4"
        manifest = json.loads(body)
        assert (manifest["width"], manifest["height"]) == (420, 600)
        ids = manifest["ids"]
        assert len(ids) >= 3 and len(set(ids)) == len(ids)
        second = get(f"/page/{ids[1]}")[1]
        assert second.startswith(b"%PDF")
        source.write_text(manuscript.replace("Paragraph 0 ", "Changed 0 "))
        assert state() == ("5", b"")
        updated = json.loads(get("/pages")[1])["ids"]
        assert updated[0] != ids[0] and updated[1:] == ids[1:]
        get(f"/page/{ids[0]}", 404)
        assert get(f"/page/{ids[1]}")[1] == second
        source.write_bytes(b"invalid\x01")
        assert state()[0] == "5"
        assert json.loads(get("/pages")[1])["ids"] == updated
        source.write_text("Short.")
        assert state() == ("6", b"")
        assert len(json.loads(get("/pages")[1])["ids"]) == 1
        get(f"/page/{ids[1]}", 404)
        source.write_text("Repeated.\n\nRepeated.")
        assert state() == ("7", b"")
        version, raw = get("/source", **headers)
        assert version == "7"
        assert [row[0] for row in json.loads(raw)["rows"]] == [1, 3]
        source.write_text("Repeated.\n\n\nRepeated.")
        assert state() == ("8", b"")
        rows = json.loads(get("/source", **headers)[1])["rows"]
        assert [row[0] for row in rows] == [1, 4], rows
    finally:
        process.terminate()
        process.wait(timeout=5)
