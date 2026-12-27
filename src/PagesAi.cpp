#include "MainWindow.h"
#include "UiHelpers.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

// ==================================================================
//  AI 选择页面
// ==================================================================
QWidget* MainWindow::buildAiPage()
{
    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(0, 0, 6, 0);
    v->setSpacing(12);

    // ---- 为工具分配 AI ----
    auto* assign = Ui::card(content);
    auto* av = new QVBoxLayout(assign);
    av->setContentsMargins(20, 16, 20, 16);
    av->setSpacing(8);
    av->addWidget(Ui::label(QStringLiteral("为每个工具挑选 AI"), QStringLiteral("CardTitle"), assign));
    av->addWidget(Ui::wrapLabel(QStringLiteral("XCL AI 免 Key 体验：每天免费 3 问；更多请到爱发电购买卡密，把卡密填进下面 XCL AI 的 API Key（或在 https://xclmc.cn/ai 查询/合并积分）。皮肤与 Bug 默认就是它；模组工厂用 XCL AI 会生成本地模板的简易物品模组。想用 DeepSeek R1 写更自由的完整模组源码，再到下面填自己的 Key 并切换。"), QStringLiteral("MutedText"), assign));

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(14);
    grid->setVerticalSpacing(6);
    auto addCombo = [&](int col, const QString& title, QComboBox** out, const QString& hint) {
        grid->addWidget(Ui::label(title, QStringLiteral("FieldLabel"), assign), 0, col);
        *out = Ui::combo(assign);
        for (const QString& id : Ai::providerIds()) (*out)->addItem(Ai::providerLabel(id), id);
        grid->addWidget(*out, 1, col);
        grid->addWidget(Ui::label(hint, QStringLiteral("Hint"), assign), 2, col);
    };
    addCombo(0, QStringLiteral("🎨 皮肤工坊 AI"), &m_skinAiCombo, QStringLiteral("生成皮肤方案 · 推荐 XCL AI"));
    addCombo(1, QStringLiteral("🐞 Bug 猎手 AI"), &m_bugAiCombo, QStringLiteral("审查 XCL 源码 · 深度可换 R1"));
    addCombo(2, QStringLiteral("🏭 模组工厂 AI"), &m_modAiCombo, QStringLiteral("免 Key：XCL AI 简易物品；R1 完整源码"));
    for (int c = 0; c < 3; ++c) grid->setColumnStretch(c, 1);
    av->addLayout(grid);
    auto* btnRow = new QHBoxLayout;
    btnRow->setSpacing(8);
    auto* saveBtn = Ui::primary(QStringLiteral("保存 AI 配置"), assign, 135);
    auto* resetBtn = Ui::secondary(QStringLiteral("恢复默认分配"), assign);
    saveBtn->setFixedWidth(190);
    resetBtn->setFixedWidth(150);
    btnRow->addWidget(saveBtn);
    btnRow->addWidget(resetBtn);
    btnRow->addSpacing(6);
    m_aiStatus = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), assign);
    m_aiStatus->setVisible(false);
    btnRow->addWidget(m_aiStatus, 1);
    av->addLayout(btnRow);
    connect(saveBtn, &QPushButton::clicked, this, [this]() { saveAiUi(true); });
    connect(resetBtn, &QPushButton::clicked, this, [this]() {
        m_skinAiCombo->setCurrentIndex(qMax(0, m_skinAiCombo->findData(QStringLiteral("xcl"))));
        m_bugAiCombo->setCurrentIndex(qMax(0, m_bugAiCombo->findData(QStringLiteral("xcl"))));
        m_modAiCombo->setCurrentIndex(qMax(0, m_modAiCombo->findData(QStringLiteral("xcl"))));
        saveAiUi(true);
    });
    v->addWidget(assign);

    // 显示 key
    auto* showRow = new QHBoxLayout;
    showRow->setContentsMargins(4, 0, 4, 0);
    m_showKeys = new QCheckBox(QStringLiteral("显示 API Key（仅在这台电脑上显示）"), content);
    showRow->addWidget(m_showKeys);
    showRow->addStretch(1);
    v->addLayout(showRow);

    auto addProviderCard = [&](const QString& title, const QString& badge, const QString& desc,
                               const QString& baseUrl, const QString& model, const QString& key,
                               QLineEdit** baseEdit, QLineEdit** modelEdit, QLineEdit** keyEdit,
                               const QString& testText, QPushButton** testBtn, QLabel** testStatus,
                               const QString& tip) {
        auto* card = Ui::card(content);
        auto* cv = new QVBoxLayout(card);
        cv->setContentsMargins(20, 14, 20, 14);
        cv->setSpacing(6);
        auto* head = new QHBoxLayout;
        head->addWidget(Ui::label(title, QStringLiteral("CardTitle"), card));
        if (!badge.isEmpty()) {
            auto* b = Ui::label(badge, QStringLiteral("ProviderChip"), card);
            head->addWidget(b);
        }
        head->addStretch(1);
        cv->addLayout(head);
        if (!desc.isEmpty()) cv->addWidget(Ui::wrapLabel(desc, QStringLiteral("MutedText"), card));
        auto* fields = new QGridLayout;
        fields->setHorizontalSpacing(12);
        fields->setVerticalSpacing(4);
        auto addField = [&](int col, const QString& label, const QString& placeholder, const QString& value,
                            bool secret, QLineEdit** out, int stretch) {
            fields->addWidget(Ui::label(label, QStringLiteral("FieldLabel"), card), 0, col);
            auto* e = Ui::lineEdit(placeholder, card);
            e->setText(value);
            if (secret) e->setEchoMode(QLineEdit::Password);
            fields->addWidget(e, 1, col);
            fields->setColumnStretch(col, stretch);
            if (out) *out = e;
            else e->setEnabled(false);
        };
        addField(0, QStringLiteral("服务地址"), QStringLiteral("https://..."), baseUrl, false, baseEdit, 3);
        addField(1, QStringLiteral("模型名"), QStringLiteral("model"), model, false, modelEdit, 2);
        addField(2, QStringLiteral("API Key"), QStringLiteral("sk-..."), key, true, keyEdit, 2);
        cv->addLayout(fields);
        auto* tr = new QHBoxLayout;
        tr->setSpacing(8);
        auto* tb = Ui::secondary(testText, card);
        *testBtn = tb;
        *testStatus = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), card);
        (*testStatus)->setVisible(false);
        tr->addWidget(tb);
        tr->addWidget(*testStatus, 1);
        cv->addLayout(tr);
        if (!tip.isEmpty()) cv->addWidget(Ui::wrapLabel(tip, QStringLiteral("Hint"), card));
        return card;
    };

    const Ai::Config cfg = Ai::loadConfig();
    v->addWidget(addProviderCard(
        QStringLiteral("XCL AI（云端）"), QStringLiteral("DeepSeek-V4.1-Flash · 在线免 Key"),
        QStringLiteral("与 XCL 小助手同源：云端 DeepSeek-V4.1-Flash + XCL 系统提示词 + 313 条官方问答 RAG + 护栏。任何联网电脑都能用，无需独显；不填卡密每天免费 3 问，填卡密后按积分使用（1 积分 = 1000 加权 token；小助手约 2–4 分/问、皮肤/模组约 1 分、Bug 约 10–20 分）。"),
        cfg.xclBase, cfg.xclModel, cfg.xclKey,
        &m_xclBaseEdit, &m_xclModelEdit, &m_xclKeyEdit,
        QStringLiteral("测试 XCL AI"), &m_xclTestBtn, &m_xclTestStatus,
        QStringLiteral("默认地址 https://xclmc.cn/api/ai/v1，模型 xcl-assistant；API Key 填爱发电购买的 XCL AI 卡密，留空每天免费 3 问。积分/购买/查询：https://xclmc.cn/ai 。想用本机 7B 可把地址改回 http://127.0.0.1:8080/v1。")));
    v->addWidget(addProviderCard(
        QStringLiteral("DeepSeek"), QStringLiteral("R1 = deepseek-reasoner · V3 = deepseek-chat"),
        QStringLiteral("可选：想用 DeepSeek R1 写完整模组 / 深度 Bug 审查时，到 platform.deepseek.com 申请 API Key 填这里；不填也能用 XCL AI（免费 3 问/天，更多请买 XCL AI 卡密）。Key 只保存在本机，不经过 XCL work 服务器；R1 / V3 共用这里的地址和 Key。"),
        cfg.dsBase, QStringLiteral("deepseek-reasoner / deepseek-chat"), cfg.dsKey,
        &m_dsBaseEdit, nullptr, &m_dsKeyEdit,
        QStringLiteral("测试 DeepSeek R1"), &m_dsTestBtn, &m_dsTestStatus,
        QStringLiteral("服务地址默认 https://api.deepseek.com（也可填 https://api.deepseek.com/v1）；DeepSeek 账户余额不足会返回 402，需要到开放平台充值。")));
    v->addWidget(addProviderCard(
        QStringLiteral("自定义 AI"), QStringLiteral("OpenAI 兼容 · 任意网关 / 本地模型"),
        QStringLiteral("任何兼容 OpenAI Chat Completions（支持 SSE stream）的服务：本地 vLLM / Ollama / 其他网关。填服务地址 + 模型名 + 可选 API Key。"),
        cfg.customBase, cfg.customModel, cfg.customKey,
        &m_customBaseEdit, &m_customModelEdit, &m_customKeyEdit,
        QStringLiteral("测试自定义 AI"), &m_customTestBtn, &m_customTestStatus,
        QStringLiteral("服务地址可写 http://host:port/v1 或完整 .../chat/completions。")));

    v->addStretch(1);

    // ---- 事件 / 测试客户端 ----
    m_testClient = new AiClient(this);
    connect(m_testClient, &AiClient::started, this, []() {});
    connect(m_testClient, &AiClient::finished, this, [this](const QString& content, const QString& reasoning) {
        const QString pid = m_testingProvider;
        QLabel* st = nullptr;
        QPushButton* btn = nullptr;
        if (pid == QLatin1String("xcl")) { st = m_xclTestStatus; btn = m_xclTestBtn; }
        else if (pid == QLatin1String("ds-r1")) { st = m_dsTestStatus; btn = m_dsTestBtn; }
        else if (pid == QLatin1String("custom")) { st = m_customTestStatus; btn = m_customTestBtn; }
        if (btn) btn->setEnabled(true);
        m_testingProvider.clear();
        if (st) {
            QString snippet = content.trimmed().simplified();
            if (snippet.isEmpty()) snippet = reasoning.trimmed().simplified().left(60);
            if (snippet.size() > 70) snippet = snippet.left(70) + QStringLiteral("…");
            Ui::setStatus(st, QStringLiteral("✓ 连接成功 · 模型回复：%1").arg(snippet), 2);
        }
    });
    connect(m_testClient, &AiClient::failed, this, [this](const QString& msg, const QString&) {
        const QString pid = m_testingProvider;
        QLabel* st = nullptr;
        QPushButton* btn = nullptr;
        if (pid == QLatin1String("xcl")) { st = m_xclTestStatus; btn = m_xclTestBtn; }
        else if (pid == QLatin1String("ds-r1")) { st = m_dsTestStatus; btn = m_dsTestBtn; }
        else if (pid == QLatin1String("custom")) { st = m_customTestStatus; btn = m_customTestBtn; }
        if (btn) btn->setEnabled(true);
        m_testingProvider.clear();
        if (st) Ui::setStatus(st, QStringLiteral("✗ ") + msg, 1);
    });
    connect(m_xclTestBtn, &QPushButton::clicked, this, [this]() { testProvider(QStringLiteral("xcl"), m_xclTestStatus, m_xclTestBtn); });
    connect(m_dsTestBtn, &QPushButton::clicked, this, [this]() { testProvider(QStringLiteral("ds-r1"), m_dsTestStatus, m_dsTestBtn); });
    connect(m_customTestBtn, &QPushButton::clicked, this, [this]() { testProvider(QStringLiteral("custom"), m_customTestStatus, m_customTestBtn); });
    connect(m_showKeys, &QCheckBox::toggled, this, [this](bool on) {
        const QLineEdit::EchoMode mode = on ? QLineEdit::Normal : QLineEdit::Password;
        if (m_xclKeyEdit) m_xclKeyEdit->setEchoMode(mode);
        if (m_dsKeyEdit) m_dsKeyEdit->setEchoMode(mode);
        if (m_customKeyEdit) m_customKeyEdit->setEchoMode(mode);
    });
    connect(m_skinAiCombo, &QComboBox::currentIndexChanged, this, [this]() { updateProviderChipForCurrentPage(); });
    connect(m_bugAiCombo, &QComboBox::currentIndexChanged, this, [this]() { updateProviderChipForCurrentPage(); });
    connect(m_modAiCombo, &QComboBox::currentIndexChanged, this, [this]() { updateProviderChipForCurrentPage(); });

    loadAiUi();
    return Ui::scrollPage(content);
}

