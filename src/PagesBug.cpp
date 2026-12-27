#include "MainWindow.h"
#include "BugHunter.h"
#include "UiHelpers.h"

#include <QDir>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QSet>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <QTextBrowser>
#include <QTextCursor>
#include <QVBoxLayout>

static QString detectXclRoot()
{
    for (const QString& r : BugHunter::sourceRoots()) {
        if (QDir(r + QStringLiteral("/src")).exists()) return QDir(r).absolutePath();
    }
    return BugHunter::sourceRoots().value(0);
}

QWidget* MainWindow::buildBugPage()
{
    auto* content = new QWidget;
    auto* root = new QHBoxLayout(content);
    root->setContentsMargins(0, 0, 6, 0);
    root->setSpacing(14);

    // ================= 左：源码选择 =================
    auto* leftCard = Ui::card(content);
    leftCard->setMinimumWidth(380);
    leftCard->setMaximumWidth(420);
    auto* lv = new QVBoxLayout(leftCard);
    lv->setContentsMargins(20, 16, 20, 16);
    lv->setSpacing(7);
    lv->addWidget(Ui::label(QStringLiteral("🔎 选择要审查的 XCL 源码"), QStringLiteral("CardTitle"), leftCard));
    lv->addWidget(Ui::wrapLabel(QStringLiteral("挑几个你最担心的源文件，AI 会按「文件:行号」指出 Bug 和修复建议。"), QStringLiteral("MutedText"), leftCard));

    lv->addWidget(Ui::label(QStringLiteral("XCL 源码目录（含 src 文件夹）"), QStringLiteral("FieldLabel"), leftCard));
    auto* dirRow = new QHBoxLayout;
    dirRow->setSpacing(6);
    m_bugRoot = Ui::lineEdit(QStringLiteral("例如 ../XCL，或通过 XCL_SOURCE_DIR 指定"), leftCard);
    m_bugRoot->setText(detectXclRoot());
    m_bugBrowseBtn = Ui::mini(QStringLiteral("浏览…"), leftCard);
    m_bugBrowseBtn->setMinimumHeight(34);
    dirRow->addWidget(m_bugRoot, 1);
    dirRow->addWidget(m_bugBrowseBtn);
    lv->addLayout(dirRow);

    auto* filesHead = new QHBoxLayout;
    filesHead->addWidget(Ui::label(QStringLiteral("文件（可多选，建议 1–3 个）"), QStringLiteral("FieldLabel"), leftCard));
    filesHead->addStretch(1);
    auto* allBtn = Ui::mini(QStringLiteral("全选"), leftCard);
    auto* noneBtn = Ui::mini(QStringLiteral("清空"), leftCard);
    m_bugRefreshBtn = Ui::mini(QStringLiteral("刷新"), leftCard);
    filesHead->addWidget(allBtn);
    filesHead->addWidget(noneBtn);
    filesHead->addWidget(m_bugRefreshBtn);
    lv->addLayout(filesHead);

    m_bugFiles = new QListWidget(leftCard);
    m_bugFiles->setObjectName(QStringLiteral("BugFiles"));
    m_bugFiles->setMinimumHeight(230);
    m_bugFiles->setSelectionMode(QAbstractItemView::NoSelection);
    lv->addWidget(m_bugFiles, 1);
    m_bugSelectionInfo = Ui::wrapLabel(QString(), QStringLiteral("Hint"), leftCard);
    lv->addWidget(m_bugSelectionInfo);

    auto* runRow = new QHBoxLayout;
    runRow->setSpacing(8);
    m_bugRunBtn = Ui::primary(QStringLiteral("🔎 让 AI 找 Bug"), leftCard, 158);
    m_bugStopBtn = Ui::button(QStringLiteral("停止"), QStringLiteral("StopBtn"), leftCard);
    m_bugStopBtn->setMinimumHeight(38);
    m_bugStopBtn->setEnabled(false);
    runRow->addWidget(m_bugRunBtn);
    runRow->addWidget(m_bugStopBtn);
    runRow->addStretch(1);
    lv->addLayout(runRow);

    auto* provRow = new QHBoxLayout;
    m_bugProviderChip = Ui::label(QStringLiteral("使用 AI：XCL AI"), QStringLiteral("ProviderChip"), leftCard);
    provRow->addWidget(m_bugProviderChip);
    provRow->addStretch(1);
    auto* changeAi = Ui::link(QStringLiteral("换 AI →"), leftCard);
    provRow->addWidget(changeAi);
    lv->addLayout(provRow);
    connect(changeAi, &QPushButton::clicked, this, [this]() { switchPage(1); });

    m_bugStatus = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), leftCard);
    m_bugStatus->setVisible(false);
    lv->addWidget(m_bugStatus);
    auto* hint = Ui::wrapLabel(QStringLiteral("· 只选中你愿意发给所选 AI 的代码；XCL work 不会上传到 XCL 服务器。\n· 会把带行号的源码 + 本地预扫线索（TODO / 强转等）一起发给 AI。\n· DeepSeek R1 推理更深入；XCL AI 本地输出上限约 512 tokens，建议只选 1 个小文件。"), QStringLiteral("Hint"), leftCard);
    hint->setStyleSheet(QStringLiteral("font-size:11px; line-height:17px;"));
    lv->addWidget(hint);
    root->addWidget(leftCard, 0);

    // ================= 右：报告 =================
    auto* rightCard = Ui::card(content);
    auto* rv = new QVBoxLayout(rightCard);
    rv->setContentsMargins(18, 14, 18, 14);
    rv->setSpacing(8);
    auto* head = new QHBoxLayout;
    head->addWidget(Ui::label(QStringLiteral("审查报告"), QStringLiteral("CardTitle"), rightCard));
    head->addStretch(1);
    m_bugExportBtn = Ui::secondary(QStringLiteral("导出 Markdown…"), rightCard);
    m_bugExportBtn->setEnabled(false);
    head->addWidget(m_bugExportBtn);
    rv->addLayout(head);
    m_bugView = new QTextBrowser(rightCard);
    m_bugView->setObjectName(QStringLiteral("ReportView"));
    m_bugView->setOpenExternalLinks(false);
    m_bugView->setMinimumHeight(480);
    m_bugView->setMarkdown(QStringLiteral(
        "### 🔎 等待审查\n\n"
        "在左侧选择 XCL 的源文件（默认选中 `CrashAnalyzer.cpp` 与 `SafePath.cpp`），再点 **「让 AI 找 Bug」**。\n\n"
        "审查报告会包含：\n\n"
        "- 每条问题的严重级别（高 / 中 / 低）与 `文件:行号` 位置；\n"
        "- 问题是什么、为什么会出错、怎么修；\n"
        "- 建议补充的测试。\n\n"
        "> 只选 1–3 个文件效果最好；报告可导出为 Markdown 发给 XCL 作者。"));
    rv->addWidget(m_bugView, 1);
    root->addWidget(rightCard, 1);

    // ---- 事件 ----
    connect(m_bugBrowseBtn, &QPushButton::clicked, this, &MainWindow::onBugBrowse);
    connect(m_bugRefreshBtn, &QPushButton::clicked, this, &MainWindow::refreshBugFiles);
    connect(m_bugRunBtn, &FluidButton::clicked, this, &MainWindow::onBugRun);
    connect(m_bugStopBtn, &QPushButton::clicked, this, &MainWindow::onBugStop);
    connect(m_bugExportBtn, &QPushButton::clicked, this, &MainWindow::onBugExport);
    connect(m_bugRoot, &QLineEdit::editingFinished, this, [this]() {
        if (m_bugFiles && m_bugFiles->count() == 0) refreshBugFiles();
    });
    connect(m_bugFiles, &QListWidget::itemChanged, this, [this](QListWidgetItem*) { updateBugSelInfo(); });
    connect(allBtn, &QPushButton::clicked, this, [this]() {
        QSignalBlocker blk(m_bugFiles);
        for (int i = 0; i < m_bugFiles->count(); ++i) {
            if (m_bugFiles->item(i)->flags() & Qt::ItemIsUserCheckable)
                m_bugFiles->item(i)->setCheckState(Qt::Checked);
        }
        updateBugSelInfo();
    });
    connect(noneBtn, &QPushButton::clicked, this, [this]() {
        QSignalBlocker blk(m_bugFiles);
        for (int i = 0; i < m_bugFiles->count(); ++i) m_bugFiles->item(i)->setCheckState(Qt::Unchecked);
        updateBugSelInfo();
    });

    m_bugClient = new AiClient(this);
    connect(m_bugClient, &AiClient::reasoningDelta, this, [this](const QString& chunk) {
        if (!m_bugBusy) return;
        m_bugReason += chunk;
        Ui::setStatus(m_bugStatus, QStringLiteral("AI 正在推理… 已思考 %1 字（DeepSeek R1 可能需要一会儿）").arg(m_bugReason.size()), 0);
    });
    connect(m_bugClient, &AiClient::contentDelta, this, [this](const QString& chunk) {
        if (!m_bugBusy) return;
        m_bugAccum += chunk;
        m_bugView->setPlainText(m_bugAccum);
        QTextCursor cur = m_bugView->textCursor();
        cur.movePosition(QTextCursor::End);
        m_bugView->setTextCursor(cur);
        Ui::setStatus(m_bugStatus, QStringLiteral("AI 正在写审查报告… 已收到 %1 字").arg(m_bugAccum.size()), 0);
    });
    connect(m_bugClient, &AiClient::finished, this, [this](const QString& content, const QString& reasoning) {
        m_bugAccum = content;
        m_bugReason = reasoning;
        onBugFinished(content, reasoning);
    });
    connect(m_bugClient, &AiClient::failed, this, [this](const QString& msg, const QString&) { onBugFailed(msg); });

    refreshBugFiles();
    return Ui::scrollPage(content);
}

