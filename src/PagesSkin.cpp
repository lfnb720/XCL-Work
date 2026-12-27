#include "MainWindow.h"
#include "AuthStore.h"
#include "UiHelpers.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStandardPaths>
#include <QTextCursor>
#include <QTextEdit>
#include <QVBoxLayout>

QString MainWindow::skinStorageDir() const
{
    return AuthStore::dataDir() + QStringLiteral("/skins");
}

QWidget* MainWindow::buildSkinPage()
{
    auto* content = new QWidget;
    auto* root = new QHBoxLayout(content);
    root->setContentsMargins(0, 0, 6, 0);
    root->setSpacing(14);

    // ================= 左：灵感输入 =================
    auto* left = new QVBoxLayout;
    left->setSpacing(12);
    auto* promptCard = Ui::card(content);
    promptCard->setMinimumWidth(410);
    promptCard->setMaximumWidth(460);
    auto* pv = new QVBoxLayout(promptCard);
    pv->setContentsMargins(20, 16, 20, 16);
    pv->setSpacing(8);

    auto* titleRow = new QHBoxLayout;
    titleRow->addWidget(Ui::label(QStringLiteral("🎨 灵感配方"), QStringLiteral("CardTitle"), promptCard));
    titleRow->addStretch(1);
    m_skinProviderChip = Ui::label(QStringLiteral("使用 AI：XCL AI"), QStringLiteral("ProviderChip"), promptCard);
    titleRow->addWidget(m_skinProviderChip);
    pv->addLayout(titleRow);
    pv->addWidget(Ui::wrapLabel(QStringLiteral("写一句想法，XCL 的 AI 会给出名字、配色与风格方案，再由 XCL work 本地画成 64×64 像素皮肤。"), QStringLiteral("MutedText"), promptCard));

    m_skinPrompt = Ui::textEdit(QStringLiteral("例如：紫色赛博朋克猫耳少女，霓虹星星发卡，紫色眼睛，深紫外套配亮紫条纹…"), 92, promptCard);
    m_skinPrompt->setObjectName(QStringLiteral("PromptEdit"));
    m_skinPrompt->setFixedHeight(104);
    pv->addWidget(m_skinPrompt);

    pv->addWidget(Ui::label(QStringLiteral("来点灵感"), QStringLiteral("FieldLabel"), promptCard));
    auto* chips = new QGridLayout;
    chips->setHorizontalSpacing(6);
    chips->setVerticalSpacing(6);
    const QStringList ideas = {
        QStringLiteral("紫色猫耳赛博少女"),
        QStringLiteral("樱色和风巫女"),
        QStringLiteral("深海蓝骑士"),
        QStringLiteral("森林绿旅人"),
        QStringLiteral("雪国白猫耳"),
        QStringLiteral("黑金夜行狐"),
    };
    for (int i = 0; i < ideas.size(); ++i) {
        auto* b = Ui::chip(ideas.at(i), promptCard);
        connect(b, &QPushButton::clicked, this, [this, ideas, i]() {
            m_skinPrompt->setPlainText(ideas.at(i) + QStringLiteral("，"));
            m_skinPrompt->moveCursor(QTextCursor::End);
            m_skinPrompt->setFocus();
        });
        chips->addWidget(b, i / 3, i % 3);
    }
    pv->addLayout(chips);
    pv->addSpacing(2);

    auto* genRow = new QHBoxLayout;
    genRow->setSpacing(8);
    m_skinGenBtn = Ui::primary(QStringLiteral("✦ 让 AI 生成皮肤"), promptCard, 170);
    m_skinStopBtn = Ui::button(QStringLiteral("停止"), QStringLiteral("StopBtn"), promptCard);
    m_skinStopBtn->setMinimumHeight(38);
    m_skinStopBtn->setEnabled(false);
    genRow->addWidget(m_skinGenBtn);
    genRow->addWidget(m_skinStopBtn);
    pv->addLayout(genRow);

    auto* offRow = new QHBoxLayout;
    offRow->setSpacing(8);
    m_skinOfflineBtn = Ui::secondary(QStringLiteral("⚡ 离线快速生成（不调用 AI）"), promptCard);
    offRow->addWidget(m_skinOfflineBtn);
    offRow->addStretch(1);
    pv->addLayout(offRow);

    m_skinStatus = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), promptCard);
    m_skinStatus->setVisible(false);
    pv->addWidget(m_skinStatus);

    auto* hint = Ui::wrapLabel(QStringLiteral("说明：AI 负责创意方案（名称 / 配色 / 风格 / 图案），像素图由本地渲染器按 Minecraft 经典 64×64 布局绘制，不会调用图像生成模型；生成后自动保存在本机作品墙。"), QStringLiteral("Hint"), promptCard);
    hint->setStyleSheet(QStringLiteral("font-size:11px; line-height:17px;"));
    pv->addWidget(hint);
    left->addWidget(promptCard);

    auto* paletteCard = Ui::card(content);
    paletteCard->setMinimumWidth(410);
    paletteCard->setMaximumWidth(460);
    auto* palv = new QVBoxLayout(paletteCard);
    palv->setContentsMargins(20, 14, 20, 14);
    palv->setSpacing(6);
    palv->addWidget(Ui::label(QStringLiteral("AI 方案"), QStringLiteral("CardTitle"), paletteCard));
    m_skinName = Ui::label(QStringLiteral("等待灵感…"), QStringLiteral("SkinName"), paletteCard);
    palv->addWidget(m_skinName);
    m_skinDesc = Ui::wrapLabel(QStringLiteral("生成后这里会显示皮肤介绍与配色；也可以从右侧作品墙重新载入。"), QStringLiteral("SkinDesc"), paletteCard);
    palv->addWidget(m_skinDesc);
    auto* swTitle = Ui::label(QStringLiteral("配色板"), QStringLiteral("FieldLabel"), paletteCard);
    palv->addSpacing(2);
    palv->addWidget(swTitle);
    auto* swWrap = new QWidget(paletteCard);
    m_swatchLayout = new QHBoxLayout(swWrap);
    m_swatchLayout->setContentsMargins(0, 0, 0, 0);
    m_swatchLayout->setSpacing(6);
    m_swatchLayout->addStretch(1);
    palv->addWidget(swWrap);
    m_skinSaved = Ui::wrapLabel(QString(), QStringLiteral("Hint"), paletteCard);
    palv->addWidget(m_skinSaved);
    left->addWidget(paletteCard);
    left->addStretch(1);
    root->addLayout(left, 0);

    // ================= 右：预览 + 作品墙 =================
    auto* right = new QVBoxLayout;
    right->setSpacing(12);

    auto* previewCard = Ui::card(content);
    auto* prev = new QVBoxLayout(previewCard);
    prev->setContentsMargins(18, 14, 18, 14);
    prev->setSpacing(8);
    auto* ph = new QHBoxLayout;
    ph->addWidget(Ui::label(QStringLiteral("角色预览"), QStringLiteral("CardTitle"), previewCard));
    auto* badge = Ui::label(QStringLiteral("64×64 · Minecraft 经典皮肤 · 4px 手臂"), QStringLiteral("ProviderChip"), previewCard);
    ph->addWidget(badge);
    ph->addStretch(1);
    prev->addLayout(ph);

    auto* body = new QHBoxLayout;
    body->setSpacing(16);
    m_skinPreview = new QLabel(previewCard);
    m_skinPreview->setObjectName(QStringLiteral("PreviewCanvas"));
    m_skinPreview->setFixedSize(190, 378);
    m_skinPreview->setAlignment(Qt::AlignCenter);
    m_skinPreview->setText(QStringLiteral("🎨\n\n还没有皮肤\n在左侧写下灵感\n开始生成第一张"));
    m_skinPreview->setStyleSheet(QStringLiteral("font-size:12px; color:#9095a8; line-height:18px;"));
    body->addWidget(m_skinPreview);

    auto* infoCol = new QVBoxLayout;
    infoCol->setSpacing(8);
    auto* texRow = new QHBoxLayout;
    texRow->setSpacing(10);
    m_skinRaw = new QLabel(previewCard);
    m_skinRaw->setObjectName(QStringLiteral("RawCanvas"));
    m_skinRaw->setFixedSize(164, 164);
    m_skinRaw->setAlignment(Qt::AlignCenter);
    m_skinRaw->setText(QStringLiteral("64×64\n贴图"));
    m_skinRaw->setStyleSheet(QStringLiteral("font-size:11px; color:#a3a8b8;"));
    texRow->addWidget(m_skinRaw);
    auto* meta = new QVBoxLayout;
    meta->setSpacing(3);
    auto* metaTitle = Ui::label(QStringLiteral("皮肤预览说明"), QStringLiteral("FieldLabel"), previewCard);
    meta->addWidget(metaTitle);
    auto* metaText = Ui::wrapLabel(QStringLiteral("左侧是角色正面拼图（头 / 身体 / 手臂 / 腿）；\n方形是实际导出的 64×64 贴图。\n经典皮肤可直接上传到 Minecraft：主页 → 皮肤。"), QStringLiteral("Hint"), previewCard);
    metaText->setStyleSheet(QStringLiteral("font-size:11px; line-height:17px;"));
    meta->addWidget(metaText);
    meta->addStretch(1);
    texRow->addLayout(meta, 1);
    infoCol->addLayout(texRow);
    infoCol->addStretch(1);

    auto* actionRow = new QHBoxLayout;
    actionRow->setSpacing(8);
    m_skinSaveBtn = Ui::secondary(QStringLiteral("导出 PNG…"), previewCard);
    m_skinOpenBtn = Ui::secondary(QStringLiteral("打开作品文件夹"), previewCard);
    m_skinSaveBtn->setEnabled(false);
    m_skinOpenBtn->setEnabled(false);
    actionRow->addWidget(m_skinSaveBtn);
    actionRow->addWidget(m_skinOpenBtn);
    actionRow->addStretch(1);
    infoCol->addLayout(actionRow);
    body->addLayout(infoCol, 1);
    prev->addLayout(body);
    right->addWidget(previewCard);

    auto* galleryCard = Ui::card(content);
    auto* gv = new QVBoxLayout(galleryCard);
    gv->setContentsMargins(18, 12, 18, 12);
    gv->setSpacing(4);
    auto* gh = new QHBoxLayout;
    gh->addWidget(Ui::label(QStringLiteral("作品墙 · 最近生成"), QStringLiteral("CardTitle"), galleryCard));
    gh->addStretch(1);
    auto* gHint = Ui::label(QStringLiteral("保存在本机数据目录 · 点击可重新预览"), QStringLiteral("Hint"), galleryCard);
    gh->addWidget(gHint);
    gv->addLayout(gh);
    m_skinGallery = new QListWidget(galleryCard);
    m_skinGallery->setObjectName(QStringLiteral("SkinGallery"));
    m_skinGallery->setViewMode(QListView::IconMode);
    m_skinGallery->setFlow(QListView::LeftToRight);
    m_skinGallery->setWrapping(false);
    m_skinGallery->setMovement(QListView::Static);
    m_skinGallery->setIconSize(QSize(84, 84));
    m_skinGallery->setGridSize(QSize(108, 112));
    m_skinGallery->setFixedHeight(142);
    m_skinGallery->setResizeMode(QListView::Adjust);
    m_skinGallery->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_skinGallery->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_skinGallery->setSelectionMode(QAbstractItemView::SingleSelection);
    m_skinGallery->setSpacing(2);
    gv->addWidget(m_skinGallery);
    right->addWidget(galleryCard);
    right->addStretch(1);
    root->addLayout(right, 1);

    // ---- 连接 ----
    connect(m_skinGenBtn, &FluidButton::clicked, this, [this]() { onSkinGenerate(false); });
    connect(m_skinOfflineBtn, &QPushButton::clicked, this, [this]() { onSkinGenerate(true); });
    connect(m_skinStopBtn, &QPushButton::clicked, this, &MainWindow::onSkinStop);
    connect(m_skinSaveBtn, &QPushButton::clicked, this, &MainWindow::saveSkinDialog);
    connect(m_skinOpenBtn, &QPushButton::clicked, this, [this]() { openFolder(skinStorageDir()); });
    connect(m_skinGallery, &QListWidget::itemClicked, this, &MainWindow::onSkinGalleryClicked);

    m_skinClient = new AiClient(this);
    connect(m_skinClient, &AiClient::reasoningDelta, this, [this](const QString& chunk) {
        if (!m_skinBusy) return;
        m_skinReason += chunk;
        Ui::setStatus(m_skinStatus, QStringLiteral("AI 正在设计皮肤方案… 已思考 %1 字").arg(m_skinReason.size()), 0);
    });
    connect(m_skinClient, &AiClient::contentDelta, this, [this](const QString& chunk) {
        if (!m_skinBusy) return;
        m_skinAccum += chunk;
        Ui::setStatus(m_skinStatus, QStringLiteral("AI 正在设计皮肤方案… 已收到 %1 字").arg(m_skinAccum.size()), 0);
    });
    connect(m_skinClient, &AiClient::finished, this, [this](const QString& content, const QString& reasoning) {
        m_skinAccum = content;
        m_skinReason = reasoning;
        onSkinFinished(content, reasoning);
    });
    connect(m_skinClient, &AiClient::failed, this, [this](const QString& msg, const QString&) { onSkinFailed(msg); });

    refreshSkinGallery();
    return Ui::scrollPage(content);
}