void MainWindow::loadAiUi()
{
    if (!m_skinAiCombo) return;
    const Ai::Config c = Ai::loadConfig();
    auto setCombo = [](QComboBox* cb, const QString& id) {
        const int i = cb->findData(id);
        cb->setCurrentIndex(i >= 0 ? i : 0);
    };
    setCombo(m_skinAiCombo, c.skinProvider);
    setCombo(m_bugAiCombo, c.bugProvider);
    setCombo(m_modAiCombo, c.modProvider);
    if (m_xclBaseEdit) m_xclBaseEdit->setText(c.xclBase);
    if (m_xclModelEdit) m_xclModelEdit->setText(c.xclModel);
    if (m_xclKeyEdit) m_xclKeyEdit->setText(c.xclKey);
    if (m_dsBaseEdit) m_dsBaseEdit->setText(c.dsBase);
    if (m_dsKeyEdit) m_dsKeyEdit->setText(c.dsKey);
    if (m_customBaseEdit) m_customBaseEdit->setText(c.customBase);
    if (m_customModelEdit) m_customModelEdit->setText(c.customModel);
    if (m_customKeyEdit) m_customKeyEdit->setText(c.customKey);
    if (m_showKeys) m_showKeys->setChecked(false);
    Ui::setStatus(m_xclTestStatus, QString());
    Ui::setStatus(m_dsTestStatus, QString());
    Ui::setStatus(m_customTestStatus, QString());
    if (m_xclTestBtn) m_xclTestBtn->setEnabled(true);
    if (m_dsTestBtn) m_dsTestBtn->setEnabled(true);
    if (m_customTestBtn) m_customTestBtn->setEnabled(true);
    if (m_testClient && m_testClient->busy()) { m_testingProvider.clear(); m_testClient->cancel(); }
    updateProviderChipForCurrentPage();
}

