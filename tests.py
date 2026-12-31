"""Run with Python 3 on Windows after Build.ps1 -Probe. Uses a temporary profile."""
import hashlib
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

    def scan_rows(self, details=False, query=None, locations=False):
        probe = Path(__file__).resolve().with_name("probe.exe")
        args = [str(probe)] + (["--details"] if details else [])
        if locations:
            args = [str(probe), "--locations"]
        if query is not None:
            args += ["--find", query]
        proc = subprocess.run(args, env=self.env, check=True, capture_output=True, timeout=12)
        rows = [line.split("\t") for line in proc.stdout.decode("utf8").splitlines()]
        for row in rows:
            self.assertEqual(len(row), 10 if details or locations else 7)
            self.assertIn(self.root, Path(row[5]).parents)
        return rows

    def scan(self, details=False, query=None):
        rows = self.scan_rows(details, query)
        self.assertEqual(len(rows), len({r[2] for r in rows}))
        return {r[2]: r for r in rows}

    def english(self, path, name, description):
        return self.write(path + "/SKILL.md", "---\nname: " + name +
                          "\ndescription: >-\n  " + description + "\n---\n\n# Readme\n")

    def test_personal_and_registered_copy(self):
        name = "图文速记skill"
        personal = self.skill(".gemini/config/skills/" + name, name)
        project = self.skill("项目/skill/" + name, name)
        for root in [personal.parent, project.parent]:
            self.write(root / "scripts/run.py", "print('ok')\n")
            self.write(root / "agents/openai.yaml", "interface:\n  display_name: 图文速记\n")
        self.write(project.parent / "__pycache__/run.pyc", "generated")
        os.utime(project, (1600000000, 1600000000))
        info = {"projectResources": {"resources": [{"folderUri": (self.root / "项目").as_uri()}]}}
        self.write(".gemini/config/projects/project.json", json.dumps(info))
        self.write("项目/.agent/skills.json", json.dumps({"entries": [{"path": "skill"}]}))
        self.assertEqual(self.scan(query=name)[name][4], name)
        self.assertEqual(self.scan(query="项目技能")[name][1], "0")
        locs = self.scan_rows(locations=True)
        self.assertEqual([r[1] for r in locs], ["0", "1"])
        self.assertEqual([Path(r[5]) for r in locs], [personal, project])
        self.assertTrue(all(r[6] == "2" for r in locs))
        key = "1|" + str(project.parent).lower()
        prefs = self.write("local/Shiqiao/library.tsv", "favorite\t" + key + "\n" +
                           "note\t" + key + "\t保留备注\ncategory\t" + key + "\t手记\n" +
                           "zhTitle\t" + key + "\t本地名称\nzhSummary\t" + key + "\t原有简介\n")
        files = [prefs, personal, project]
        before = [x.read_bytes() for x in files]
        result = self.scan(details=True, query="保留备注")[name]
        self.assertEqual(result[3:5], ["本地名称", name])
        self.assertEqual(result[7:10], ["原有简介", "手记", "manual"])
        self.assertTrue(all(r[7:10] == ["1", "保留备注", "手记"] for r in self.scan_rows(locations=True)))
        self.assertEqual(before, [x.read_bytes() for x in files])

    def test_compare_all_files_and_rescan(self):
        name = "example"
        paths = [".codex/skills/a", ".agents/skills/b", "project/c"]
        self.write("local/Shiqiao/library.tsv", "path\t0\t" + str(self.root / "project") + "\n")
        files = [self.skill(folder, name) for folder in paths]
        self.assertEqual(len(self.scan_rows()), 1)
        self.assertEqual([r[6] for r in self.scan_rows(locations=True)], ["3"] * 3)
        for folder in paths:
            self.write(folder + "/scripts/run.py", "print(1)")
        script = self.write(paths[1] + "/scripts/run.py", "print(2)")
        self.assertEqual(len(self.scan_rows()), 2)
        script.write_bytes((self.root / paths[0] / "scripts/run.py").read_bytes())
        self.assertEqual(len(self.scan_rows()), 1)
        self.write(paths[1] + "/data/config.json", "{}")
        self.assertEqual(len(self.scan_rows()), 2)
        old = files[2].read_bytes()
        files[2].write_bytes(old + b"additional text")
        self.assertEqual(len(self.scan_rows()), 3)
        files[2].write_bytes(old)
        self.assertEqual(len(self.scan_rows()), 2)

    def test_different_tail_beyond_preview(self):
        a = self.skill(".codex/skills/first", "long-text")
        b = self.skill(".codex/skills/second", "long-text")
        prefix = a.read_bytes() + b"a" * 150000
        a.write_bytes(prefix + b"1")
        b.write_bytes(prefix + b"2")
        self.assertEqual(len(self.scan_rows()), 2)
        b.write_bytes(a.read_bytes())
        self.assertEqual(len(self.scan_rows()), 1)

    def test_incomplete_comparisons_keep_both_copies(self):
        for folder in [".codex/skills/one", ".codex/skills/two"]:
            self.skill(folder, "limited")
            self.write(folder + "/nested" * 9 + "/unread.txt", "same")
        self.assertEqual(len(self.scan_rows()), 2)

    def test_do_not_merge_scopes_or_different_commands(self):
        for base in [".codex/skills/a", ".claude/skills/a", ".gemini/config/skills/a",
                     ".codex/plugins/cache/vendor/addon/1/skills/a", ".codex/skills/.system/a",
                     ".codex/plugins/cache/vendor/other/1/skills/a"]:
            self.skill(base, "same")
        disabled = self.skill(".codex/skills/off", "same")
        self.write(".codex/config.toml", '[plugins."addon@vendor"]\nenabled = true\n' +
                   "[[skills.config]]\npath = '" + str(disabled) + "'\nenabled = false\n")
        rows = self.scan_rows()
        self.assertCountEqual([r[1] for r in rows], ["0", "0", "0", "2", "3", "4", "5"])
        self.assertIn("$addon:same", [r[4] for r in rows])
        self.assertTrue(all(r[6] == "1" for r in self.scan_rows(locations=True)))
        for folder in ["echo", "other"]:
            self.skill(".claude/skills/" + folder, folder)
            self.write(".claude/skills/" + folder + "/agents/openai.yaml",
                       "interface:\n  display_name: 同一个中文名\n")
        self.assertEqual(set(self.scan(query="同一个中文名")), {"echo", "other"})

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

    def test_offline_descriptions_across_platforms(self):
        examples = [
            (".codex/skills/x", "workshop-fox", "Analyze research papers, compare methods "
             "and summarize key findings.", "研究论文分析", ["方法", "主要发现"], "研究与数据"),
            (".claude/skills/y", "moon", "Check reservations for overlapping dates and "
             "suggest alternatives.", "预订冲突检查", ["预订日期", "备选"], "工具与自动化"),
            (".gemini/config/skills/z", "bat", "Create a roadmap with project goals and milestones.",
             "项目路线图", ["目标", "里程碑"], "思考与规划"),
            (".codex/skills/r", "weave", "Extract tables from scanned PDF files and export them to CSV.",
             "PDF 表格提取", ["扫描", "表格", "CSV"], "研究与数据"),
            (".claude/skills/k", "letter", "Translate technical documents from English to Chinese "
             "without losing equations.", "英译中", ["技术文档", "公式"], "写作与笔记"),
            (".codex/skills/v", "speech", "Remove background noise and echo from speech in a video. "
             "Do not use for still images.", "音频降噪", ["噪声", "回声"], "设计与演示"),
            (".gemini/config/skills/l", "tuner", "Optimize SQL queries, examine query plans "
             "and compare execution times.", "SQL 查询优化", ["执行计划", "耗时"], "开发与调试"),
        ]
        for folder, name, description, *_ in examples:
            self.english(folder, name, description)
        rows = self.scan(True)
        for _, name, description, title, words, category in examples:
            with self.subTest(name=name):
                row = rows[name]
                self.assertEqual(row[6], description)
                self.assertEqual(row[3], title)
                self.assertEqual(row[8:], [category, "rules"])
                for word in words:
                    self.assertIn(word, row[7])

    def test_read_only_and_uncertain(self):
        self.english(".codex/skills/s", "watcher", "Compare two directories and list new, changed, "
                     "and removed files. Do not modify any files.")
        self.english(".claude/skills/v", "xzyw", "Qxynopr viletal.")
        rows = self.scan(True)
        self.assertIn("不修改", rows["watcher"][7])
        self.assertNotIn("清理", rows["watcher"][7])
        self.assertEqual(rows["xzyw"][9], "review")
        self.assertIn("待核对", rows["xzyw"][7])
        self.assertIn("Qxynopr", rows["xzyw"][7])

    def test_legacy_preferences_and_cache_are_ignored(self):
        desc = "Check reservations for overlapping dates and suggest alternatives."
        self.english(".codex/skills/p", "drift", desc)
        fingerprint = hashlib.sha256(("zh1\ndrift\n\n\n" + desc).encode("utf8")).hexdigest()
        cache = self.write("local/Shiqiao/chinese-v1.tsv",
                           fingerprint + "\t1\t旧版名称\t这条描述不应该显示。\n")
        original = cache.read_bytes()
        for flag in ["1", "0"]:
            self.write("local/Shiqiao/library.tsv", "localAI\t" + flag + "\n")
            row = self.scan(True)["drift"]
            self.assertEqual(row[3], "预订冲突检查")
            self.assertEqual(row[8:], ["工具与自动化", "rules"])
            self.assertEqual(original, cache.read_bytes())

    def test_no_inference_in_release(self):
        root = Path(__file__).resolve().parent
        for filename in ["Shiqiao.exe", "probe.exe"]:
            data = (root / filename).read_bytes()
            for marker in ["llama-server", "Ollama", "gemma3", "chinese-v1.tsv", "localAI",
                           "自动用本机 AI 补全", "127.0.0.1", "CreateProcessW", "CreateProcessA"]:
                for encoding in ["utf8", "utf-16le"]:
                    self.assertNotIn(marker.encode(encoding), data, (filename, marker))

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
