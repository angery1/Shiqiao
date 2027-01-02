#pragma once
#include "skill_cache.h"

namespace SkillUpdates {
constexpr UINT message = WM_APP + 22;
using Batch = std::vector<std::pair<int, Result>>;

// Only the window thread owns the catalog. Work on a snapshot and post a wake-up
// with no pointers. A stale notification after refresh cannot reapply old results.
struct Job {
    HWND window = nullptr;
    std::atomic<bool> cancel{false};
    std::vector<std::pair<int, Entry>> tasks;
    SRWLOCK lock = SRWLOCK_INIT;
    Batch finished;
    bool done = false;
    bool drain(Batch &out) {
        AcquireSRWLockExclusive(&lock);
        out.swap(finished);
        bool complete = done;
        ReleaseSRWLockExclusive(&lock);
        return complete;
    }
    void run() {
        Client session(cancel);
        Checker<Client> checker(session);
        for (auto &task : tasks) {
            if (cancel)
                break;
            Result r;
            try {
                r = checker.check(task.second);
                r.checked = clockSeconds();
            } catch (...) {
                r = problem(L"读取上游信息失败，请稍后重试。");
            }
            AcquireSRWLockExclusive(&lock);
            finished.emplace_back(task.first, std::move(r));
            ReleaseSRWLockExclusive(&lock);
            PostMessageW(window, message, 0, 0);
        }
        AcquireSRWLockExclusive(&lock);
        done = true;
        ReleaseSRWLockExclusive(&lock);
        PostMessageW(window, message, 0, 0);
    }
    static DWORD WINAPI start(LPVOID data) {
        std::unique_ptr<std::shared_ptr<Job>> ticket(static_cast<std::shared_ptr<Job> *>(data));
        (*ticket)->run();
        return 0;
    }
};
inline int priority(State state) {
    switch (state) {
    case State::Newer:
        return 0;
    case State::Review:
        return 1;
    case State::Failed:
        return 2;
    case State::Checking:
        return 3;
    case State::Ready:
        return 4;
    case State::Same:
        return 5;
    case State::Unknown:
        return 6;
    case State::Managed:
        return 7;
    }
    return 8;
}
inline bool accepts(State state, int tab) {
    switch (tab) {
    case 0:
        return true;
    case 1:
        return comparable(state);
    case 2:
        return state == State::Newer;
    case 3:
        return state == State::Review;
    case 4:
        return state == State::Unknown;
    case 5:
        return state == State::Failed;
    case 6:
        return state == State::Managed;
    }
    return false;
}
struct Board {
    static constexpr int top = 117, step = 60;
    bool open = false, loaded = false, batch = false, background = false;
    std::set<S> picked, inspected;
    std::shared_ptr<Deployment> deployment;
    bool busy() const { return job || deployment; }
    bool stopping() const { return (job && job->cancel) || (deployment && deployment->cancel); }
    int updatable() const {
        int n = 0;
        for (auto &e : catalog.rows)
            if (eligible(e))
                ++n;
        return n;
    }
    int tab = 0, current = -1, scroll = 0;
    int count[7] = {}, completed = 0, total = 0;
    Catalog catalog;
    std::vector<int> visible;
    std::shared_ptr<Job> job;
    S error;
    Entry *selection() {
        return current < 0 || current >= (int)catalog.rows.size() ? nullptr : &catalog.rows[current];
    }
    int height(int h) const { return std::max(1, h - top - 34); }
    int maximum(int h) const { return std::max(0, int(visible.size()) * step - height(h)); }
    void reveal(int h) {
        auto it = std::find(visible.begin(), visible.end(), current);
        int y = int(it - visible.begin()) * step;
        scroll = std::clamp(std::max(std::min(scroll, y), y + step - height(h)), 0, maximum(h));
    }
    void move(int by, int h) {
        if (visible.empty())
            return;
        auto it = std::find(visible.begin(), visible.end(), current);
        current = visible[std::clamp(int(it - visible.begin()) + by, 0, int(visible.size()) - 1)];
        reveal(h);
    }
    void list(int h, bool focusFirst = false, bool jump = true) {
        visible.clear();
        std::fill(count, count + 7, 0);
        for (int i = 0; i < (int)catalog.rows.size(); ++i) {
            State s = catalog.rows[i].result.state;
            for (int k = 0; k < 7; ++k)
                count[k] += accepts(s, k);
            if (accepts(s, tab))
                visible.push_back(i);
        }
        if (!job)
            std::stable_sort(visible.begin(), visible.end(), [&](int i, int j) {
                return priority(catalog.rows[i].result.state) < priority(catalog.rows[j].result.state);
            });
        if (focusFirst || std::find(visible.begin(), visible.end(), current) == visible.end())
            current = visible.empty() ? -1 : visible.front();
        scroll = std::clamp(scroll, 0, maximum(h));
        if (jump)
            reveal(h);
    }
    void selectKey(const S &key, int h) {
        for (int i = 0; i < (int)catalog.rows.size(); ++i) {
            auto &e = catalog.rows[i];
            if (std::find(e.keys.begin(), e.keys.end(), key) != e.keys.end()) {
                current = i;
                if (!accepts(e.result.state, tab))
                    tab = 0;
                list(h);
                return;
            }
        }
    }
    void discard() {
        if (job)
            job->cancel = true;
        job.reset();
        loaded = false;
        picked.clear();
        inspected.clear();
        current = -1;
        scroll = tab = completed = total = 0;
        std::fill(count, count + 7, 0);
        visible.clear();
        catalog = {};
    }
    void build(const Library &db, const Settings &cfg, int h, bool cached = true) {
        discard();
        catalog.build(db, cfg);
        loadChecks(catalog, cached);
        loaded = true;
        list(h, true);
    }
    bool begin(HWND window, int h, bool all, bool startup = false) {
        if (busy())
            return false;
        auto next = std::make_shared<Job>();
        next->window = window;
        for (int i = 0; i < (int)catalog.rows.size(); ++i) {
            auto &e = catalog.rows[i];
            if ((all || current == i) && comparable(e.result.state) && e.src.valid() &&
                (!startup || !fresh(e.result, clockSeconds())))
                next->tasks.emplace_back(i, e);
        }
        if (next->tasks.empty())
            return false;
        auto ticket = new std::shared_ptr<Job>(next);
        HANDLE worker = CreateThread(nullptr, 0, Job::start, ticket, 0, nullptr);
        if (!worker) {
            delete ticket;
            return false;
        }
        CloseHandle(worker);
        job = next;
        background = startup;
        picked.clear();
        inspected.clear();
        batch = all;
        completed = 0;
        total = int(job->tasks.size());
        for (auto &task : job->tasks) {
            auto &r = catalog.rows[task.first].result;
            r = {};
            r.state = State::Checking;
        }
        if (!startup && (all || tab > 1))
            tab = 1;
        list(h, all && !startup);
        return true;
    }
    bool receive(int h, bool &saved) {
        if (!job)
            return false;
        Batch results;
        bool done = job->drain(results);
        for (auto &row : results) {
            catalog.rows[row.first].result = std::move(row.second);
            inspected.insert(catalog.rows[row.first].binding);
            ++completed;
        }
        if (done) {
            for (auto &e : catalog.rows)
                if (e.result.state == State::Checking)
                    e.result = problem(failure(-3));
            if (job->cancel)
                background = false;
            job.reset();
            saved = catalog.remember();
            saved = saveChecks(catalog) && saved;
        }
        list(h, done && batch && tab <= 1, done);
        return done;
    }
};
} // namespace SkillUpdates