void MainWindow::onSkinGenerate(bool offline)
{
    if (m_skinBusy) return;
    const QString idea = m_skinPrompt->toPlainText().trimmed();
    if (idea.isEmpty()) {
        Ui::setStatus(m_skinStatus, QStringLiteral("先写一句皮肤灵感吧，例如「紫色猫耳赛博少女」。"), 1);
        m_skinPrompt->setFocus();
        return;
    }
    if (offline) {
        const SkinForge::Plan plan = SkinForge::fallbackPlan(idea);
        showSkinPlan(plan, false);
        Ui::setStatus(m_skinStatus, QStringLiteral("⚡ 离线快速生成完成（未调用 AI）。想要更有个性的方案，点「让 AI 生成皮肤」。"), 2);
        return;
    }
    const Ai::Config c = Ai::loadConfig();
    const Ai::ProviderConfig pc = Ai::resolveProvider(c, c.skinProvider);
    if ((c.skinProvider == QLatin1String("ds-r1") || c.skinProvider == QLatin1String("ds-v3")) && c.dsKey.trimmed().isEmpty()) {
        Ui::setStatus(m_skinStatus, QStringLiteral("DeepSeek API Key 还没填。\n到「AI 选择」填写 Key，或把皮肤 AI 换成 XCL AI / 用「离线快速生成」。"), 1);
        return;
    }
    m_skinBusy = true;
    m_skinStopped = false;
    m_skinAccum.clear();
    m_skinReason.clear();
    m_skinSeed = QRandomGenerator::global()->generate();
    m_skinGenBtn->setEnabled(false);
    m_skinOfflineBtn->setEnabled(false);
    m_skinStopBtn->setEnabled(true);
    m_skinProviderChip->setText(QStringLiteral("使用 AI：") + Ai::providerLabel(c.skinProvider));
    Ui::setStatus(m_skinStatus, QStringLiteral("AI（%1）正在设计皮肤方案…").arg(Ai::providerLabel(c.skinProvider)), 0);

    QString err;
    if (!m_skinClient->send(pc, SkinForge::systemPrompt(), SkinForge::userPrompt(idea, m_skinSeed), 900, 0.7, true, &err)) {
        m_skinBusy = false;
        m_skinGenBtn->setEnabled(true);
        m_skinOfflineBtn->setEnabled(true);
        m_skinStopBtn->setEnabled(false);
        Ui::setStatus(m_skinStatus, err, 1);
    }
}

