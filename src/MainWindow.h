#pragma once
// ============================================================
//  XCL work —— XCL 开发者工作台
//  登录/注册 · AI 选择 · 皮肤工坊 · Bug 猎手 · 模组工厂
// ============================================================
#include <QMainWindow>
#include <QImage>
#include <QString>
#include <QVector>

#include "AiService.h"
#include "SkinForge.h"
#include "ModFactory.h"

QString xclWorkSiteUrl();   // 默认 https://xclmc.cn（测试时可用 XCLWORK_SITE_URL 覆盖）

class QStackedWidget;
class QWidget;
class QLabel;
class QLineEdit;
class QTextEdit;
class QTextBrowser;
class QPlainTextEdit;
class QPushButton;
class QListWidget;
class QListWidgetItem;
class QComboBox;
class QCheckBox;
class QHBoxLayout;
class QVBoxLayout;
class QFrame;
class QScrollArea;
class AiClient;
class FluidButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;
    void runSelfTest(const QString& outDir);   // --selftest：真实控件 + mock AI 端到端自测并截图

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    bool nativeEvent(const QByteArray& eventType, void* message, qintptr* result) override;
#else
    bool nativeEvent(const QByteArray& eventType, void* message, long* result) override;
#endif
    void showEvent(QShowEvent* event) override;