void MainWindow::onBugBrowse()
{
    const QString start = m_bugRoot ? m_bugRoot->text().trimmed() : detectXclRoot();
    const QString dir = QFileDialog::getExistingDirectory(this, QStringLiteral("选择 XCL 根目录（包含 src 文件夹）"), start);
    if (dir.isEmpty()) return;
    m_bugRoot->setText(QDir::toNativeSeparators(dir));
    refreshBugFiles();
}

void MainWindow::refreshBugFiles()
{
    if (!m_bugFiles) return;
    const QString rootText = m_bugRoot ? m_bugRoot->text().trimmed() : QString();
    QSignalBlocker blk(m_bugFiles);
    m_bugFiles->clear();
    QVector<BugHunter::SourceFile> files = BugHunter::listSourceFiles(rootText);
    if (files.isEmpty()) {
        auto* it = new QListWidgetItem(QStringLiteral("没有在 %1\\src 找到 .cpp / .h 文件 — 请选择 XCL 根目录").arg(QDir::toNativeSeparators(rootText)));
        it->setFlags(Qt::NoItemFlags);
        it->setForeground(QColor("#d63c41"));
        m_bugFiles->addItem(it);
        updateBugSelInfo();
        return;
    }
    // 默认勾选：先 CrashAnalyzer.cpp / SafePath.cpp；找不到就勾第一个
    QSet<QString> preferred = { QStringLiteral("CrashAnalyzer.cpp"), QStringLiteral("SafePath.cpp") };
    int preferredFound = 0;
    for (const auto& f : files) {
        if (preferred.contains(QFileInfo(f.path).fileName())) ++preferredFound;
    }
    bool defaulted = false;
    for (const auto& f : files) {
        const QString name = QFileInfo(f.path).fileName();
        auto* it = new QListWidgetItem;
        const double kb = f.size / 1024.0;
        it->setText(QStringLiteral("%1  ·  %2 行 / %3 KB").arg(name).arg(f.lines).arg(kb, 0, 'f', 1));
        it->setData(Qt::UserRole, f.path);
        it->setToolTip(QDir::toNativeSeparators(f.path));
        it->setFlags(Qt::ItemIsEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsSelectable);
        bool check = false;
        if (preferredFound > 0) check = preferred.contains(name);
        else if (!defaulted) { check = true; defaulted = true; }
        it->setCheckState(check ? Qt::Checked : Qt::Unchecked);
        m_bugFiles->addItem(it);
    }
    updateBugSelInfo();
}

