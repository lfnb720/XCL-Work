#include "MainWindow.h"
#include "AuthStore.h"
#include "UiHelpers.h"

#include <QDir>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTextEdit>
#include <QVBoxLayout>

static QString defaultModOutDir()
{
    QSettings st(AuthStore::settingsFile(), QSettings::IniFormat);
    const QString saved = st.value(QStringLiteral("work/mod/outDir")).toString();
    if (!saved.trimmed().isEmpty()) return saved;
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/XCL work/mod-factory");
}

QWidget* MainWindow::buildModPage()
{
    auto* content = new QWidget;
    auto* root = new QHBoxLayout(content);
    root->setContentsMargins(0, 0, 6, 0);
    root->setSpacing(14);

    // ================= 左：模组订单 =================
    auto* formCard = Ui::card(content);
    formCard->setMinimumWidth(410);
    formCard->setMaximumWidth(460);
    auto* fv = new QVBoxLayout(formCard);
    fv->setContentsMargins(20, 16, 20, 16);
    fv->setSpacing(6);

    auto* head = new QHBoxLayout;
    head->addWidget(Ui::label(QStringLiteral("🏭 模组订单"), QStringLiteral("CardTitle"), formCard));
    head->addStretch(1);
    head->addWidget(Ui::label(QStringLiteral("Fabric 1.20.1 · Java 17"), QStringLiteral("ProviderChip"), formCard));
    fv->addLayout(head);
    fv->addWidget(Ui::wrapLabel(QStringLiteral("不用填 Key：XCL AI（本地）可生成简易物品模组（物品 + 右键效果 + 合成配方）；换 DeepSeek R1 可写更自由的完整源码。XCL work 自动补齐 Gradle / Fabric 工程与 wrapper，写进你指定的目录。"), QStringLiteral("MutedText"), formCard));

    fv->addWidget(Ui::label(QStringLiteral("模组名称"), QStringLiteral("FieldLabel"), formCard));
    m_modName = Ui::lineEdit(QStringLiteral("例如：星辉法杖"), formCard);
    m_modName->setMinimumHeight(36);
    fv->addWidget(m_modName);

    fv->addWidget(Ui::label(QStringLiteral("Mod ID（小写字母 / 数字 / 下划线）"), QStringLiteral("FieldLabel"), formCard));
    m_modId = Ui::lineEdit(QStringLiteral("例如：star_wand"), formCard);
    m_modId->setMinimumHeight(36);
    fv->addWidget(m_modId);
    fv->addWidget(Ui::label(QStringLiteral("由名称自动生成，可手动修改；也会作为输出目录里的子文件夹名。"), QStringLiteral("Hint"), formCard));

    fv->addWidget(Ui::label(QStringLiteral("模组玩法 / 想法"), QStringLiteral("FieldLabel"), formCard));
    m_modIdea = Ui::textEdit(QStringLiteral("例如：\n做一个「星辉法杖」物品：\n· 右键蓄力后向前发射星辉火球（伤害 + 粒子，不破坏方块）；\n· 消耗 5 点经验；\n· 潜行右键获得 10 秒夜视；\n· 用 1 颗下界之星 + 2 根木棍合成。"), 128, formCard);
    m_modIdea->setFixedHeight(116);
    fv->addWidget(m_modIdea);
    fv->addWidget(Ui::wrapLabel(QStringLiteral("写得越具体、玩法越小越好；R1 会用 1.20.1 Fabric API 实现（物品 / 命令 / 事件 / 简单玩法）。"), QStringLiteral("Hint"), formCard));

    fv->addWidget(Ui::label(QStringLiteral("输出目录（工程放在 <输出目录>/<Mod ID>/）"), QStringLiteral("FieldLabel"), formCard));
    auto* outRow = new QHBoxLayout;
    outRow->setSpacing(6);
    m_modOut = Ui::lineEdit(QStringLiteral("选择保存模组工程的目录"), formCard);
    m_modOut->setText(QDir::toNativeSeparators(defaultModOutDir()));
    m_modBrowseBtn = Ui::mini(QStringLiteral("浏览…"), formCard);
    m_modBrowseBtn->setMinimumHeight(34);
    outRow->addWidget(m_modOut, 1);
    outRow->addWidget(m_modBrowseBtn);
    fv->addLayout(outRow);
    fv->addWidget(Ui::wrapLabel(QStringLiteral("放在你指定的目录里；同名的旧模组工程会先询问是否覆盖。"), QStringLiteral("Hint"), formCard));

    auto* provRow = new QHBoxLayout;
    m_modProviderChip = Ui::label(QStringLiteral("使用 AI：XCL AI（云端）"), QStringLiteral("ProviderChip"), formCard);
    provRow->addWidget(m_modProviderChip);
    provRow->addStretch(1);
    auto* changeAi = Ui::link(QStringLiteral("换 AI →"), formCard);
    provRow->addWidget(changeAi);
    fv->addLayout(provRow);
    connect(changeAi, &QPushButton::clicked, this, [this]() { switchPage(1); });

    auto* runRow = new QHBoxLayout;
    runRow->setSpacing(8);
    m_modRunBtn = Ui::primary(QStringLiteral("⚡ 一键制作模组"), formCard, 166);
    m_modStopBtn = Ui::button(QStringLiteral("停止"), QStringLiteral("StopBtn"), formCard);
    m_modStopBtn->setMinimumHeight(38);
    m_modStopBtn->setEnabled(false);
    runRow->addWidget(m_modRunBtn);
    runRow->addWidget(m_modStopBtn);
    runRow->addStretch(1);
    fv->addLayout(runRow);

    auto* offRow = new QHBoxLayout;
    m_modOfflineBtn = Ui::secondary(QStringLiteral("本地模板生成（不调用 AI，无需 Key）"), formCard);
    m_modOfflineBtn->setToolTip(QStringLiteral("按你写的想法，用本地规则生成一个可编译的简易物品模组（物品 + 右键效果 + 合成配方），不调用任何 AI。"));
    offRow->addWidget(m_modOfflineBtn);
    offRow->addStretch(1);
    fv->addLayout(offRow);

    m_modStatus = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), formCard);
    m_modStatus->setVisible(false);
    fv->addWidget(m_modStatus);

    auto* hint = Ui::wrapLabel(QStringLiteral("· XCL AI / 本地模板（不用 Key）：简易物品模组 —— 物品名 + 右键状态效果 + 合成配方，约 10–20 秒生成。\n· DeepSeek R1（需 Key）：自由写完整 Java 源码，1–5 分钟，期间显示思考进度；可随时停止。\n· 生成的 Java 源码由 AI 或本地模板编写，发布前请人工复核并用 JDK 17/21 构建测试；首版固定 Fabric 1.20.1。"), QStringLiteral("Hint"), formCard);
    hint->setStyleSheet(QStringLiteral("font-size:11px; line-height:17px;"));
    fv->addWidget(hint);
    root->addWidget(formCard, 0);

    // ================= 右：生成结果 =================
    auto* resultCard = Ui::card(content);
    auto* rv = new QVBoxLayout(resultCard);
    rv->setContentsMargins(18, 14, 18, 14);
    rv->setSpacing(8);
    auto* rhead = new QHBoxLayout;
    rhead->addWidget(Ui::label(QStringLiteral("生成结果"), QStringLiteral("CardTitle"), resultCard));
    rhead->addStretch(1);
    rhead->addWidget(Ui::label(QStringLiteral("Fabric 1.20.1 · 完整工程 + Gradle wrapper"), QStringLiteral("ProviderChip"), resultCard));
    rv->addLayout(rhead);

    // 空状态
    m_modEmptyBox = new QWidget(resultCard);
    auto* ev = new QVBoxLayout(m_modEmptyBox);
    ev->setContentsMargins(12, 8, 12, 8);
    ev->setSpacing(8);
    ev->addStretch(1);
    auto* big = Ui::label(QStringLiteral("🏭"), QStringLiteral("BigEmoji"), m_modEmptyBox);
    big->setAlignment(Qt::AlignCenter);
    ev->addWidget(big);
    m_modEmptyHint = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), m_modEmptyBox);
    m_modEmptyHint->setTextFormat(Qt::RichText);
    m_modEmptyHint->setAlignment(Qt::AlignCenter);
    m_modEmptyHint->setText(QStringLiteral(
        "<div style='line-height:22px'>"
        "<span style='font-size:16px;font-weight:700;color:#1e2130'>等待模组订单</span><br>"
        "<span style='color:#7c8394;font-size:12px'>不用填 Key：XCL AI 会设计一个简易物品模组（物品 + 右键效果 + 合成配方），再由本地模板写出 Fabric 1.20.1 工程；填了 DeepSeek Key 并选 R1 可写更自由的完整源码。</span><br><br>"
        "<span style='color:#555b6e;font-size:12px'>① 填模组名称 / Mod ID / 玩法想法　② 选输出目录　③ 点「一键制作模组」<br>"
        "④ XCL work 补齐 build.gradle / fabric.mod.json / gradlew → 写入目录<br>"
        "⑤ 用 JDK 17 运行 <b>gradlew.bat build</b> 得到 jar，放入 XCL 的 mods 目录</span>"
        "</div>"));
    ev->addWidget(m_modEmptyHint);
    auto* warn = Ui::card(m_modEmptyBox, QStringLiteral("WarnBanner"));
    warn->setMaximumWidth(640);
    auto* wl = new QVBoxLayout(warn);
    wl->setContentsMargins(14, 10, 14, 10);
    auto* wt = Ui::wrapLabel(QStringLiteral("提示：首版模组工厂固定 Fabric 1.20.1 / Java 17 模板（Loom 1.9.2，Gradle 8.11.1 wrapper，国内镜像 + 官方 SHA-256）。XCL AI / 本地模板模式保证输出可编译的简易物品模组；R1 自由写代码可能仍需少量修正。构建需要 JDK 17 或 21（设 JAVA_HOME，Java 27 不行）与网络下载依赖。"), QStringLiteral("WarnText"), warn);
    wl->addWidget(wt);
    ev->addWidget(warn, 0, Qt::AlignHCenter);
    ev->addStretch(1);
    rv->addWidget(m_modEmptyBox, 1);

    // 结果区
    m_modResultBox = new QWidget(resultCard);
    auto* resv = new QVBoxLayout(m_modResultBox);
    resv->setContentsMargins(0, 0, 0, 0);
    resv->setSpacing(8);
    m_modSummary = Ui::wrapLabel(QString(), QStringLiteral("CardTitle"), m_modResultBox);
    m_modSummary->setTextFormat(Qt::PlainText);
    m_modSummary->setStyleSheet(QStringLiteral("font-size:14px; line-height:20px;"));
    resv->addWidget(m_modSummary);
    m_modPath = Ui::wrapLabel(QString(), QStringLiteral("InfoText"), m_modResultBox);
    m_modPath->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_modPath->setStyleSheet(QStringLiteral("color:#5646c9; background:#f3f1ff; border:1px solid #e2ddff; border-radius:9px; padding:7px 10px; font-size:12px;"));
    resv->addWidget(m_modPath);
    auto* buildHint = Ui::wrapLabel(QStringLiteral("构建方法：把 JAVA_HOME 指到 JDK 17 或 21，在工程目录运行 gradlew.bat build；首次会下载 Gradle / Fabric 依赖（已配置腾讯镜像 + SHA-256）。成功后 jar 在 build/libs/，复制到 XCL 的 mods 目录（或游戏目录的 mods）即可。"), QStringLiteral("MutedText"), m_modResultBox);
    buildHint->setStyleSheet(QStringLiteral("font-size:11px; line-height:17px;"));
    resv->addWidget(buildHint);
    m_modFiles = new QListWidget(m_modResultBox);
    m_modFiles->setMinimumHeight(270);
    m_modFiles->setSelectionMode(QAbstractItemView::SingleSelection);
    resv->addWidget(m_modFiles, 1);
    auto* actions = new QHBoxLayout;
    actions->setSpacing(8);
    m_modOpenBtn = Ui::secondary(QStringLiteral("打开项目文件夹"), m_modResultBox);
    m_modCopyBtn = Ui::secondary(QStringLiteral("复制构建命令"), m_modResultBox);
    actions->addWidget(m_modOpenBtn);
    actions->addWidget(m_modCopyBtn);
    actions->addStretch(1);
    resv->addLayout(actions);
    m_modResultBox->setVisible(false);
    rv->addWidget(m_modResultBox, 1);
    root->addWidget(resultCard, 1);

    // ---- 事件 ----
    connect(m_modName, &QLineEdit::textEdited, this, [this](const QString&) { onModNameEdited(); });
    connect(m_modBrowseBtn, &QPushButton::clicked, this, &MainWindow::onModBrowse);
    connect(m_modRunBtn, &FluidButton::clicked, this, [this]() { onModRun(false); });
    connect(m_modOfflineBtn, &QPushButton::clicked, this, [this]() { onModRun(true); });
    connect(m_modStopBtn, &QPushButton::clicked, this, &MainWindow::onModStop);
    connect(m_modOpenBtn, &QPushButton::clicked, this, [this]() {
        if (m_modProjectDir.isEmpty()) return;
        openFolder(m_modProjectDir);
    });
    connect(m_modCopyBtn, &QPushButton::clicked, this, [this]() {
        if (m_modProjectDir.isEmpty()) return;
        const QString cmd = QStringLiteral("cd /d \"%1\" && gradlew.bat build").arg(QDir::toNativeSeparators(m_modProjectDir));
        copyText(cmd, m_modStatus, QStringLiteral("✓ 已复制构建命令：%1").arg(cmd));
    });

    m_modClient = new AiClient(this);
    connect(m_modClient, &AiClient::reasoningDelta, this, [this](const QString& chunk) {
        if (!m_modBusy) return;
        m_modReason += chunk;
        const QString who = m_modSpecMode ? QStringLiteral("XCL AI") : QStringLiteral("DeepSeek R1");
        const QString s = QStringLiteral("%1 正在思考… 已思考 %2 字").arg(who).arg(m_modReason.size());
        Ui::setStatus(m_modStatus, s, 0);
        if (m_modEmptyHint) m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>🧠 %1 正在思考模组设计…</span><br><span style='color:#7c8394;font-size:12px'>%2</span></div>").arg(who, s));
    });
    connect(m_modClient, &AiClient::contentDelta, this, [this](const QString& chunk) {
        if (!m_modBusy) return;
        m_modAccum += chunk;
        const QString who = m_modSpecMode ? QStringLiteral("XCL AI 正在生成模组设计") : QStringLiteral("DeepSeek R1 正在写模组源码");
        const QString s = QStringLiteral("%1… 已输出 %2 字").arg(who).arg(m_modAccum.size());
        Ui::setStatus(m_modStatus, s, 0);
        if (m_modEmptyHint) m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>📦 正在生成 Fabric 工程…</span><br><span style='color:#7c8394;font-size:12px'>%1</span><br><span style='color:#9a9fb0;font-size:11px'>（已思考 %2 字）</span></div>").arg(s).arg(m_modReason.size()));
    });
    connect(m_modClient, &AiClient::finished, this, [this](const QString& content, const QString& reasoning) {
        m_modAccum = content;
        m_modReason = reasoning;
        onModFinished(content, reasoning);
    });
    connect(m_modClient, &AiClient::failed, this, [this](const QString& msg, const QString&) { onModFailed(msg); });

    return Ui::scrollPage(content);
}

