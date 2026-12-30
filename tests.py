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

    def scan(self, details=False, query=None):
        probe = Path(__file__).resolve().with_name("probe.exe")
        args = [str(probe)] + (["--details"] if details else [])
        if query is not None:
            args += ["--find", query]
        proc = subprocess.run(args, env=self.env, check=True, capture_output=True, timeout=12)
        rows = [line.split("\t") for line in proc.stdout.decode("utf8").splitlines()]
        for row in rows:
            self.assertEqual(len(row), 10 if details else 7)
            self.assertIn(self.root, Path(row[5]).parents)
        self.assertEqual(len(rows), len({r[2] for r in rows}))
        return {r[2]: r for r in rows}

    def english(self, path, name, description):
        return self.write(path + "/SKILL.md", "---\nname: " + name +
                          "\ndescription: >-\n  " + description + "\n---\n\n# Readme\n")

    def test_localized_search_order(self):
        original = self.english(".claude/skills/otter", "quiet-otter",
                                "Extract action items, owners and deadlines from meeting transcripts "
                                "and turn them into a Markdown checklist.")
        self.english(".codex/skills/ref", "other", "参照会议任务清单和 /quiet-otter 整理参考资料。")
        self.write(".codex/skills/ref/agents/openai.yaml", "interface:\n  display_name: 参考资料整理\n")
        self.english(".codex/skills/prefix", "other-task", "整理补充资料。")
        self.write(".codex/skills/prefix/agents/openai.yaml", "interface:\n  display_name: 会议任务清单导出\n")
        self.english(".codex/plugins/cache/vendor/item/1/skills/temp", "cached", "整理历史归档。")
        self.write(".codex/plugins/cache/vendor/item/1/skills/temp/agents/openai.yaml",
                   "interface:\n  display_name: 会议任务清单\n")
        os.utime(original, (1_600_000_000, 1_600_000_000))
        for order in range(3):
            self.write("local/Shiqiao/library.tsv", "order\t" + str(order) + "\n")
            self.assertEqual(list(self.scan(query="会议任务清单")),
                             ["quiet-otter", "other-task", "other", "cached"])
            for name in ["QUIET-OTTER", "/quiet-otter", "会议任务清单  Claude"]:
                self.assertEqual(next(iter(self.scan(query=name))), "quiet-otter")
        self.assertEqual(self.scan(query="并不存在的技能"), {})

    def test_new_english_skills(self):
        examples = [
            (".codex/skills/one", "roadmap-planner", "Plan product milestones and priorities.",
             "思考与规划", "$roadmap-planner"),
            (".claude/skills/one", "orchid", "Review pull requests for race conditions and suggest unit tests.",
             "开发与调试", "/orchid"),
            (".gemini/config/skills/two", "scribe", "Extract action items and deadlines from meeting transcripts.",
             "写作与笔记", "scribe"),
            (".codex/skills/three", "plan", "Generate a brand color palette from a product photo.",
             "设计与演示", "$plan"),
            (".codex/skills/four", "lens", "Search research papers on arXiv and summarize results.",
             "研究与数据", "$lens"),
            (".claude/skills/five", "toolbox", "Find duplicate files without deleting any originals.",
             "工具与自动化", "/toolbox"),
        ]
        original = {}
        for folder, name, desc, _, _ in examples:
            target = self.english(folder, name, desc)
            original[target] = target.read_bytes()
        rows = self.scan(details=True)
        for _, name, desc, group, call in examples:
            with self.subTest(name=name):
                row = rows[name]
                self.assertRegex(row[3], r"[\u4e00-\u9fff]")
                self.assertIn("。", row[7])
                self.assertEqual(row[4], call)
                self.assertEqual(row[6], desc)
                self.assertEqual(row[8], group)
        self.assertIn("品牌", rows["plan"][3])
        self.assertIn("不删除", rows["toolbox"][7])
        for path, data in original.items():
            self.assertEqual(path.read_bytes(), data)

    def test_language_override_and_change(self):
        folder = ".codex/skills/delta"
        src = self.english(folder, "delta", "Create PowerPoint presentations from Markdown files.")
        before = self.scan(True)["delta"]
        self.assertEqual(before[3], "Markdown 转 PPT")
        self.english(folder, "delta", "Convert CSV files to JSON.")
        after = self.scan(True)["delta"]
        self.assertEqual(after[3], "CSV 转 JSON")
        self.assertNotEqual(before[8], after[8])
        self.write(folder + "/agents/openai.yaml", "interface:\n  display_name: 自带名称\n")
        self.assertEqual(self.scan(True)["delta"][3], "自带名称")
        key = "0|" + str(src.parent).lower()
        self.write("local/Shiqiao/library.tsv", "zhTitle\t" + key + "\t本地自定义\n" +
                   "zhSummary\t" + key + "\t保留我的说明。\ncategory\t" + key + "\t我的分类\n")
        self.english(folder, "delta", "Test web applications with Playwright.")
        current = self.scan(True)["delta"]
        self.assertEqual(current[3], "本地自定义")
        self.assertEqual(current[7:9], ["保留我的说明。", "我的分类"])
        self.assertEqual(current[4], "$delta")

    def test_native_fields_and_fallback_description(self):
        self.write(".claude/skills/vista/SKILL.md",
                   "---\nname: vista\n---\n# Example\n\nConvert PDF documents into Markdown.\n")
        self.english(".gemini/config/skills/calendar", "calendar-check", "Check calendar dates.")
        self.write(".gemini/config/skills/calendar/agents/openai.yaml",
                   "interface:\n  display_name: 日程核对\n  short_description: 检查日程是否存在冲突。\n")
        rows = self.scan(True)
        self.assertEqual(rows["vista"][3], "PDF 转 Markdown")
        self.assertEqual(rows["calendar-check"][3], "日程核对")
        self.assertEqual(rows["calendar-check"][7], "检查日程是否存在冲突。")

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
