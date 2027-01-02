"""Native skill-update regression tests. No internet or installed skills required."""

from pathlib import Path
import os
import stat
import subprocess
import tempfile
import zipfile


def fixtures(root):
    local = root / ".codex/skills/testing"
    (local / "scripts").mkdir(parents=True)
    old = b"---\nname: testing\nversion: 1.4.0\n---\nOld file\n"
    new = b"---\nname: testing\nversion: 1.10.0\n---\nNew file\n"
    (local / "SKILL.md").write_bytes(old)
    (local / "scripts/sample.py").write_bytes(b"pass\n")
    (local / "local.md").write_bytes(b"user note")
    (root / "local/Shiqiao").mkdir(parents=True)
    prefix = "collection-main/skills/testing/"
    for case in ["valid", "traversal", "case", "link", "wrong", "extra", "badcrc"]:
        path = root / (case + ".zip")
        with zipfile.ZipFile(path, "w", compression=zipfile.ZIP_DEFLATED) as z:
            z.comment = b"b" * 40
            z.writestr(prefix + "SKILL.md", old if case == "wrong" else new)
            z.writestr(prefix + "scripts/sample.py", b"pass\n")
            if case == "traversal":
                z.writestr(prefix + "../../../escape.md", b"no")
            elif case == "case":
                z.writestr(prefix + "skill.md", b"no")
            elif case == "link":
                link = zipfile.ZipInfo(prefix + "link")
                link.create_system = 3
                link.external_attr = (stat.S_IFLNK | 0o777) << 16
                z.writestr(link, "SKILL.md")
            elif case == "extra":
                z.writestr(prefix + "local.md", b"conflict")
        if case == "badcrc":
            b = bytearray(path.read_bytes())
            b[30 + len(prefix + "SKILL.md") + 4] ^= 1
            path.write_bytes(b)
    (root / "partial.zip").write_bytes((root / "valid.zip").read_bytes()[:-40])
    (root / "corrupt.zip").write_bytes(b"invalid archive")

    # No existing Shiqiao verification ledger for this independent plugin.
    (root / ".gemini/config/plugins").mkdir(parents=True)
    staged = root / "prepared"
    (staged / "skills/sample").mkdir(parents=True)
    (staged / "note.txt").write_bytes(b"local note")
    for version in ("1.2.3", "1.2.4"):
        doc = ('{"$schema":"https://antigravity.google/schema",'
               '"name":"notes","version":"' + version + '"}').encode()
        content = ("sample " + version).encode()
        if version == "1.2.3":
            (staged / "plugin.json").write_bytes(doc)
            (staged / "skills/sample/SKILL.md").write_bytes(content)
        prefix = "plugin-main/plugins/notes/"
        with zipfile.ZipFile(root / ("notes-" + version + ".zip"), "w", zipfile.ZIP_DEFLATED) as z:
            z.comment = b"b" * 40
            z.writestr(prefix + ".antigravity-plugin/plugin.json", doc)
            z.writestr(prefix + "skills/sample/SKILL.md", content)
            z.writestr(prefix + ".claude-plugin/plugin.json", b"another app")


def run():
    repo = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="shiqiao-check-") as temp:
        root = Path(temp).resolve()
        exe = root / "skill_tests.exe"
        fixtures(root)
        cmd = ["g++", "-std=c++17", "-Os", "-static", "-s", "-finput-charset=UTF-8",
               "skill_tests.cpp", "-o", str(exe), "-lwinhttp", "-lbcrypt", "-lz"]
        subprocess.run(cmd, cwd=repo, timeout=180, check=True)
        env = dict(os.environ, USERPROFILE=str(root), LOCALAPPDATA=str(root / "local"),
                   CODEX_HOME=str(root / ".codex"), CLAUDE_CONFIG_DIR=str(root / ".claude"),
                   ProgramData=str(root / "shared"), XDG_STATE_HOME=str(root / "state"),
                   SHIQIAO_ISOLATED_TEST=str(root))
        subprocess.run([str(exe)], env=env, cwd=root, timeout=45, check=True)


if __name__ == "__main__":
    run()
