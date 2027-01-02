// Offline native regression suite. Run via tests_updates.py in a temporary profile.
#include "skill_cache.h"
#include <cstdio>
using namespace SkillUpdates;

static int assertions = 0;
#define EXPECT(x)                                                                                            \
    do {                                                                                                     \
        ++assertions;                                                                                        \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "line %d: %s\n", __LINE__, #x);                                             \
            return false;                                                                                    \
        }                                                                                                    \
    } while (0)

struct Fixture {
    std::atomic<bool> cancel{false};
    std::map<S, Response> responses;
    std::vector<S> requests;
    int status = 200;
    S zip;
    Response request(bool tree, const S &resource, DWORD maximum) {
        requests.push_back(resource);
        if (tree != starts(resource, L"/repos/") || maximum > 2097152)
            return {};
        auto hit = responses.find(resource);
        return hit == responses.end() ? Response{404, {}} : hit->second;
    }
    std::map<S, S> tags;
    V attempted;
    int download(const SkillUpdates::Origin &src, HANDLE output, bool tag = false) {
        attempted.push_back((tag ? L"tag:" : L"ref:") + src.ref);
        if (tag && !tags.count(src.ref))
            return 404;
        Bytes data;
        if (status != 200)
            return status;
        if (!src.valid() || !fileBytes(tag ? tags.at(src.ref) : zip, data, 1048576))
            return 404;
        DWORD saved = 0;
        return WriteFile(output, data.data(), DWORD(data.size()), &saved, nullptr) && saved == data.size()
                   ? 200
                   : -4;
    }
};
const Bytes localText = "---\nname: testing\nversion: 1.4.0\n---\nOld file\n";
const Bytes newText = "---\nname: testing\nversion: 1.10.0\n---\nNew file\n";
const S raw = L"/test-org/collection/HEAD/skills/testing/SKILL.md";
const S rootQuery = L"/repos/test-org/collection/git/trees/HEAD:skills/testing?recursive=1";
const S link = L"https://github.com/test-org/collection/tree/HEAD/skills/testing";
inline S fixtureRoot() {
    return home() + L"\\.codex\\skills\\testing";
}
inline Entry entry() {
    Entry e;
    e.id = L"testing";
    e.version = L"1.4.0";
    e.src = parseLink(link);
    e.file = fixtureRoot() + L"\\SKILL.md";
    e.binding = digest(e.file);
    e.dataDir = env(L"LOCALAPPDATA") + L"\\Shiqiao\\skill-data";
    e.baseFile = fileDigest(localText);
    return e;
}
static Bytes tree(const Bytes &main, const Bytes &script,
                  const char *sha = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa") {
    return "{\"sha\":\"" + Bytes(sha) +
           "\",\"truncated\":false,\"tree\":[{\"path\":\"SKILL.md\",\"type\":\"blob\","
           "\"mode\":\"100644\",\"sha\":\"" +
           utf8(blobId(main)) +
           "\"},{\"path\":\"scripts/sample.py\","
           "\"type\":\"blob\",\"mode\":\"100644\",\"sha\":\"" +
           utf8(blobId(script)) + "\"}]}";
}
bool sources() {
    EXPECT(parseLink(link).path == L"skills/testing/SKILL.md");
    EXPECT(parseLink(L"https://github.com/acme/demo.git").repo == L"acme/demo");
    EXPECT(parseLink(L"https://github.com/acme/demo/blob/main/%E4%B8%AD%E6%96%87/SKILL.md").path ==
           L"中文/SKILL.md");
    EXPECT(parseLink(L"https://github.com/acme/demo/tree/main/dir", false, true).path == L"dir/plugin.json");
    for (S url :
         {L"http://github.com/org/x", L"https://github.com/user:token@evil/a", L"https://github.com:444/a/b",
          L"https://example.org/u/r", L"https://github.com/u/r?secret",
          L"https://github.com/one/two/tree/x/../fake", L"https://github.com/one/two/tree/main/%2e%2E",
          L"https://github.com/one/two/tree/main/a%2fb", L"https://github.com/a/b/blob/main/setup.py",
          L"https://github.com/one/two/tree/main/a%00b", L"https://github.com/o/r/blob/H%33/SKILL.md",
          L"https://github.com/one/two/other/branch"})
        EXPECT(!parseLink(url).valid());
    for (S path : {L"/SKILL.md", L"../SKILL.md", L"test/.git/config", L"NUL.md", L"COM1", L"LPT3.txt",
                   L"sub/a:b", L"setup.exe", L"foo/../bad", L"bin/a.dll", L"bad.lnk", L"foo//x"})
        EXPECT(!installPath(path));
    EXPECT(installPath(L"scripts/中文 空格.py"));
    EXPECT(compareVersions(L"v1.10", L"1.9.99") == 1);
    EXPECT(compareVersions(L"2.2", L"2.2.0") == 0);
    EXPECT(compareVersions(L"1.2.0-beta", L"1.1") == 2);
    EXPECT(compareVersions(L"1.2", L"2.0") == -1);
    EXPECT(compareVersions(L"2.1", L"") == 2);
    EXPECT(plainVersion(L"v1.3.2") == L"1.3.2");
    auto h = header(L"---\r\nname: testing\r\nmetadata:\r\n  version: \"3.2.1\"\r\n"
                    L"  repository: https://github.com/a/b\r\n---\r\nBody");
    EXPECT(h.name == L"testing" && h.version == L"3.2.1" && h.link == L"https://github.com/a/b");
    EXPECT(header(L"---\nname: bad").name.empty());
    EXPECT(header(L"# sample\nrepository: https://github.com/a/b").link.empty());
    auto lock =
        Reader(
            LR"({"skills":{"testing":{"source":"org/repo","sourceType":"github","skillPath":"skills/test/SKILL.md","ref":"main","skillFolderHash":"0123456789abcdef0123456789abcdef01234567"}}})")
            .parse();
    auto origin = fromLock(lock, L"testing", L"xx");
    EXPECT(origin.valid() && origin.ref == L"main" && origin.installedTree.size() == 40);
    EXPECT(objectId(blobId("")) && blobId("") == L"e69de29bb2d1d6434b8b29ae775ad8c2e48c5391");
    EXPECT(sameBlob("one\r\ntwo\r\n", blobId("one\ntwo\n")));
    EXPECT(!sameBlob(Bytes("one\0\r\n", 6), blobId(Bytes("one\0\n", 5))));
    return true;
}
static Entry entryWith(Entry e, const Result &r) {
    e.result = r;
    return e;
}
bool comparisons() {
    Entry e = entry();
    Fixture f;
    auto check = [&]() { return Checker<Fixture>(f).check(e); };
    e.builtin = true;
    EXPECT(check().state == State::Ready && f.requests.empty());
    e.builtin = false;
    f.responses[rootQuery] = {200, tree(localText, "pass\n")};
    auto same = check();
    EXPECT(same.state == State::Same && same.verified.size() == 2 && same.differences.empty());
    EXPECT(f.requests.size() == 1 && f.requests.front() == rootQuery);
    e.baseTree = same.matchedTree;
    f.responses[rootQuery] = {200, tree(localText, "changed\n", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")};
    auto changed = check();
    EXPECT(changed.state == State::Newer && changed.differences.size() == 1 && changed.verified.empty());
    e.baseTree = {};
    EXPECT(check().state == State::Review);
    f.responses[rootQuery] = {200, tree(newText, "pass\n")};
    f.responses[raw] = {200, newText};
    auto newer = check();
    EXPECT(newer.state == State::Newer && newer.remote == L"1.10.0" && eligible(entryWith(e, newer)));
    Entry locked = e;
    e.baseFile.clear();
    e.version.clear();
    e.baseTree = L"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
    auto oldQuery = L"/repos/test-org/collection/git/trees/" + e.baseTree + L"?recursive=1";
    f.responses[oldQuery] = {200, tree(localText, "pass\n", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")};
    auto prior = check();
    EXPECT(prior.state == State::Newer && prior.verified.size() == 2 && prior.matchedTree == e.baseTree);
    f.responses[oldQuery] = {
        200, tree(localText, "locally changed\n", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb")};
    EXPECT(check().state == State::Review);
    f.responses[oldQuery] = {403, {}};
    EXPECT(check().state == State::Review);
    e = locked;
    e.baseFile = fileDigest("third version");
    EXPECT(check().state == State::Review);
    e.baseFile = fileDigest(newText);
    EXPECT(check().state == State::Review);
    e.baseFile.clear();
    e.version.clear();
    EXPECT(check().state == State::Review);
    e = entry();
    f.responses[raw] = {200, "<html>no file</html>"};
    EXPECT(check().state == State::Failed);
    f.responses[rootQuery] = {403, {}};
    f.responses[raw] = {200, localText};
    auto partial = check();
    EXPECT(partial.state == State::Same && partial.scope == L"仅 SKILL.md" && partial.verified.empty());
    f.responses[rootQuery] = {200, "{\"truncated\":true,\"tree\":[]}"};
    EXPECT(check().scope == L"仅 SKILL.md");
    f.responses[raw] = {200, "---\nname: unrelated\nversion: 3.0\n---\n"};
    EXPECT(check().state == State::Failed);
    for (int code : {0, 401, 403, 404, 429, 500, -1, -2, -3}) {
        f.responses[raw] = {code, {}};
        EXPECT(check().state == State::Failed);
    }
    f.cancel = true;
    auto before = f.requests.size();
    EXPECT(check().state == State::Failed && f.requests.size() == before);
    f.cancel = false;
    e.plugin = true;
    e.quantity = 15;
    e.src = parseLink(L"https://github.com/acme/tools", false, true);
    e.src.path = L".claude-plugin/plugin.json";
    S path = L"/acme/tools/HEAD/.claude-plugin/plugin.json";
    f.responses[path] = {200, R"({"name":"testing","version":"2.3.0"})"};
    Checker<Fixture> shared(f);
    EXPECT(shared.check(e).state == State::Newer);
    e.version = L"2.3.0";
    EXPECT(shared.check(e).state == State::Same && f.requests.size() == before + 1);
    e.id = L"something-else";
    EXPECT(shared.check(e).state == State::Failed);
    EXPECT(!direct(e));
    return true;
}
bool persisted() {
    auto e = entry();
    auto cfg = Settings();
    cfg.skillCheck = false;
    cfg.skillAuto = true;
    EXPECT(cfg.save());
    Settings read;
    read.load();
    EXPECT(!read.skillCheck && read.skillAuto);
    Library db;
    db.scan(read);
    Catalog c;
    c.build(db, read);
    EXPECT(c.rows.size() == 1 && !c.rows.front().src.valid());
    EXPECT(!c.setLink(c.rows.front(), L"http://github.com/example/acme"));
    EXPECT(c.setLink(c.rows.front(), link));
    c.build(db, read);
    EXPECT(c.rows.front().src.manual);
    c.rows[0].result.state = State::Review;
    c.rows[0].result.checked = clockSeconds();
    c.rows[0].result.differences = {L"scripts/sample.py"};
    EXPECT(saveChecks(c));
    c.build(db, read);
    loadChecks(c);
    EXPECT(c.rows[0].result.state == State::Review && c.rows[0].result.differences.size() == 1);
    EXPECT(!fresh(c.rows[0].result, clockSeconds() + 86401));
    EXPECT(c.setLink(c.rows[0], L"-"));
    c.build(db, read);
    EXPECT(!c.rows[0].src.valid());
    EXPECT(c.setLink(c.rows[0], L""));
    return true;
}
bool installation() {
    Entry e = entry();
    Fixture f;
    f.responses[rootQuery] = {200, tree(newText, "pass\n")};
    f.responses[raw] = {200, newText};
    e.result = Checker<Fixture>(f).check(e);
    EXPECT(eligible(e) && !automatic(e));
    EXPECT(ensureFolder(e.dataDir));
    EXPECT(
        writePairs(e.ledger(), {{L"SKILL.md", blobId(localText)}, {L"scripts/sample.py", blobId("pass\n")}}));
    e.trusted = true;
    EXPECT(automatic(e));
    e.project = true;
    EXPECT(!automatic(e));
    e.project = false;
    e.multiple = true;
    EXPECT(!eligible(e));
    e.multiple = false;
    auto apply = [&]() { return Installer<Fixture>(f).apply(e, true); };
    for (S name : {L"traversal", L"case", L"link", L"wrong", L"corrupt", L"extra", L"partial", L"badcrc"}) {
        f.zip = home() + L"\\" + name + L".zip";
        EXPECT(!apply().ok);
        EXPECT(readText(e.file) == wide(localText) && !exists(home() + L"\\escape.md"));
    }
    f.status = 503;
    EXPECT(!apply().ok && readText(e.file) == wide(localText));
    f.status = 200;
    f.zip = home() + L"\\valid.zip";
    f.cancel = true;
    EXPECT(!apply().ok);
    f.cancel = false;
    S script = fixtureRoot() + L"\\scripts\\sample.py";
    EXPECT(writeText(script, L"my edits"));
    EXPECT(!apply().ok && readText(script) == L"my edits");
    EXPECT(writeText(script, L"pass\n"));
    EXPECT(writeText(e.file, L"this changed"));
    EXPECT(!apply().ok && readText(e.file) == L"this changed");
    EXPECT(writeText(e.file, wide(localText)));
    {
        OwnedHandle locked(CreateFileW(e.file.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr));
        EXPECT(locked.valid() && !apply().ok);
    }
    EXPECT(readText(e.file) == wide(localText));
    EXPECT(apply().ok);
    EXPECT(readText(e.file) == wide(newText) && readText(fixtureRoot() + L"\\local.md") == L"user note");
    EXPECT(!backupPath(e).empty());
    EXPECT(writeText(fixtureRoot() + L"\\local.md", L"new notes"));
    EXPECT(!Installer<Fixture>(f).restore(e).ok && readText(fixtureRoot() + L"\\local.md") == L"new notes");
    EXPECT(writeText(fixtureRoot() + L"\\local.md", L"user note"));
    EXPECT(writeText(script, L"after update"));
    EXPECT(!Installer<Fixture>(f).restore(e).ok && readText(script) == L"after update");
    EXPECT(writeText(script, L"pass\n"));
    EXPECT(Installer<Fixture>(f).restore(e).ok && readText(e.file) == wide(localText));
    EXPECT(readText(fixtureRoot() + L"\\local.md") == L"user note");
    {
        Transaction tx(e);
        EXPECT(tx.begin(e));
        auto pending = pendingFile(tx.data);
        EXPECT(writePairs(pending, {{L"dir", tx.dir}, {L"id", tx.id}, {L"ticket", tx.ticket}}));
        EXPECT(moveDirectory(tx.dir, tx.base + L"\\previous"));
        EXPECT(!exists(e.file));
        EXPECT(recover(tx.data) && readText(e.file) == wide(localText));
        EXPECT(!exists(pending));
    }
    return true;
}
bool taggedPlugin() {
    S dir = home() + L"\\.gemini\\config\\plugins\\notes";
    EXPECT(moveDirectory(home() + L"\\prepared", dir));
    Entry e;
    e.app = 1;
    e.plugin = e.loosePlugin = true;
    e.id = L"notes";
    e.version = L"1.2.3";
    e.file = dir + L"\\plugin.json";
    e.binding = digest(e.file);
    e.dataDir = entry().dataDir;
    e.src = parseLink(L"https://github.com/example/notes", false, true);
    e.src.path = L"plugin.json";
    Fixture f;
    f.responses[L"/example/notes/HEAD/plugins/notes/.antigravity-plugin/plugin.json"] = {
        200, R"({"$schema":"https://antigravity.google/schema","name":"notes","version":"1.2.4"})"};
    f.zip = home() + L"\\notes-1.2.4.zip";
    e.result = Checker<Fixture>(f).check(e);
    EXPECT(eligible(e) && pluginTagCandidate(e) && !automatic(e) && !exists(e.ledger()));
    auto run = [&]() { return Installer<Fixture>(f).apply(e, true); };
    EXPECT(!run().ok && f.attempted.empty());
    e.trusted = true;
    EXPECT(automatic(e));
    e.project = true;
    EXPECT(!automatic(e));
    e.project = false;
    e.version = L"dev";
    EXPECT(!automatic(e));
    e.version = L"1.2.3";
    EXPECT(!run().ok && !exists(e.ledger()));
    EXPECT(f.attempted == V({L"tag:v1.2.3", L"tag:1.2.3"}));
    f.attempted.clear();
    f.tags[L"1.2.3"] = home() + L"\\notes-1.2.3.zip";
    f.tags[L"v1.2.3"] = f.zip;
    EXPECT(!run().ok && !exists(e.ledger()));
    EXPECT(f.attempted == V({L"tag:v1.2.3"}));
    f.tags.erase(L"v1.2.3");
    S doc = dir + L"\\skills\\sample\\SKILL.md";
    EXPECT(writeText(doc, L"edited"));
    EXPECT(!run().ok && readText(doc) == L"edited" && !exists(e.ledger()));
    EXPECT(writeText(doc, L"sample 1.2.3"));
    f.attempted.clear();
    EXPECT(run().ok);
    EXPECT(f.attempted == V({L"tag:v1.2.3", L"tag:1.2.3", L"ref:HEAD"}));
    EXPECT(readText(doc) == L"sample 1.2.4" && readText(dir + L"\\note.txt") == L"local note");
    EXPECT(!exists(dir + L"\\.claude-plugin") && !backupPath(e).empty());
    EXPECT(Installer<Fixture>(f).restore(e).ok);
    EXPECT(readText(doc) == L"sample 1.2.3" && readText(dir + L"\\note.txt") == L"local note");
    return true;
}
int main() {
    if (env(L"SHIQIAO_ISOLATED_TEST") != home() || !starts(leaf(home()), L"shiqiao-check-") ||
        env(L"CODEX_HOME") != home() + L"\\.codex" || env(L"LOCALAPPDATA") != home() + L"\\local")
        return 2;
    if (!sources() || !comparisons() || !persisted() || !installation() || !taggedPlugin())
        return 1;
    std::printf("Passed %d checks including update, cancellation and recovery.\n", assertions);
    return 0;
}