Ai::Config MainWindow::collectAiUi() const
{
    Ai::Config c;
    if (m_skinAiCombo) c.skinProvider = m_skinAiCombo->currentData().toString();
    if (m_bugAiCombo) c.bugProvider = m_bugAiCombo->currentData().toString();
    if (m_modAiCombo) c.modProvider = m_modAiCombo->currentData().toString();
    auto val = [](QLineEdit* e, const QString& def) {
        if (!e) return def;
        const QString t = e->text().trimmed();
        return t.isEmpty() ? def : t;
    };
    c.xclBase = val(m_xclBaseEdit, QStringLiteral("https://xclmc.cn/api/ai/v1"));
    c.xclModel = val(m_xclModelEdit, QStringLiteral("xcl-assistant"));
    c.xclKey = m_xclKeyEdit ? m_xclKeyEdit->text().trimmed() : QString();
    c.dsBase = val(m_dsBaseEdit, QStringLiteral("https://api.deepseek.com"));
    c.dsKey = m_dsKeyEdit ? m_dsKeyEdit->text().trimmed() : QString();
    c.customBase = val(m_customBaseEdit, QStringLiteral("http://127.0.0.1:8080/v1"));
    c.customModel = val(m_customModelEdit, QStringLiteral("xcl-assistant"));
    c.customKey = m_customKeyEdit ? m_customKeyEdit->text().trimmed() : QString();
    return c;
}

