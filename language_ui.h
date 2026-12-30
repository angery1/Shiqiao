#pragma once

void View::startAI(S manual) {
    if (engine) {
        if (!manual.empty())
            flash(L"正在补全中文，请稍后再试");
        else
            rescanAI = true;
        return;
    }
    if (!cfg.localAI && manual.empty())
        return;
    queued.clear();
    std::vector<LocalModel::Request> batch;
    auto add = [&](const Skill &s) {
        if (s.sourceKey.empty())
            return;
        if (manual.empty()) {
            if (s.cached() || !s.canImprove || s.refined)
                return;
        } else if (s.key != manual)
            return;
        if (queued.insert(s.sourceKey).second)
            batch.push_back({s.sourceKey, inputText(s)});
    };
    if (sel())
        add(*sel());
    for (auto &s : db.all)
        if (s.change)
            add(s);
    for (auto &s : db.all)
        add(s);
    if (batch.empty())
        return;
    auto paths = LocalModel::locate();
    if (paths.server.empty()) {
        queued.clear();
        if (!manual.empty())
            flash(L"未检测到可用的本机 Gemma 3 1B");
        return;
    }
    forced = !manual.empty();
    aiSucceeded = false;
    engine = new LocalModel::Session;
    if (!engine->start(win, std::move(batch), std::move(paths))) {
        delete engine;
        engine = nullptr;
        queued.clear();
        if (forced)
            flash(L"未能启动本机模型，保留原有中文");
    }
    redraw();
}
void View::receiveAI() {
    if (!engine)
        return;
    std::vector<LocalModel::Response> ready;
    bool finished = engine->pop(ready);
    bool changed = false;
    S selected = sel() ? sel()->key : L"";
    for (auto &reply : ready) {
        queued.erase(reply.key);
        if (engine->cancelled.load() || !validTranslation(reply.result))
            continue;
        // A refresh may have changed or removed the source while inference was running.
        for (auto &s : db.all)
            if (s.sourceKey == reply.key) {

                refine(s, reply.result, cfg);
                db.cache.rows[s.sourceKey] = reply.result;
                changed = true;
                aiSucceeded = true;
            }
    }
    if (changed) {
        if (!db.cache.save())
            flash(L"中文结果未能保存，检查本机写入权限");
        if (modal || inRaw)
            applyLater = true;
        else {
            int prev = offset, oldInfo = infoY;
            rebuild(selected);
            offset = std::clamp(prev, 0, listMax());
            if (sel() && sel()->key == selected)
                infoY = oldInfo;
        }
    }
    if (finished) {
        bool failed = !queued.empty() || (forced && !aiSucceeded);
        bool stopped = engine->cancelled.load();
        if (WaitForSingleObject(engine->thread, 500) == WAIT_OBJECT_0)
            delete engine;
        engine = nullptr;
        queued.clear();
        if (forced && !stopped)
            flash(failed ? L"本机生成未完成，保留原有中文" : L"已更新中文说明");
        forced = false;
        if (rescanAI) {
            rescanAI = false;
            startAI();
        }
    }
    redraw();
}
void View::shutdownAI() {
    if (!engine)
        return;
    engine->stop();
    // Exit is bounded even if Windows is still verifying the local publisher.
    if (WaitForSingleObject(engine->thread, 100) == WAIT_OBJECT_0)
        delete engine;
    engine = nullptr;
}
void View::languageMenu() {
    auto s = sel();
    if (!s)
        return;
    S key = s->key;
    V menu = {L"修改中文名称…",      L"修改中文简介…", L"恢复默认名称和简介", L"", L"查看技能原文", L"",
              L"自动用本机 AI 补全", L"了解中文显示"};
    if (s->generated())
        menu.push_back(L"用本机 AI 重新生成");
    int option = pick(win, menu, cfg.localAI ? 6 : -1);
    if (!sel() || sel()->key != key)
        return;
    if (option == 0)
        setupInput(3);
    else if (option == 1)
        setupInput(4);
    else if (option == 2) {
        cfg.names.erase(key);
        cfg.summaries.erase(key);
        save();
        sel()->decorate(cfg);
        rebuild(key);
        flash(L"已恢复默认显示");
    } else if (option == 4)
        command(RAW);
    else if (option == 6) {
        cfg.localAI = !cfg.localAI;
        save();
        if (!cfg.localAI && engine) {
            rescanAI = false;
            engine->stop();
        }
        if (cfg.localAI)
            startAI();
        flash(cfg.localAI ? L"已启用本机 AI 补全" : L"仅使用离线规则，保留已有中文");
    } else if (option == 7) {
        S status = LocalModel::locate().server.empty() ? L"未发现兼容的本机模型，将使用内置规则。"
                                                       : L"已发现本机 Gemma 3 1B。";
        S msg =
            L"拾巧会根据名称和功能说明生成中文名、简介和用途分类。手动修改优先，原始指令和文件保持不变。\n\n"
            L"开启本机 AI 补全后，仅对需要补充的已安装技能按需使用本机 Ollama 随附的推理程序和已有的 Gemma 3 "
            L"1B。只处理功能摘要，完成或关闭窗口后释放。不会下载模型，也不会把技能上传到云端。\n\n"
            L"自动结果可能有误，可查看原文核对。关闭 AI 补全后仍会使用离线规则。\n\n" +
            status;
        MessageBoxW(win, msg.c_str(), L"拾巧    ·    中文显示", MB_OK);
    } else if (option == 8)
        startAI(key);
}
