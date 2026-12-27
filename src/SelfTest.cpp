#include "MainWindow.h"
#include "AuthStore.h"
#include "AiService.h"
#include "ModFactory.h"
#include "SkinForge.h"

#include <QApplication>
#include <QComboBox>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPixmap>
#include <QPushButton>
#include <QSettings>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTextEdit>
#include <QThread>
#include <QTimer>
#include <QUrl>
#include <functional>

class UrlCapture : public QObject {
    Q_OBJECT
public:
    QUrl last;
    int count = 0;
public slots:
    void handle(const QUrl& u) { last = u; ++count; }
};

// ==================================================================
//  --selftest：真实控件 + mock AI 的端到端自测；输出截图与 selftest.log
// ==================================================================
void MainWindow::runSelfTest(const QString& outDir)
{
    QDir().mkpath(outDir);
    QFile logFile(outDir + QStringLiteral("/selftest.log"));
    logFile.open(QIODevice::WriteOnly | QIODevice::Truncate);
    auto logLine = [&](const QString& s) {
        const QByteArray line = (s + QLatin1Char('\n')).toUtf8();
        logFile.write(line);
        logFile.flush();
    };
    logLine(QStringLiteral("=== XCL work selftest · ") + QDateTime::currentDateTime().toString(Qt::ISODate) + QStringLiteral(" ==="));
    int passed = 0, failed = 0;
    auto check = [&](bool ok, const QString& name, const QString& detail = QString()) {
        if (ok) ++passed; else ++failed;
        const QString line = QStringLiteral("%1 %2%3").arg(ok ? QStringLiteral("[PASS]") : QStringLiteral("[FAIL]"), name,
                                                           detail.isEmpty() ? QString() : QStringLiteral("  ·  ") + detail);
        logLine(line);
    };
    auto waitMs = [&](int ms) {
        QElapsedTimer t; t.start();
        while (t.elapsed() < ms) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 30);
            QThread::msleep(20);
        }
    };
    auto pumpUntil = [&](const std::function<bool()>& cond, int timeoutMs) -> bool {
        QElapsedTimer t; t.start();
        while (t.elapsed() < timeoutMs) {
            if (cond()) return true;
            QCoreApplication::processEvents(QEventLoop::AllEvents, 40);
            QThread::msleep(25);
        }
        return cond();
    };
    auto shot = [&](const QString& name) {
        waitMs(180);
        QCoreApplication::processEvents(QEventLoop::AllEvents, 60);
        const QPixmap pm = m_root->grab();
        const QString path = outDir + QLatin1Char('/') + name;
        const bool ok = pm.save(path);
        logLine(QStringLiteral("[shot] %1  %2×%3  %4").arg(name).arg(pm.width()).arg(pm.height()).arg(ok ? QStringLiteral("saved") : QStringLiteral("FAILED")));
        return path;
    };

    // 保存并稍后恢复用户设置（AI 配置 / 上次用户名 / 输出目录）
    const Ai::Config oldCfg = Ai::loadConfig();
    check(oldCfg.skinProvider == QLatin1String("xcl") && oldCfg.bugProvider == QLatin1String("xcl") && oldCfg.modProvider == QLatin1String("xcl"),
          QStringLiteral("默认无 Key：皮肤 / Bug / 模组工厂都选 XCL AI"), oldCfg.skinProvider + QLatin1Char('/') + oldCfg.bugProvider + QLatin1Char('/') + oldCfg.modProvider);
    QSettings settings(AuthStore::settingsFile(), QSettings::IniFormat);
    const QVariant oldLast = settings.value(QStringLiteral("work/lastUser"));
    const QVariant oldOut = settings.value(QStringLiteral("work/mod/outDir"));
    const QVariant oldSite = settings.value(QStringLiteral("work/test/marker"));

    // ---------- 1. 登录 / 注册 ----------
    waitMs(500);
    check(m_rootStack->currentWidget() == m_authPage, QStringLiteral("启动进入登录页"));
    check(xclWorkSiteUrl() == QLatin1String("https://xclmc.cn"), QStringLiteral("忘记密码跳转官网常量正确"), xclWorkSiteUrl());
    bool hasForgot = false;
    for (auto* b : m_authPage->findChildren<QPushButton*>())
        if (b->text().contains(QStringLiteral("忘记密码"))) hasForgot = true;
    check(hasForgot, QStringLiteral("登录页存在「忘记密码？」入口"));
    shot(QStringLiteral("01-login.png"));
    {
        UrlCapture cap;
        QDesktopServices::setUrlHandler(QStringLiteral("https"), &cap, "handle");
        for (auto* b : m_authPage->findChildren<QPushButton*>())
            if (b->text().contains(QStringLiteral("忘记密码"))) { b->click(); break; }
        waitMs(200);
        QDesktopServices::unsetUrlHandler(QStringLiteral("https"));
        check(cap.count == 1 && cap.last.toString() == QLatin1String("https://xclmc.cn"),
              QStringLiteral("点击「忘记密码？」跳转 XCL 官网查询"), cap.last.toString());
        check(m_loginNotice->isVisible() && m_loginNotice->text().contains(QStringLiteral("xclmc.cn")),
              QStringLiteral("忘记密码页内提示官网地址与查询方式"));
        shot(QStringLiteral("01b-forgot-password.png"));
    }

    m_tabRegister->click();
    waitMs(150);
    m_regUser->setText(QStringLiteral("夜航星"));
    m_regPass->setText(QStringLiteral("Xclwork2026"));
    m_regPass2->setText(QStringLiteral("Xclwork2027"));
    doRegister();
    waitMs(250);
    check(m_regError->isVisible() && m_regError->text().contains(QStringLiteral("不一致")), QStringLiteral("注册：两次密码不一致会被拦截"), m_regError->text());
    shot(QStringLiteral("02-register-error.png"));

    m_regPass2->setText(QStringLiteral("Xclwork2026"));
    doRegister();
    const bool registered = pumpUntil([this]() { return m_rootStack->currentWidget() == m_shell; }, 5000);
    check(registered, QStringLiteral("注册成功并进入工作台"), m_user);
    waitMs(500);
    shot(QStringLiteral("03-home.png"));

    logout();
    waitMs(250);
    check(m_rootStack->currentWidget() == m_authPage, QStringLiteral("退出登录回到登录页"));
    m_tabLogin->click();
    waitMs(80);
    m_loginUser->setText(QStringLiteral("夜航星"));
    m_loginPass->setText(QStringLiteral("WrongPass999"));
    doLogin();
    waitMs(350);
    check(m_loginError->isVisible() && m_loginError->text().contains(QStringLiteral("密码")), QStringLiteral("错误密码会提示"), m_loginError->text());
    m_loginPass->setText(QStringLiteral("Xclwork2026"));
    doLogin();
    const bool loggedIn = pumpUntil([this]() { return m_rootStack->currentWidget() == m_shell; }, 5000);
    check(loggedIn, QStringLiteral("正确密码登录成功"));

    // ---------- 2. AI 选择 + 自定义（mock）连接测试 ----------
    switchPage(1);
    waitMs(350);
    shot(QStringLiteral("04-ai-select.png"));
    for (auto* combo : { m_skinAiCombo, m_bugAiCombo, m_modAiCombo })
        combo->setCurrentIndex(qMax(0, combo->findData(QStringLiteral("custom"))));
    m_customBaseEdit->setText(QStringLiteral("http://127.0.0.1:8099/v1"));
    m_customModelEdit->setText(QStringLiteral("mock-r1"));
    m_customKeyEdit->clear();
    saveAiUi(true);
    waitMs(120);
    const Ai::Config mockCfg = Ai::loadConfig();
    check(mockCfg.skinProvider == QLatin1String("custom") && mockCfg.bugProvider == QLatin1String("custom")
              && mockCfg.modProvider == QLatin1String("custom"),
          QStringLiteral("三个工具的 AI 选择已保存"), QStringLiteral("skin=%1 bug=%2 mod=%3").arg(mockCfg.skinProvider, mockCfg.bugProvider, mockCfg.modProvider));
    testProvider(QStringLiteral("custom"), m_customTestStatus, m_customTestBtn);
    const bool tested = pumpUntil([this]() { return m_testClient && !m_testClient->busy(); }, 15000);
    check(tested && m_customTestStatus->text().contains(QStringLiteral("连接成功")), QStringLiteral("AI 连接测试成功（mock）"), m_customTestStatus->text());
    shot(QStringLiteral("05-ai-tested.png"));

    // ---------- 3. 皮肤工坊 ----------
    switchPage(2);
    waitMs(350);
    m_skinPrompt->setPlainText(QStringLiteral("紫色猫耳赛博少女，星辉发卡，亮紫霓虹，紫色眼睛"));
    onSkinGenerate(false);
    const bool skinDone = pumpUntil([this]() { return !m_skinBusy && m_skinHasResult; }, 25000);
    check(skinDone, QStringLiteral("AI 皮肤方案生成成功"), m_skinPlan.name + QStringLiteral(" / ") + m_skinStatus->text());
    check(m_skinImage.width() == 64 && m_skinImage.height() == 64, QStringLiteral("生成 64×64 皮肤 PNG"), QStringLiteral("%1×%2").arg(m_skinImage.width()).arg(m_skinImage.height()));
    check(m_skinPlan.name == QStringLiteral("紫夜星语"), QStringLiteral("AI 返回的皮肤方案 JSON 被解析"), m_skinPlan.name);
    check(QFileInfo::exists(m_skinLastPath), QStringLiteral("皮肤自动收藏到作品墙"), QDir::toNativeSeparators(m_skinLastPath));
    waitMs(300);
    shot(QStringLiteral("06-skin.png"));

    // 离线快速生成（验证 fallback + 作品墙第二条）
    m_skinPrompt->setPlainText(QStringLiteral("樱色和风巫女"));
    onSkinGenerate(true);
    waitMs(600);
    check(m_skinHasResult && m_skinPlan.pattern == QLatin1String("sakura"), QStringLiteral("离线快速生成可用"), m_skinPlan.name);
    check(m_skinGallery->count() >= 1 && !m_skinGallery->item(0)->data(Qt::UserRole).toString().isEmpty(), QStringLiteral("作品墙列出已生成皮肤"),
          QStringLiteral("count=%1").arg(m_skinGallery->count()));
    // 重新载入 AI 生成的那张（最新的是离线那张，点第二张）
    if (m_skinGallery->count() >= 2) {
        QListWidgetItem* target = nullptr;
        for (int i = 0; i < m_skinGallery->count(); ++i) {
            if (m_skinGallery->item(i)->text() == QStringLiteral("紫夜星语")) target = m_skinGallery->item(i);
        }
        if (target) onSkinGalleryClicked(target);
    }
    {
        // 真实 XCL AI（1.7B）曾输出过这种文字版方案：必须也能被解析，而不是报「不是 JSON」。
        const QString prose = QStringLiteral(
            "名字：星核瞳孔 | 星核眼影\n\n描述：紫色猫耳赛博少女，星辉发卡，亮紫霓虹，紫色眼睛。\n\n"
            "风格：cyber / sakura / starry；图案：stars；耳朵：true；配色：hair: #8000FF，outfit: #8000FF，"
            "trim: #8000FF，skin: #E679FF，eyes: #8000FF，pants: #8000FF，shoes: #8000FF。");
        SkinForge::Plan pp;
        QString perr;
        const bool ok = SkinForge::parsePlan(prose, &pp, &perr);
        check(ok && pp.name == QStringLiteral("星核瞳孔") && pp.pattern == QStringLiteral("stars") && pp.ears,
              QStringLiteral("XCL AI 文字方案可回退解析（非 JSON）"), perr.isEmpty() ? pp.name : perr);
        check(pp.skin != QColor(QStringLiteral("#E679FF")) && pp.eyes != pp.hair,
              QStringLiteral("文字方案配色清理：霓虹肤色/重合眼睛被修正"), pp.skin.name() + QStringLiteral(" / ") + pp.eyes.name());
    }

    // ---------- 4. Bug 猎手 ----------
    switchPage(3);
    waitMs(400);
    check(m_bugFiles->count() >= 2, QStringLiteral("Bug 猎手列出 XCL 源文件"), QStringLiteral("count=%1").arg(m_bugFiles->count()));
    int checkedCount = 0;
    for (int i = 0; i < m_bugFiles->count(); ++i)
        if ((m_bugFiles->item(i)->flags() & Qt::ItemIsUserCheckable) && m_bugFiles->item(i)->checkState() == Qt::Checked) ++checkedCount;
    check(checkedCount >= 1, QStringLiteral("默认勾选待审查文件"), QStringLiteral("checked=%1").arg(checkedCount));
    shot(QStringLiteral("07-bug-before.png"));
    onBugRun();
    const bool bugDone = pumpUntil([this]() { return !m_bugBusy; }, 30000);
    check(bugDone && m_bugHasResult && !m_bugFinal.isEmpty(), QStringLiteral("给 XCL 找 Bug 生成审查报告"), QStringLiteral("%1 字 · %2").arg(m_bugFinal.size()).arg(m_bugStatus->text()));
    check(m_bugFinal.contains(QStringLiteral("发现的问题")) && (m_bugFinal.contains(QStringLiteral("SafePath.cpp")) || m_bugFinal.contains(QStringLiteral("CrashAnalyzer.cpp"))),
          QStringLiteral("报告含严重级别与 文件:行号 定位"));
    {
        QFile rep(outDir + QStringLiteral("/bug-report-test.md"));
        if (rep.open(QIODevice::WriteOnly | QIODevice::Truncate)) rep.write(m_bugFinal.toUtf8());
    }
    check(QFileInfo(outDir + QStringLiteral("/bug-report-test.md")).size() > 50, QStringLiteral("审查报告可保存为 Markdown"));
    waitMs(300);
    shot(QStringLiteral("08-bug-report.png"));

    // ---------- 5. 模组工厂（AI + 离线模板） ----------
    switchPage(4);
    waitMs(350);
    m_modName->setText(QStringLiteral("星辉法杖"));
    onModNameEdited();
    waitMs(80);
    check(m_modId->text().startsWith(QStringLiteral("mod_")), QStringLiteral("中文模组名自动生成合法 Mod ID"), m_modId->text());
    {
        // 真实 XCL AI 1.7B 的回复：不是合法 JSON，但字段可读；必须能解析并换成干净提示语。
        const ModFactory::Request rr = ModFactory::makeRequest(QStringLiteral("星辉法杖"), QStringLiteral("右键 10 秒夜视"));
        const QString loose = QStringLiteral(
            "{\"summary\":\"右键发射星辉火球与潜行辅助\"}；itemName: 星辉法杖；itemId: mod_5444f_star_staff；"
            "effect: night_vision；duration: 10；line: 右键使用时的中文提示；recipe: true");
        ModFactory::ItemSpec sp;
        const bool ok = ModFactory::parseItemSpec(loose, rr, &sp);
        check(ok && sp.itemName == QStringLiteral("星辉法杖") && sp.effect == QStringLiteral("night_vision")
                  && sp.duration == 10 && sp.line != QStringLiteral("右键使用时的中文提示")
                  && sp.summary.contains(QStringLiteral("夜视")) && !sp.summary.contains(QStringLiteral("火球")),
              QStringLiteral("XCL AI 非严格 JSON 的物品设计可解析、摘要不夸大"),
              ok ? sp.itemName + QStringLiteral(" / ") + sp.itemId + QStringLiteral(" / ") + sp.line : QStringLiteral("parse failed"));
    }
    const QString modsOut = outDir + QStringLiteral("/mods-test");
    const QString offlineOut = outDir + QStringLiteral("/mods-offline");
    m_modOut->setText(QDir::toNativeSeparators(modsOut));
    m_modIdea->setPlainText(QStringLiteral("做一个「星辉法杖」物品：右键向前发射星辉火球，消耗 5 点经验；潜行右键获得 10 秒夜视；用下界之星和木棍合成。"));
    onModRun(false);
    const bool modDone = pumpUntil([this]() { return !m_modBusy && m_modHasResult; }, 40000);
    check(modDone, QStringLiteral("DeepSeek R1（mock）一键制作模组并写入指定目录"), m_modProjectDir.isEmpty() ? m_modStatus->text() : m_modProjectDir);
    if (!m_modProjectDir.isEmpty()) {
        const QString root = m_modProjectDir;
        check(QDir(root).exists(), QStringLiteral("输出目录已创建"), QDir::toNativeSeparators(root));
        check(QFileInfo::exists(root + QStringLiteral("/build.gradle")) && QFileInfo::exists(root + QStringLiteral("/settings.gradle")) && QFileInfo::exists(root + QStringLiteral("/gradle.properties")),
              QStringLiteral("Gradle 脚手架已生成"));
        check(QFileInfo::exists(root + QStringLiteral("/gradlew.bat")) && QFileInfo::exists(root + QStringLiteral("/gradle/wrapper/gradle-wrapper.jar")),
              QStringLiteral("Gradle wrapper 已生成"));
        const QString fmPath = root + QStringLiteral("/src/main/resources/fabric.mod.json");
        QFile fm(fmPath);
        QJsonParseError pe{};
        const QJsonDocument fd = QJsonDocument::fromJson(fm.open(QIODevice::ReadOnly) ? fm.readAll() : QByteArray(), &pe);
        const QJsonObject fo = fd.object();
        check(fd.isObject() && fo.value(QStringLiteral("id")).toString() == m_modRequest.modId && pe.error == QJsonParseError::NoError,
              QStringLiteral("fabric.mod.json 合法且 mod id 正确"), m_modRequest.modId);
        const QString mainPath = root + QStringLiteral("/src/main/java/") + m_modRequest.packageName.split(QLatin1Char('.')).join(QLatin1Char('/')) + QLatin1Char('/') + m_modRequest.mainClass + QStringLiteral(".java");
        QFile mj(mainPath);
        const QString mjs = mj.open(QIODevice::ReadOnly) ? QString::fromUtf8(mj.readAll()) : QString();
        check(QFileInfo::exists(mainPath) && mjs.contains(QStringLiteral("implements ModInitializer")) && mjs.contains(QStringLiteral("Registry.register")),
              QStringLiteral("AI 主类源码写入正确路径"), m_modRequest.packageName + QLatin1Char('.') + m_modRequest.mainClass);
        check(mjs.contains(QStringLiteral("StatusEffects.NIGHT_VISION")) && mjs.contains(QStringLiteral("getItemCooldownManager")),
              QStringLiteral("XCL AI 简易模式：右键夜视 + 冷却代码已生成"));
        check(QFileInfo::exists(root + QStringLiteral("/src/main/resources/assets/") + m_modRequest.modId + QStringLiteral("/lang/en_us.json")),
              QStringLiteral("生成的资源文件也写入"));
        check(QFileInfo::exists(root + QStringLiteral("/src/main/resources/assets/") + m_modRequest.modId + QStringLiteral("/models/item/star_wand.json"))
                  && QFileInfo::exists(root + QStringLiteral("/src/main/resources/assets/") + m_modRequest.modId + QStringLiteral("/textures/item/star_wand.png")),
              QStringLiteral("物品模型与贴图已生成"));
        check(QFileInfo::exists(root + QStringLiteral("/src/main/resources/data/") + m_modRequest.modId + QStringLiteral("/recipes/star_wand.json")),
              QStringLiteral("合成配方 JSON 已生成"));
        check(m_modSummary->text().contains(QStringLiteral("星辉法杖")) && m_modSummary->text().contains(QStringLiteral("夜视")),
              QStringLiteral("XCL AI 设计的物品名 / 效果进入 README 摘要"), m_modSummary->text());
        check(QFileInfo::exists(root + QStringLiteral("/README.md")), QStringLiteral("生成 README / 构建说明"));
    }
    waitMs(350);
    shot(QStringLiteral("09-mod-factory.png"));

    // 离线模板
    m_modName->setText(QStringLiteral("离线模板测试"));
    onModNameEdited();
    m_modOut->setText(QDir::toNativeSeparators(offlineOut));
    m_modIdea->setPlainText(QStringLiteral("验证离线模板能生成可构建工程"));
    onModRun(true);
    waitMs(800);
    check(m_modHasResult && !m_modProjectDir.isEmpty() && QFileInfo::exists(m_modProjectDir + QStringLiteral("/build.gradle"))
              && QFileInfo::exists(m_modProjectDir + QStringLiteral("/gradlew.bat")),
          QStringLiteral("本地模板（无 AI / 无 Key）可用"), QDir::toNativeSeparators(m_modProjectDir));

    // ---------- 6. 设置 / 作品墙 ----------
    switchPage(5);
    waitMs(300);
    shot(QStringLiteral("10-settings.png"));
    switchPage(2);
    waitMs(300);
    const int skinCount = QDir(AuthStore::dataDir() + QStringLiteral("/skins")).entryList({ QStringLiteral("*.png") }, QDir::Files).size();
    check(skinCount >= 2, QStringLiteral("本机作品墙保存了 2 张皮肤 PNG"), QStringLiteral("count=%1").arg(skinCount));

    // ---------- 收尾：恢复用户设置 ----------
    Ai::saveConfig(oldCfg);
    if (oldLast.isValid()) settings.setValue(QStringLiteral("work/lastUser"), oldLast); else settings.remove(QStringLiteral("work/lastUser"));
    if (oldOut.isValid()) settings.setValue(QStringLiteral("work/mod/outDir"), oldOut); else settings.remove(QStringLiteral("work/mod/outDir"));
    if (oldSite.isValid()) settings.setValue(QStringLiteral("work/test/marker"), oldSite);
    settings.sync();

    logLine(QStringLiteral("=== RESULT: %1 passed, %2 failed ===").arg(passed).arg(failed));
    logFile.close();
    QTimer::singleShot(150, qApp, [failed]() { QCoreApplication::exit(failed > 0 ? 1 : 0); });
}

#include "SelfTest.moc"