void MainWindow::saveAiUi(bool toast)
{
    const Ai::Config c = collectAiUi();
    Ai::saveConfig(c);
    refreshProviderChips();
    if (m_setAiSummary) {
        m_setAiSummary->setText(QStringLiteral("皮肤 → %1　·　Bug → %2　·　模组 → %3\nDeepSeek API Key：%4")
            .arg(Ai::providerLabel(c.skinProvider), Ai::providerLabel(c.bugProvider), Ai::providerLabel(c.modProvider),
                 c.dsKey.trimmed().isEmpty() ? QStringLiteral("未配置") : QStringLiteral("已配置（保存在本机）")));
    }
    if (toast) {
        Ui::setStatus(m_aiStatus, QStringLiteral("✓ 已保存：皮肤 → %1　·　Bug → %2　·　模组 → %3")
                          .arg(Ai::providerLabel(c.skinProvider), Ai::providerLabel(c.bugProvider), Ai::providerLabel(c.modProvider)), 2);
    }
}

void MainWindow::testProvider(const QString& providerId, QLabel* status, QPushButton* btn)
{
    if (!m_testClient) return;
    if (m_testClient->busy()) {
        Ui::setStatus(status, QStringLiteral("另一个连接测试还在进行中，请稍等几秒…"), 0);
        return;
    }
    const Ai::Config c = collectAiUi();
    const Ai::ProviderConfig pc = Ai::resolveProvider(c, providerId);
    const bool needsKey = (providerId == QLatin1String("ds-r1") || providerId == QLatin1String("ds-v3"));
    if (needsKey && pc.apiKey.trimmed().isEmpty()) {
        Ui::setStatus(status, QStringLiteral("请先填写 DeepSeek API Key，再测试连接。"), 1);
        return;
    }
    if (providerId == QLatin1String("xcl") && pc.baseUrl.contains(QStringLiteral("127.0.0.1:8080"))) {
        // 本地服务没启动时也会走统一错误文案提醒
    }
    QString err;
    m_testingProvider = providerId;
    if (btn) btn->setEnabled(false);
    Ui::setStatus(status, QStringLiteral("正在测试 %1…（首次启动本地模型可能要十几秒）").arg(Ai::providerLabel(providerId)), 0);
    if (!m_testClient->send(pc, QString(), QStringLiteral("只回复两个字：OK"), 64, 0.0, true, &err)) {
        if (btn) btn->setEnabled(true);
        m_testingProvider.clear();
        Ui::setStatus(status, QStringLiteral("✗ ") + err, 1);
    }
}