void MainWindow::updateBugSelInfo()
{
    if (!m_bugSelectionInfo || !m_bugFiles) return;
    int count = 0;
    qint64 bytes = 0;
    for (int i = 0; i < m_bugFiles->count(); ++i) {
        QListWidgetItem* it = m_bugFiles->item(i);
        if ((it->flags() & Qt::ItemIsUserCheckable) && it->checkState() == Qt::Checked) {
            ++count;
            QFileInfo fi(it->data(Qt::UserRole).toString());
            bytes += fi.size();
        }
    }
    if (m_bugFiles->count() == 1 && m_bugFiles->item(0)->flags() == Qt::NoItemFlags) {
        m_bugSelectionInfo->setText(QStringLiteral("请选择正确的 XCL 根目录（里面应有 src\\*.cpp / *.h）"));
        return;
    }
    QString s = QStringLiteral("已选 %1 个文件，约 %2 KB").arg(count).arg(QString::number(bytes / 1024.0, 'f', 1));
    if (count == 0) s = QStringLiteral("还没有勾选文件 — 请至少勾选 1 个");
    if (bytes > 36000) s += QStringLiteral(" · 超出 36,000 字上限的文件会被截断/跳过");
    m_bugSelectionInfo->setText(s);
}

void MainWindow::onBugRun()
{
    if (m_bugBusy) return;
    const QString rootText = m_bugRoot ? m_bugRoot->text().trimmed() : QString();
    QStringList absFiles;
    for (int i = 0; i < m_bugFiles->count(); ++i) {
        QListWidgetItem* it = m_bugFiles->item(i);
        if ((it->flags() & Qt::ItemIsUserCheckable) && it->checkState() == Qt::Checked)
            absFiles << it->data(Qt::UserRole).toString();
    }
    if (absFiles.isEmpty()) {
        Ui::setStatus(m_bugStatus, QStringLiteral("先在左边勾选至少一个要审查的 XCL 源文件。"), 1);
        return;
    }
    const BugHunter::Bundle bundle = BugHunter::buildBundle(rootText, absFiles, 36000);
    if (bundle.included.isEmpty()) {
        Ui::setStatus(m_bugStatus, QStringLiteral("选中的文件没有可读取的内容（或超出上下文上限）。少选几个再试。"), 1);
        return;
    }
    QString xclLabel = QStringLiteral("XCL");
    QFile vf(QDir(rootText).filePath(QStringLiteral("VERSION")));
    if (vf.open(QIODevice::ReadOnly)) {
        const QString ver = QString::fromUtf8(vf.readAll()).trimmed();
        if (!ver.isEmpty()) xclLabel = QStringLiteral("XCL ") + ver;
    }
    m_bugXclLabel = xclLabel;
    const Ai::Config c = Ai::loadConfig();
    const Ai::ProviderConfig pc = Ai::resolveProvider(c, c.bugProvider);
    if ((c.bugProvider == QLatin1String("ds-r1") || c.bugProvider == QLatin1String("ds-v3")) && c.dsKey.trimmed().isEmpty()) {
        Ui::setStatus(m_bugStatus, QStringLiteral("DeepSeek API Key 还没填。\n到「AI 选择」填写 Key，或把 Bug AI 换成 XCL AI / 自定义。" ), 1);
        return;
    }
    m_bugBusy = true;
    m_bugStopped = false;
    m_bugAccum.clear();
    m_bugReason.clear();
    m_bugFinal.clear();
    m_bugHasResult = false;
    m_bugIncluded = bundle.included.size();
    m_bugRunBtn->setEnabled(false);
    m_bugStopBtn->setEnabled(true);
    m_bugExportBtn->setEnabled(false);
    m_bugView->setPlainText(QStringLiteral("正在让 %1 审查 %2 个文件…\n\n%3").arg(Ai::providerLabel(c.bugProvider)).arg(bundle.included.size()).arg(bundle.included.join(QStringLiteral("\n"))));
    Ui::setStatus(m_bugStatus, QStringLiteral("正在审查 %1 个文件（约 %2 字）… 使用 %3")
                      .arg(bundle.included.size()).arg(bundle.rawChars).arg(Ai::providerLabel(c.bugProvider)), 0);

    QString err;
    if (!m_bugClient->send(pc, BugHunter::systemPrompt(), BugHunter::userPrompt(bundle, xclLabel), 4096, 0.2, true, &err)) {
        m_bugBusy = false;
        m_bugRunBtn->setEnabled(true);
        m_bugStopBtn->setEnabled(false);
        Ui::setStatus(m_bugStatus, err, 1);
    }
}

