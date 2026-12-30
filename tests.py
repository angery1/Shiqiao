"""Run with Python 3 on Windows after Build.ps1 -Probe. Uses a temporary profile."""
import json
import os
from pathlib import Path
import subprocess
import tempfile
from unittest import TestCase, main


class LibraryTest(TestCase):
    def setUp(self):
        sandbox = tempfile.TemporaryDirectory()
        self.addCleanup(sandbox.cleanup)
        self.root = Path(sandbox.name).resolve() / "测试空间"
        self.env = os.environ.copy()
        self.env.update(
            USERPROFILE=str(self.root),
            LOCALAPPDATA=str(self.root / "local"),
            CODEX_HOME=str(self.root / ".codex"),
            CLAUDE_CONFIG_DIR=str(self.root / ".claude"),
            ProgramData=str(self.root / "shared"),
        )

    def write(self, file, text):
        dest = self.root / file
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(text, encoding="utf-8-sig")
        return dest

    def skill(self, folder, name, description="用途说明"):
        return self.write(folder + "/SKILL.md",
                          "---\nname: " + name + "\ndescription: >-\n  " +
                          description + "\n  第二行。\n---\n# Test\n")

    def scan(self):
        probe = Path(__file__).resolve().with_name("probe.exe")
        proc = subprocess.run([str(probe)], env=self.env, check=True,
                              capture_output=True, timeout=12)
        rows = [line.split("\t") for line in proc.stdout.decode("utf8").splitlines()]
        for row in rows:
            self.assertEqual(len(row), 7)
            self.assertIn(self.root, Path(row[5]).parents)
        self.assertEqual(len(rows), len({r[2] for r in rows}))
        return {r[2]: r for r in rows}

    def test_rescan(self):
        self.assertFalse(self.scan())
        file = self.skill(".codex/skills/scripts", "draft", "生成草稿")
        self.write(".codex/skills/scripts/agents/openai.yaml",
                   'interface:\n  display_name: "写初稿"\n')
        self.skill(".gemini/config/skills/a", "outline")
        self.skill(".claude/skills/a", "review")
        before = file.read_bytes()
        rows = self.scan()
        self.assertEqual(set(rows), {"draft", "outline", "review"})
        self.assertEqual(rows["draft"][3:5], ["写初稿", "$draft"])
        self.assertEqual(rows["outline"][4], "outline")
        self.assertEqual(rows["review"][4], "/review")
        self.assertEqual(rows["draft"][6], "生成草稿 第二行。")
        self.assertEqual(before, file.read_bytes())
        self.skill(".codex/skills/scripts", "draft", "已修改")
        self.assertIn("已修改", self.scan()["draft"][6])
        file.unlink()
        self.assertNotIn("draft", self.scan())

    def test_projects_and_custom_paths(self):
        self.skill("repo/.codex/skills/a", "alpha")
        self.skill("proj/.claude/skills/b", "beta")
        self.skill("演示/.agent/skills/c", "gamma")
        self.skill("other/d", "delta")
        self.write(".codex/config.toml", "[projects.'" + str(self.root / "repo") + "']\n")
        self.write(".claude.json", json.dumps({"projects": {str(self.root / "proj"): {}}}))
        info = {"projectResources": {"resources": [{"folderUri": (self.root / "演示").as_uri()}]}}
        self.write(".gemini/config/projects/test.json", json.dumps(info))
        config = "path\t0\t" + str(self.root / "other") + "\n"
        self.write("local/Shiqiao/library.tsv", config)
        self.write("local/Shiqiao/labels.tsv", "delta\t本地标签\t测试\t3\n")
        rows = self.scan()
        self.assertEqual(set(rows), {"alpha", "beta", "gamma", "delta"})
        self.assertEqual(rows["delta"][3], "本地标签")
        self.assertTrue(all(r[1] == "1" for r in rows.values()))
        self.write("local/Shiqiao/library.tsv", config + "projects\t0\n")
        self.assertEqual(set(self.scan()), {"delta"})

    def test_plugin_state(self):
        self.skill(".codex/plugins/cache/store/g/1/skills/test", "known")
        self.skill(".codex/plugins/cache/store/x/1/skills/test", "unknown")
        stopped = self.skill(".codex/skills/y", "stopped")
        self.write(".codex/config.toml",
                   '[plugins."g@store"]\nenabled = true\n[[skills.config]]\n' +
                   "path = '" + str(stopped) + "'\nenabled = false\n")
        self.skill("tools/skills/o", "installed")
        index = {"plugins": {"cc@a": [{"installPath": str(self.root / "tools")}]}}
        self.write(".claude/plugins/installed_plugins.json", json.dumps(index))
        self.skill("custom/include", "selected")
        self.skill("custom/ignore", "ignored")
        rules = {"entries": [{"path": str(self.root / "custom"), "exclude": ["ignore"]}]}
        self.write(".gemini/config/skills.json", json.dumps(rules))
        rows = self.scan()
        self.assertEqual(rows["known"][4], "$g:known")
        self.assertEqual(rows["installed"][4], "/cc:installed")
        self.assertEqual(rows["unknown"][1], "4")
        self.assertEqual(rows["stopped"][1], "5")
        self.assertIn("selected", rows)
        self.assertNotIn("ignored", rows)


if __name__ == "__main__":
    main()