void MainWindow::onModNameEdited()
{
    if (!m_modName || !m_modId) return;
    const QString autoId = ModFactory::makeModId(m_modName->text());
    const QString cur = m_modId->text().trimmed();
    if (cur.isEmpty() || cur == m_lastAutoId) {
        m_modId->setText(autoId);
        m_lastAutoId = autoId;
    }
}

void MainWindow::onModBrowse()
{
    const QString start = m_modOut && !m_modOut->text().trimmed().isEmpty() ? m_modOut->text().trimmed() : defaultModOutDir();
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择模组输出目录"), start);
    if (dir.isEmpty()) return;
    m_modOut->setText(QDir::toNativeSeparators(dir));
    QSettings st(AuthStore::settingsFile(), QSettings::IniFormat);
    st.setValue(QStringLiteral("work/mod/outDir"), dir);
    st.sync();
}

void MainWindow::onModRun(bool offline)
{
    if (m_modBusy) return;
    const QString name = m_modName->text().trimmed();
    if (name.isEmpty()) {
        Ui::setStatus(m_modStatus, QStringLiteral("先给模组起个名字，例如「星辉法杖」。"), 1);
        m_modName->setFocus();
        return;
    }
    QString id = m_modId->text().trimmed().toLower();
    if (id.isEmpty()) id = ModFactory::makeModId(name);
    if (!QRegularExpression(QStringLiteral("^[a-z][a-z0-9_]{1,31}$")).match(id).hasMatch()) {
        Ui::setStatus(m_modStatus, QStringLiteral("Mod ID 需要 2–32 位、以小写字母开头，只能包含小写字母 / 数字 / 下划线（例如 star_wand）。"), 1);
        m_modId->setFocus();
        return;
    }
    m_modId->setText(id);
    const QString idea = m_modIdea->toPlainText().trimmed();
    if (idea.isEmpty()) {
        Ui::setStatus(m_modStatus, QStringLiteral("写一点模组玩法想法吧 — 例如要做什么物品、怎么触发、有什么效果。"), 1);
        m_modIdea->setFocus();
        return;
    }
    QString outDir = m_modOut->text().trimmed();
    if (outDir.isEmpty()) outDir = defaultModOutDir();
    outDir = QDir::cleanPath(outDir);
    {
        QSettings st(AuthStore::settingsFile(), QSettings::IniFormat);
        st.setValue(QStringLiteral("work/mod/outDir"), outDir);
        st.sync();
    }
    m_modRequest = ModFactory::makeRequest(name, idea);
    m_modRequest.modId = id;
    m_modRequest.packageName = ModFactory::makePackage(id);
    m_modRequest.mainClass = ModFactory::makeMainClass(id);
    m_modRequest.mavenGroup = QStringLiteral("com.xclwork");
    m_modRequest.description = idea;
    m_modRequest.modVersion = QStringLiteral("1.0.0");
    m_modRequest.mcVersion = QStringLiteral("1.20.1");

    const QString targetDir = QDir(outDir).filePath(id);
    if (QDir(targetDir).exists()) {
        const auto ans = QMessageBox::question(this, QStringLiteral("覆盖已有模组工程？"),
            QStringLiteral("目标文件夹已存在：\n%1\n\n继续会删除并覆盖这个目录里的同名模组工程。").arg(QDir::toNativeSeparators(targetDir)),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
        if (ans != QMessageBox::Yes) return;
    }
    QDir().mkpath(outDir);

    if (offline) {
        const ModFactory::Generated gen = ModFactory::offlineTemplate(m_modRequest);
        finishModProject(gen, true, QStringLiteral("本地模板 · 无需 Key"));
        return;
    }

    const Ai::Config c = Ai::loadConfig();
    const Ai::ProviderConfig pc = Ai::resolveProvider(c, c.modProvider);
    const bool dsProvider = (c.modProvider == QLatin1String("ds-r1") || c.modProvider == QLatin1String("ds-v3"));
    const bool hasDsKey = !c.dsKey.trimmed().isEmpty();
    m_modSpecMode = !dsProvider || !hasDsKey;

    if (m_modSpecMode) {
        // 无 Key 模式：XCL AI（或自定义网关）只设计一个很小的物品方案 JSON，本地模板生成可编译模组。
        // 若选了 DeepSeek 但没填 Key，自动改用本机 XCL AI，不卡在要 Key。
        const Ai::ProviderConfig specPc = (dsProvider && !hasDsKey) ? Ai::resolveProvider(c, QStringLiteral("xcl")) : pc;
        const QString aiName = (dsProvider && !hasDsKey) ? QStringLiteral("XCL AI") : Ai::providerLabel(c.modProvider);
        m_modBusy = true;
        m_modStopped = false;
        m_modAccum.clear();
        m_modReason.clear();
        m_modHasResult = false;
        m_modGenerated = {};
        m_modProjectDir.clear();
        m_modRunBtn->setEnabled(false);
        m_modOfflineBtn->setEnabled(false);
        m_modStopBtn->setEnabled(true);
        m_modEmptyBox->setVisible(true);
        m_modResultBox->setVisible(false);
        m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>🧠 %1 正在设计简易物品模组…</span><br><span style='color:#7c8394;font-size:12px'>物品名 / 右键效果 / 时长 / 提示语 / 合成配方（无需 API Key，约 10–20 秒；失败会自动用本地模板兜底）</span></div>").arg(aiName));
        Ui::setStatus(m_modStatus, QStringLiteral("正在请 %1 设计「%2」的简易物品模组…%3")
                          .arg(aiName, name, (dsProvider && !hasDsKey) ? QStringLiteral("（未填 DeepSeek Key → 自动用 XCL AI）") : QString()), 0);
        QString err;
        if (!m_modClient->send(specPc, ModFactory::specSystemPrompt(), ModFactory::specUserPrompt(m_modRequest), 256, 0.2, true, &err, 90000)) {
            m_modBusy = false;
            m_modRunBtn->setEnabled(true);
            m_modOfflineBtn->setEnabled(true);
            m_modStopBtn->setEnabled(false);
            const ModFactory::Generated gen = ModFactory::generateItemMod(m_modRequest, ModFactory::fallbackItemSpec(m_modRequest));
            finishModProject(gen, false, QStringLiteral("本地模板（请求未发出：%1）").arg(err.left(60)));
        }
        return;
    }

    m_modBusy = true;
    m_modStopped = false;
    m_modAccum.clear();
    m_modReason.clear();
    m_modHasResult = false;
    m_modGenerated = {};
    m_modProjectDir.clear();
    m_modRunBtn->setEnabled(false);
    m_modOfflineBtn->setEnabled(false);
    m_modStopBtn->setEnabled(true);
    m_modEmptyBox->setVisible(true);
    m_modResultBox->setVisible(false);
    m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>🧠 DeepSeek R1 正在思考模组设计…</span><br><span style='color:#7c8394;font-size:12px'>DeepSeek R1 会写完整 Java 源码（需 Key）；通常 1–5 分钟，可随时停止</span></div>"));
    Ui::setStatus(m_modStatus, QStringLiteral("正在请求 %1 编写「%2」…（DeepSeek 完整源码模式）").arg(Ai::providerLabel(c.modProvider), name), 0);

    QString err;
    if (!m_modClient->send(pc, ModFactory::systemPrompt(), ModFactory::userPrompt(m_modRequest), 8192, 0.3, true, &err)) {
        m_modBusy = false;
        m_modRunBtn->setEnabled(true);
        m_modOfflineBtn->setEnabled(true);
        m_modStopBtn->setEnabled(false);
        Ui::setStatus(m_modStatus, err, 1);
    }
}

void MainWindow::onModStop()
{
    if (!m_modBusy) return;
    m_modStopped = true;
    Ui::setStatus(m_modStatus, QStringLiteral("正在停止…"), 0);
    m_modClient->cancel();
}

void MainWindow::onModFinished(const QString& content, const QString& reasoning)
{
    if (!m_modBusy) return;
    m_modBusy = false;
    m_modRunBtn->setEnabled(true);
    m_modOfflineBtn->setEnabled(true);
    m_modStopBtn->setEnabled(false);
    if (m_modStopped) {
        Ui::setStatus(m_modStatus, QStringLiteral("已停止，未写入任何文件。"), 0);
        m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>已停止</span><br><span style='color:#7c8394;font-size:12px'>重新点「一键制作模组」可再生成一次。</span></div>"));
        return;
    }
    if (m_modSpecMode) {
        ModFactory::ItemSpec spec;
        bool aiOk = false;
        if (!content.trimmed().isEmpty()) aiOk = ModFactory::parseItemSpec(content, m_modRequest, &spec);
        QString log;
        if (aiOk) {
            log = QStringLiteral("XCL AI 简易物品设计 · 思考 %1 字").arg(reasoning.size());
        } else {
            spec = ModFactory::fallbackItemSpec(m_modRequest);
            log = QStringLiteral("本地模板 · XCL AI 回复未按 JSON 格式（已兜底）");
        }
        const ModFactory::Generated gen = ModFactory::generateItemMod(m_modRequest, spec);
        finishModProject(gen, false, log);
        return;
    }
    if (content.trimmed().isEmpty()) {
        Ui::setStatus(m_modStatus, QStringLiteral("AI 没有返回内容，未写入文件。可重试，或改用 DeepSeek R1。"), 1);
        return;
    }
    ModFactory::Generated gen;
    QString err;
    if (!ModFactory::parseAiResponse(content, m_modRequest, &gen, &err)) {
        QString raw = content.trimmed().simplified();
        if (raw.size() > 260) raw = raw.left(260) + QStringLiteral("…");
        Ui::setStatus(m_modStatus, err + QStringLiteral("\nAI 原始输出开头：") + raw, 1);
        m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>这次没有生成成功</span><br><span style='color:#7c8394;font-size:12px'>AI 返回的内容没通过 JSON 校验，没有写入任何文件。<br>可以点「一键制作模组」重试，或把想法写小一点。</span></div>"));
        return;
    }
    finishModProject(gen, false, QStringLiteral("DeepSeek R1 · 思考 %1 字").arg(reasoning.size()));
}

void MainWindow::onModFailed(const QString& msg)
{
    if (!m_modBusy) return;
    m_modBusy = false;
    m_modRunBtn->setEnabled(true);
    m_modOfflineBtn->setEnabled(true);
    m_modStopBtn->setEnabled(false);
    if (m_modStopped) {
        Ui::setStatus(m_modStatus, QStringLiteral("已停止。"), 0);
        return;
    }
    if (m_modSpecMode) {
        // 无 Key 兜底：XCL AI 没启动 / 超时 / 网络错误时，本地模板仍按想法生成可编译的简易物品模组。
        const ModFactory::Generated gen = ModFactory::generateItemMod(m_modRequest, ModFactory::fallbackItemSpec(m_modRequest));
        finishModProject(gen, false, QStringLiteral("本地模板（XCL AI 未响应：%1）").arg(msg.simplified().left(40)));
        return;
    }
    Ui::setStatus(m_modStatus, msg, 1);
    if (m_modEmptyHint) {
        m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>这次没有生成成功</span><br><span style='color:#7c8394;font-size:12px'>%1</span></div>").arg(msg.toHtmlEscaped()));
    }
}

void MainWindow::finishModProject(const ModFactory::Generated& gen, bool offline, const QString& reasonLog)
{
    QString outDir = m_modOut ? m_modOut->text().trimmed() : QString();
    if (outDir.isEmpty()) outDir = defaultModOutDir();
    outDir = QDir::cleanPath(outDir);
    QString projectDir, err;
    if (!ModFactory::writeProject(m_modRequest, gen, outDir, &projectDir, &err)) {
        Ui::setStatus(m_modStatus, QStringLiteral("✗ 写入工程失败：") + err, 1);
        if (m_modEmptyHint) m_modEmptyHint->setText(QStringLiteral("<div style='line-height:22px'><span style='font-size:16px;font-weight:700;color:#1e2130'>写入失败</span><br><span style='color:#7c8394;font-size:12px'>%1</span></div>").arg(err.toHtmlEscaped()));
        return;
    }
    m_modGenerated = gen;
    m_modProjectDir = projectDir;
    m_modHasResult = true;

    m_modEmptyBox->setVisible(false);
    m_modResultBox->setVisible(true);
    m_modSummary->setText((offline ? QStringLiteral("本地模板 — ") : QString()) + gen.summary);
    m_modPath->setText(QStringLiteral("项目已写入：") + QDir::toNativeSeparators(projectDir) + QStringLiteral("\nMod ID：%1　·　主类：%2").arg(m_modRequest.modId, m_modRequest.packageName + QLatin1Char('.') + m_modRequest.mainClass));
    m_modFiles->clear();
    const QStringList scaffold = {
        QStringLiteral("build.gradle"),
        QStringLiteral("settings.gradle"),
        QStringLiteral("gradle.properties"),
        QStringLiteral("gradlew"),
        QStringLiteral("gradlew.bat"),
        QStringLiteral("gradle/wrapper/gradle-wrapper.jar"),
        QStringLiteral("gradle/wrapper/gradle-wrapper.properties"),
        QStringLiteral("src/main/resources/fabric.mod.json"),
        QStringLiteral("README.md"),
        QStringLiteral("LICENSE"),
        QStringLiteral(".gitignore"),
    };
    auto addFileItem = [&](const QString& rel, const QString& badge) {
        auto* it = new QListWidgetItem;
        it->setText(QStringLiteral("%1  %2").arg(badge, rel));
        it->setToolTip(QDir::toNativeSeparators(QDir(projectDir).filePath(rel)));
        it->setData(Qt::UserRole, QDir(projectDir).filePath(rel));
        it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        m_modFiles->addItem(it);
    };
    for (const auto& f : gen.files) addFileItem(f.first, QStringLiteral("🤖"));
    for (const QString& s : scaffold) addFileItem(s, QStringLiteral("🧱"));
    m_modOpenBtn->setEnabled(true);
    m_modCopyBtn->setEnabled(true);

    const QString summary = QStringLiteral("✓ 模组工程已生成并写入：%1\n· AI 源码文件：%2 个 · 脚手架文件：%3 个 · %4")
                                .arg(QDir::toNativeSeparators(projectDir)).arg(gen.files.size()).arg(scaffold.size()).arg(reasonLog);
    Ui::setStatus(m_modStatus, summary, 2);
}