void MainWindow::onBugStop()
{
    if (!m_bugBusy) return;
    m_bugStopped = true;
    Ui::setStatus(m_bugStatus, QStringLiteral("正在停止…"), 0);
    m_bugClient->cancel();
}

void MainWindow::onBugFinished(const QString& content, const QString& reasoning)
{
    if (!m_bugBusy) return;
    m_bugBusy = false;
    m_bugRunBtn->setEnabled(true);
    m_bugStopBtn->setEnabled(false);
    const QString text = content.trimmed();
    if (m_bugStopped) {
        if (!text.isEmpty()) {
            m_bugFinal = content;
            m_bugHasResult = true;
            m_bugView->setMarkdown(content);
            m_bugExportBtn->setEnabled(true);
            Ui::setStatus(m_bugStatus, QStringLiteral("已停止；保留了已经生成的 %1 字报告（可能不完整）。").arg(m_bugAccum.size()), 0);
        } else {
            Ui::setStatus(m_bugStatus, QStringLiteral("已停止，还没有生成可用的报告。"), 0);
        }
        return;
    }
    if (text.isEmpty()) {
        Ui::setStatus(m_bugStatus, QStringLiteral("AI 没有返回审查内容。可点「让 AI 找 Bug」重试，或换 DeepSeek R1。"), 1);
        return;
    }
    m_bugFinal = content;
    m_bugHasResult = true;
    m_bugView->setMarkdown(content);
    m_bugExportBtn->setEnabled(true);
    QString s = QStringLiteral("✓ 审查完成：%1 个文件 · 报告 %2 字").arg(m_bugIncluded).arg(content.size());
    if (m_bugReason.size() > 0) s += QStringLiteral(" · R1 思考 %1 字").arg(m_bugReason.size());
    Ui::setStatus(m_bugStatus, s, 2);
}