private:
    // ---------- 外壳 ----------
    QWidget* buildAuthPage();
    QWidget* buildShell();
    QWidget* buildHomePage();
    QWidget* buildAiPage();
    QWidget* buildSkinPage();
    QWidget* buildBugPage();
    QWidget* buildModPage();
    QWidget* buildSettingsPage();
    void buildTitleBar();

    void showAuth();
    void enterWorkspace(const QString& username);
    void logout();
    void doLogin();
    void doRegister();
    void doForgotPassword();
    void switchPage(int index);
    void refreshHome();
    void refreshProviderChips();
    void updateProviderChipForCurrentPage();
    void openFolder(const QString& path);
    void copyText(const QString& text, QLabel* feedback = nullptr, const QString& okMsg = QString());

    // ---------- AI 选择 ----------
    void loadAiUi();
    Ai::Config collectAiUi() const;
    void saveAiUi(bool toast = true);
    void testProvider(const QString& providerId, QLabel* status, QPushButton* btn);
    void onTestFinished(const QString& providerId, QLabel* status, QPushButton* btn);
    void onTestFailed(const QString& providerId, QLabel* status, QPushButton* btn, const QString& msg);

    // ---------- 皮肤工坊 ----------
    void onSkinGenerate(bool offline);
    void onSkinStop();
    void onSkinFinished(const QString& content, const QString& reasoning);
    void onSkinFailed(const QString& msg);
    void showSkinPlan(const SkinForge::Plan& plan, bool fromAi);
    void updateSkinUi();
    void refreshSkinGallery();
    void onSkinGalleryClicked(QListWidgetItem* item);
    void saveSkinDialog();
    void writeSkinSidecar(const QString& pngPath);
    bool loadSkinSidecar(const QString& pngPath, SkinForge::Plan* plan);
    void addSwatch(const QColor& c);
    QString skinStorageDir() const;

    // ---------- Bug 猎手 ----------
    void refreshBugFiles();
    void updateBugSelInfo();
    void onBugRun();
    void onBugStop();
    void onBugFinished(const QString& content, const QString& reasoning);
    void onBugFailed(const QString& msg);
    void onBugExport();
    void onBugBrowse();

    // ---------- 模组工厂 ----------
    void onModNameEdited();
    void onModRun(bool offline);
    void onModStop();
    void onModFinished(const QString& content, const QString& reasoning);
    void onModFailed(const QString& msg);
    void onModBrowse();
    void finishModProject(const ModFactory::Generated& gen, bool offline, const QString& reasonLog);

    // ---------- 数据 ----------
    QWidget* m_root = nullptr;
    QWidget* m_titleBar = nullptr;
    QPushButton* m_btnMin = nullptr;
    QPushButton* m_btnMax = nullptr;
    QPushButton* m_btnClose = nullptr;
    QStackedWidget* m_rootStack = nullptr;
    QWidget* m_authPage = nullptr;
    QWidget* m_shell = nullptr;

    // 登录 / 注册
    QStackedWidget* m_authStack = nullptr;
    QPushButton* m_tabLogin = nullptr;
    QPushButton* m_tabRegister = nullptr;
    QLabel* m_authTitle = nullptr;
    QLabel* m_authSub = nullptr;
    QLineEdit* m_loginUser = nullptr;
    QLineEdit* m_loginPass = nullptr;
    QLineEdit* m_regUser = nullptr;
    QLineEdit* m_regPass = nullptr;
    QLineEdit* m_regPass2 = nullptr;
    QLabel* m_loginError = nullptr;
    QLabel* m_loginNotice = nullptr;
    QLabel* m_regError = nullptr;

    // 工作区外壳
    QStackedWidget* m_pages = nullptr;
    QVector<QPushButton*> m_navBtns;
    QLabel* m_pageTitle = nullptr;
    QLabel* m_pageSub = nullptr;
    QLabel* m_providerChip = nullptr;
    QLabel* m_sideAvatar = nullptr;
    QLabel* m_sideName = nullptr;
    int m_currentPage = 0;

    // 首页
    QLabel* m_homeHello = nullptr;
    QLabel* m_homeAiState = nullptr;
    QLabel* m_homeKeyState = nullptr;
    QLabel* m_homeSkinCount = nullptr;

    // AI 选择
    QComboBox* m_skinAiCombo = nullptr;
    QComboBox* m_bugAiCombo = nullptr;
    QComboBox* m_modAiCombo = nullptr;
    QLineEdit* m_xclBaseEdit = nullptr;
    QLineEdit* m_xclModelEdit = nullptr;
    QLineEdit* m_xclKeyEdit = nullptr;
    QLineEdit* m_dsBaseEdit = nullptr;
    QLineEdit* m_dsKeyEdit = nullptr;
    QLineEdit* m_customBaseEdit = nullptr;
    QLineEdit* m_customModelEdit = nullptr;
    QLineEdit* m_customKeyEdit = nullptr;
    QCheckBox* m_showKeys = nullptr;
    QLabel* m_aiStatus = nullptr;
    QLabel* m_xclTestStatus = nullptr;
    QLabel* m_dsTestStatus = nullptr;
    QLabel* m_customTestStatus = nullptr;
    QPushButton* m_xclTestBtn = nullptr;
    QPushButton* m_dsTestBtn = nullptr;
    QPushButton* m_customTestBtn = nullptr;
    AiClient* m_testClient = nullptr;
    QString m_testingProvider;

    // 皮肤工坊
    QTextEdit* m_skinPrompt = nullptr;
    QLabel* m_skinProviderChip = nullptr;
    QLabel* m_skinStatus = nullptr;
    QLabel* m_skinName = nullptr;
    QLabel* m_skinDesc = nullptr;
    QLabel* m_skinPreview = nullptr;
    QLabel* m_skinRaw = nullptr;
    QLabel* m_skinSaved = nullptr;
    QLabel* m_skinEmptyHint = nullptr;
    QListWidget* m_skinGallery = nullptr;
    QHBoxLayout* m_swatchLayout = nullptr;
    QWidget* m_skinResultBox = nullptr;
    FluidButton* m_skinGenBtn = nullptr;
    QPushButton* m_skinStopBtn = nullptr;
    QPushButton* m_skinOfflineBtn = nullptr;
    QPushButton* m_skinSaveBtn = nullptr;
    QPushButton* m_skinOpenBtn = nullptr;
    AiClient* m_skinClient = nullptr;
    SkinForge::Plan m_skinPlan;
    QImage m_skinImage;
    bool m_skinHasResult = false;
    bool m_skinStopped = false;
    bool m_skinBusy = false;
    QString m_skinLastPath;
    QString m_skinAccum;
    QString m_skinReason;
    quint32 m_skinSeed = 0;

    // Bug 猎手
    QLineEdit* m_bugRoot = nullptr;
    QListWidget* m_bugFiles = nullptr;
    QLabel* m_bugSelectionInfo = nullptr;
    QLabel* m_bugProviderChip = nullptr;
    QLabel* m_bugStatus = nullptr;
    QTextBrowser* m_bugView = nullptr;
    FluidButton* m_bugRunBtn = nullptr;
    QPushButton* m_bugStopBtn = nullptr;
    QPushButton* m_bugExportBtn = nullptr;
    QPushButton* m_bugBrowseBtn = nullptr;
    QPushButton* m_bugRefreshBtn = nullptr;
    AiClient* m_bugClient = nullptr;
    QString m_bugAccum;
    QString m_bugReason;
    QString m_bugFinal;
    QString m_bugXclLabel;
    bool m_bugBusy = false;
    bool m_bugStopped = false;
    bool m_bugHasResult = false;
    int m_bugIncluded = 0;

    // 模组工厂
    QLineEdit* m_modName = nullptr;
    QLineEdit* m_modId = nullptr;
    QLineEdit* m_modOut = nullptr;
    QTextEdit* m_modIdea = nullptr;
    QLabel* m_modProviderChip = nullptr;
    QLabel* m_modStatus = nullptr;
    QLabel* m_modPath = nullptr;
    QLabel* m_modSummary = nullptr;
    QLabel* m_modEmptyHint = nullptr;
    QListWidget* m_modFiles = nullptr;
    QWidget* m_modEmptyBox = nullptr;
    QWidget* m_modResultBox = nullptr;
    FluidButton* m_modRunBtn = nullptr;
    QPushButton* m_modStopBtn = nullptr;
    QPushButton* m_modOpenBtn = nullptr;
    QPushButton* m_modCopyBtn = nullptr;
    QPushButton* m_modOfflineBtn = nullptr;
    QPushButton* m_modBrowseBtn = nullptr;
    AiClient* m_modClient = nullptr;
    ModFactory::Request m_modRequest;
    ModFactory::Generated m_modGenerated;
    QString m_modAccum;
    QString m_modReason;
    QString m_modProjectDir;
    QString m_lastAutoId;
    bool m_modBusy = false;
    bool m_modStopped = false;
    bool m_modHasResult = false;
    bool m_modSpecMode = false;   // true = XCL AI / 无 Key 简易物品模式；false = DeepSeek 完整代码模式

    // 设置
    QLabel* m_setAvatar = nullptr;
    QLabel* m_setName = nullptr;
    QLabel* m_setDataDir = nullptr;
    QLabel* m_setAiSummary = nullptr;

    QString m_user;
    bool m_firstShow = true;
};