void MainWindow::onSkinStop()
{
    if (!m_skinBusy) return;
    m_skinStopped = true;
    Ui::setStatus(m_skinStatus, QStringLiteral("正在停止…"), 0);
    m_skinClient->cancel();
}

void MainWindow::onSkinFinished(const QString& content, const QString& reasoning)
{
    if (!m_skinBusy) return;
    m_skinBusy = false;
    m_skinGenBtn->setEnabled(true);
    m_skinOfflineBtn->setEnabled(true);
    m_skinStopBtn->setEnabled(false);
    if (m_skinStopped) {
        Ui::setStatus(m_skinStatus, QStringLiteral("已停止生成，未采用这次结果。"), 0);
        return;
    }
    SkinForge::Plan plan;
    QString err;
    if (!SkinForge::parsePlan(content, &plan, &err)) {
        QString raw = content.trimmed().simplified();
        if (raw.size() > 160) raw = raw.left(160) + QStringLiteral("…");
        Ui::setStatus(m_skinStatus, err + (raw.isEmpty() ? QString() : QStringLiteral("\nAI 原始输出：") + raw), 1);
        return;
    }
    showSkinPlan(plan, true);
    Ui::setStatus(m_skinStatus, QStringLiteral("✓ 已生成并收藏：%1（%2）").arg(plan.name, plan.description), 2);
}