void MainWindow::onBugFailed(const QString& msg)
{
    if (!m_bugBusy) return;
    m_bugBusy = false;
    m_bugRunBtn->setEnabled(true);
    m_bugStopBtn->setEnabled(false);
    if (m_bugStopped) {
        Ui::setStatus(m_bugStatus, QStringLiteral("已停止。"), 0);
        return;
    }
    Ui::setStatus(m_bugStatus, msg, 1);
    if (m_bugView) {
        m_bugView->setMarkdown(QStringLiteral("### 这次审查没有完成\n\n%1\n\n---\n\n请检查左侧状态提示：常见原因是 API Key 未填、余额不足、服务未启动或网络超时。").arg(msg));
    }
}

void MainWindow::onBugExport()
{
    if (m_bugFinal.trimmed().isEmpty()) {
        Ui::setStatus(m_bugStatus, QStringLiteral("还没有可导出的报告。"), 1);
        return;
    }
    const QString docDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/XCL work/reports");
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出 Bug 审查报告"), docDir + QLatin1Char('/') + BugHunter::reportFileName(), QStringLiteral("Markdown (*.md)"));
    if (path.isEmpty()) return;
    QString p = path;
    if (!p.endsWith(QStringLiteral(".md"), Qt::CaseInsensitive)) p += QStringLiteral(".md");
    QDir().mkpath(QFileInfo(p).absolutePath());
    QFile f(p);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        Ui::setStatus(m_bugStatus, QStringLiteral("导出失败：无法写入 ") + QDir::toNativeSeparators(p), 1);
        return;
    }
    QString header = QStringLiteral("<!-- XCL work · Bug 猎手 · %1 · %2 -->\n\n").arg(m_bugXclLabel, QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
    f.write((header + m_bugFinal).toUtf8());
    f.close();
    Ui::setStatus(m_bugStatus, QStringLiteral("✓ 报告已导出：") + QDir::toNativeSeparators(p), 2);
}