void MainWindow::onSkinFailed(const QString& msg)
{
    if (!m_skinBusy) return;
    m_skinBusy = false;
    m_skinGenBtn->setEnabled(true);
    m_skinOfflineBtn->setEnabled(true);
    m_skinStopBtn->setEnabled(false);
    if (m_skinStopped) {
        Ui::setStatus(m_skinStatus, QStringLiteral("已停止生成。"), 0);
        return;
    }
    Ui::setStatus(m_skinStatus, msg, 1);
}

void MainWindow::addSwatch(const QColor& c)
{
    if (!m_swatchLayout) return;
    auto* sw = new QLabel;
    sw->setFixedSize(24, 24);
    sw->setStyleSheet(QStringLiteral("background:%1; border-radius:7px; border:1px solid rgba(0,0,0,0.12);").arg(c.name()));
    sw->setToolTip(c.name().toUpper());
    // 插在末尾 stretch 之前
    m_swatchLayout->insertWidget(qMax(0, m_swatchLayout->count() - 1), sw);
}

void MainWindow::showSkinPlan(const SkinForge::Plan& plan, bool fromAi)
{
    m_skinPlan = plan;
    m_skinHasResult = true;
    m_skinImage = SkinForge::renderSkin(plan);

    m_skinPreview->setStyleSheet(QString());
    m_skinPreview->setPixmap(QPixmap::fromImage(SkinForge::renderPreview(plan).scaled(176, 352, Qt::KeepAspectRatio, Qt::FastTransformation)));
    m_skinRaw->setStyleSheet(QString());
    m_skinRaw->setPixmap(QPixmap::fromImage(m_skinImage.scaled(160, 160, Qt::KeepAspectRatio, Qt::FastTransformation)));
    m_skinName->setText(plan.name);
    m_skinDesc->setText((fromAi ? QString() : QStringLiteral("（离线模板）")) + plan.description);
    m_skinDesc->setToolTip(plan.style);

    if (m_swatchLayout) {
        while (m_swatchLayout->count() > 0) {
            QLayoutItem* it = m_swatchLayout->takeAt(0);
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        struct Sw { const char* label; QColor c; };
        const Sw sws[] = {
            { "发色", plan.hair }, { "外套", plan.outfit }, { "点缀", plan.trim },
            { "肤色", plan.skin }, { "眼睛", plan.eyes }, { "裤子", plan.pants }, { "鞋子", plan.shoes },
        };
        for (const Sw& s : sws) {
            auto* col = new QVBoxLayout;
            col->setSpacing(2);
            auto* q = new QLabel;
            q->setFixedSize(24, 24);
            q->setStyleSheet(QStringLiteral("background:%1; border-radius:7px; border:1px solid rgba(0,0,0,0.12);").arg(s.c.name()));
            q->setToolTip(QStringLiteral("%1 %2").arg(QString::fromUtf8(s.label), s.c.name().toUpper()));
            col->addWidget(q, 0, Qt::AlignHCenter);
            auto* nl = Ui::label(QString::fromUtf8(s.label), QStringLiteral("Hint"));
            nl->setAlignment(Qt::AlignCenter);
            nl->setStyleSheet(QStringLiteral("font-size:10px; color:#9a9fb0;"));
            col->addWidget(nl);
            auto* holder = new QWidget;
            holder->setLayout(col);
            m_swatchLayout->addWidget(holder);
        }
        m_swatchLayout->addStretch(1);
    }

    // 自动收藏
    QString path, err;
    if (SkinForge::saveSkinPng(m_skinImage, skinStorageDir(), plan, &path, &err)) {
        m_skinLastPath = path;
        writeSkinSidecar(path);
        m_skinSaved->setText(QStringLiteral("已自动收藏到作品墙：") + QDir::toNativeSeparators(path));
        refreshSkinGallery();
    } else {
        m_skinSaved->setText(QStringLiteral("自动收藏失败：") + err);
    }
    m_skinSaveBtn->setEnabled(true);
    m_skinOpenBtn->setEnabled(true);
}

void MainWindow::updateSkinUi()
{
    if (m_skinHasResult) showSkinPlan(m_skinPlan, false);
}

void MainWindow::writeSkinSidecar(const QString& pngPath)
{
    QJsonObject pal;
    pal.insert(QStringLiteral("hair"), m_skinPlan.hair.name());
    pal.insert(QStringLiteral("outfit"), m_skinPlan.outfit.name());
    pal.insert(QStringLiteral("trim"), m_skinPlan.trim.name());
    pal.insert(QStringLiteral("skin"), m_skinPlan.skin.name());
    pal.insert(QStringLiteral("eyes"), m_skinPlan.eyes.name());
    pal.insert(QStringLiteral("pants"), m_skinPlan.pants.name());
    pal.insert(QStringLiteral("shoes"), m_skinPlan.shoes.name());
    QJsonObject o;
    o.insert(QStringLiteral("name"), m_skinPlan.name);
    o.insert(QStringLiteral("description"), m_skinPlan.description);
    o.insert(QStringLiteral("style"), m_skinPlan.style);
    o.insert(QStringLiteral("pattern"), m_skinPlan.pattern);
    o.insert(QStringLiteral("ears"), m_skinPlan.ears);
    o.insert(QStringLiteral("palette"), pal);
    QFile f(pngPath + QStringLiteral(".json"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
}

bool MainWindow::loadSkinSidecar(const QString& pngPath, SkinForge::Plan* plan)
{
    QFile f(pngPath + QStringLiteral(".json"));
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QString txt = QString::fromUtf8(f.readAll());
    QString err;
    return SkinForge::parsePlan(txt, plan, &err);
}

void MainWindow::refreshSkinGallery()
{
    if (!m_skinGallery) return;
    m_skinGallery->clear();
    QDir d(skinStorageDir());
    if (!d.exists()) return;
    const QFileInfoList files = d.entryInfoList({ QStringLiteral("*.png") }, QDir::Files, QDir::Time);
    if (files.isEmpty()) {
        auto* it = new QListWidgetItem(QStringLiteral("还没有作品 — 生成第一张皮肤后会出现在这里"));
        it->setFlags(Qt::NoItemFlags);
        it->setForeground(QColor("#9a9fb0"));
        m_skinGallery->addItem(it);
        return;
    }
    for (const QFileInfo& fi : files) {
        QImage img(fi.absoluteFilePath());
        if (img.isNull()) continue;
        SkinForge::Plan p;
        const bool hasPlan = loadSkinSidecar(fi.absoluteFilePath(), &p);
        QListWidgetItem* it = new QListWidgetItem;
        it->setIcon(QIcon(QPixmap::fromImage(img.scaled(84, 84, Qt::KeepAspectRatio, Qt::FastTransformation))));
        it->setText(hasPlan ? p.name : fi.completeBaseName());
        it->setData(Qt::UserRole, fi.absoluteFilePath());
        it->setToolTip(fi.absoluteFilePath());
        it->setSizeHint(QSize(102, 106));
        m_skinGallery->addItem(it);
    }
}

void MainWindow::onSkinGalleryClicked(QListWidgetItem* item)
{
    if (!item) return;
    const QString path = item->data(Qt::UserRole).toString();
    if (path.isEmpty()) return;
    QImage img(path);
    if (img.isNull()) return;
    SkinForge::Plan p;
    const bool hasPlan = loadSkinSidecar(path, &p);
    if (!hasPlan) {
        p = SkinForge::fallbackPlan(item->text());
        p.name = item->text();
        p.description = QStringLiteral("历史作品（无方案文件）");
    }
    m_skinPlan = p;
    m_skinHasResult = true;
    m_skinImage = img;
    m_skinPreview->setStyleSheet(QString());
    m_skinPreview->setPixmap(QPixmap::fromImage(SkinForge::renderPreview(p).scaled(176, 352, Qt::KeepAspectRatio, Qt::FastTransformation)));
    m_skinRaw->setStyleSheet(QString());
    m_skinRaw->setPixmap(QPixmap::fromImage(img.scaled(160, 160, Qt::KeepAspectRatio, Qt::FastTransformation)));
    m_skinName->setText(p.name);
    m_skinDesc->setText(p.description);
    m_skinLastPath = path;
    m_skinSaved->setText(QStringLiteral("当前作品：") + QDir::toNativeSeparators(path));
    if (m_swatchLayout) {
        while (m_swatchLayout->count() > 0) {
            QLayoutItem* it = m_swatchLayout->takeAt(0);
            if (it->widget()) it->widget()->deleteLater();
            delete it;
        }
        m_swatchLayout->addStretch(1);
    }
    m_skinSaveBtn->setEnabled(true);
    m_skinOpenBtn->setEnabled(true);
    Ui::setStatus(m_skinStatus, QStringLiteral("已从作品墙载入：%1").arg(p.name), 0);
}

void MainWindow::saveSkinDialog()
{
    if (!m_skinHasResult || m_skinImage.isNull()) return;
    const QString docDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString defaultDir = docDir + QStringLiteral("/XCL work/skins");
    const QString suggested = defaultDir + QLatin1Char('/') + SkinForge::slugify(m_skinPlan.name) + QStringLiteral(".png");
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("导出皮肤 PNG"), suggested, QStringLiteral("PNG 图片 (*.png)"));
    if (path.isEmpty()) return;
    QString p = path;
    if (!p.endsWith(QStringLiteral(".png"), Qt::CaseInsensitive)) p += QStringLiteral(".png");
    if (!m_skinImage.save(p, "PNG")) {
        Ui::setStatus(m_skinStatus, QStringLiteral("导出失败：无法写入 ") + QDir::toNativeSeparators(p), 1);
        return;
    }
    m_skinLastPath = p;
    m_skinSaved->setText(QStringLiteral("已导出：") + QDir::toNativeSeparators(p));
    Ui::setStatus(m_skinStatus, QStringLiteral("✓ PNG 已导出：") + QDir::toNativeSeparators(p), 2);
}
