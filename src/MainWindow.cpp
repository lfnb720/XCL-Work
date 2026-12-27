#include "MainWindow.h"
#include "UiHelpers.h"

#include <QApplication>
#include <QButtonGroup>
#include <QClipboard>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QFrame>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
#include <QShowEvent>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QUrl>
#include <QVBoxLayout>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#endif

#include "AuthStore.h"

static const QString kSiteUrl = QStringLiteral("https://xclmc.cn");

QString xclWorkSiteUrl()
{
    return qEnvironmentVariable("XCLWORK_SITE_URL", kSiteUrl);
}

// ==================================================================
//  构造 / 外壳
// ==================================================================
MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    setWindowTitle(QStringLiteral("XCL work · 开发者工作台"));
    setWindowIcon(QIcon(QStringLiteral(":/app.ico")));
    setWindowFlags(Qt::Window | Qt::FramelessWindowHint);
    setMinimumSize(1160, 760);
    resize(1320, 860);

    m_root = new QWidget(this);
    m_root->setObjectName(QStringLiteral("Root"));
    setCentralWidget(m_root);
    auto* rootL = new QVBoxLayout(m_root);
    rootL->setContentsMargins(0, 0, 0, 0);
    rootL->setSpacing(0);
    buildTitleBar();
    rootL->addWidget(m_titleBar);

    m_rootStack = new QStackedWidget(m_root);
    m_authPage = buildAuthPage();
    m_shell = buildShell();
    m_rootStack->addWidget(m_authPage);
    m_rootStack->addWidget(m_shell);
    rootL->addWidget(m_rootStack, 1);

    m_setDataDir->setText(AuthStore::dataDir());
    showAuth();
}

MainWindow::~MainWindow() = default;

void MainWindow::showEvent(QShowEvent* event)
{
    QMainWindow::showEvent(event);
    if (m_btnMax) m_btnMax->setText(isMaximized() ? QStringLiteral("❐") : QStringLiteral("□"));
    if (m_firstShow) {
        m_firstShow = false;
        if (QScreen* sc = screen()) {
            const QRect g = sc->availableGeometry();
            move(g.center() - rect().center());
        }
    }
}

void MainWindow::buildTitleBar()
{
    m_titleBar = new QWidget(this);
    m_titleBar->setObjectName(QStringLiteral("TitleBar"));
    m_titleBar->setFixedHeight(40);
    auto* h = new QHBoxLayout(m_titleBar);
    h->setContentsMargins(14, 0, 8, 0);
    h->setSpacing(8);

    auto* icon = new QLabel(m_titleBar);
    icon->setPixmap(QIcon(QStringLiteral(":/app.png")).pixmap(22, 22));
    icon->setFixedSize(22, 22);
    h->addWidget(icon);
    h->addWidget(Ui::label(QStringLiteral("XCL work"), QStringLiteral("TitleName"), m_titleBar));
    h->addWidget(Ui::label(QStringLiteral("开发者工作台"), QStringLiteral("TitlePill"), m_titleBar));
    h->addStretch(1);
    h->addWidget(Ui::label(QStringLiteral("v%1").arg(QCoreApplication::applicationVersion()), QStringLiteral("Hint"), m_titleBar));

    auto makeBtn = [&](const QString& text, const QString& obj, const QString& tip) {
        auto* b = new QPushButton(text, m_titleBar);
        b->setObjectName(obj);
        b->setCursor(Qt::PointingHandCursor);
        b->setToolTip(tip);
        b->setFocusPolicy(Qt::NoFocus);
        return b;
    };
    m_btnMin = makeBtn(QStringLiteral("—"), QStringLiteral("TitleMin"), QStringLiteral("最小化"));
    m_btnMax = makeBtn(QStringLiteral("□"), QStringLiteral("TitleMax"), QStringLiteral("最大化 / 还原"));
    m_btnClose = makeBtn(QStringLiteral("✕"), QStringLiteral("TitleClose"), QStringLiteral("关闭"));
    h->addWidget(m_btnMin);
    h->addWidget(m_btnMax);
    h->addWidget(m_btnClose);

    connect(m_btnMin, &QPushButton::clicked, this, &QWidget::showMinimized);
    connect(m_btnMax, &QPushButton::clicked, this, [this]() {
        if (isMaximized()) showNormal(); else showMaximized();
        if (m_btnMax) m_btnMax->setText(isMaximized() ? QStringLiteral("❐") : QStringLiteral("□"));
    });
    connect(m_btnClose, &QPushButton::clicked, this, &QWidget::close);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, qintptr* result)
#else
bool MainWindow::nativeEvent(const QByteArray& eventType, void* message, long* result)
#endif
{
#ifdef Q_OS_WIN
    if (eventType != "windows_generic_MSG" && eventType != "windows_dispatcher_MSG")
        return QMainWindow::nativeEvent(eventType, message, result);
    MSG* msg = static_cast<MSG*>(message);
    switch (msg->message) {
    case WM_NCHITTEST: {
        const qreal dpr = devicePixelRatioF();
        const QPoint screenPos(GET_X_LPARAM(msg->lParam), GET_Y_LPARAM(msg->lParam));
        const QRect rc = frameGeometry();
        const QPoint local((screenPos.x() / dpr) - rc.left(), (screenPos.y() / dpr) - rc.top());
        const int m = 6;
        if (!isMaximized()) {
            const bool left = local.x() < m;
            const bool right = local.x() > rc.width() - m;
            const bool top = local.y() < m;
            const bool bottom = local.y() > rc.height() - m;
            if (top && left) { *result = HTTOPLEFT; return true; }
            if (top && right) { *result = HTTOPRIGHT; return true; }
            if (bottom && left) { *result = HTBOTTOMLEFT; return true; }
            if (bottom && right) { *result = HTBOTTOMRIGHT; return true; }
            if (left) { *result = HTLEFT; return true; }
            if (right) { *result = HTRIGHT; return true; }
            if (top) { *result = HTTOP; return true; }
            if (bottom) { *result = HTBOTTOM; return true; }
        }
        auto hitWidget = [&](QWidget* w) -> bool {
            return w && w->isVisible() && QRect(w->mapTo(this, QPoint(0, 0)), w->size()).contains(local);
        };
        if (m_titleBar && m_titleBar->isVisible()
            && QRect(m_titleBar->mapTo(this, QPoint(0, 0)), m_titleBar->size()).contains(local)) {
            const bool overBtn = hitWidget(m_btnMin) || hitWidget(m_btnMax) || hitWidget(m_btnClose);
            if (!overBtn) { *result = HTCAPTION; return true; }
        }
        break;
    }
    case WM_NCLBUTTONDBLCLK:
        if (msg->wParam == HTCAPTION) {
            if (isMaximized()) showNormal(); else showMaximized();
            if (m_btnMax) m_btnMax->setText(isMaximized() ? QStringLiteral("❐") : QStringLiteral("□"));
            *result = 0;
            return true;
        }
        break;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(msg->lParam);
        const HMONITOR mon = MonitorFromWindow(msg->hwnd, MONITOR_DEFAULTTONEAREST);
        if (mon) {
            MONITORINFO mi{};
            mi.cbSize = sizeof(mi);
            if (GetMonitorInfo(mon, &mi)) {
                mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcWork.top;
            }
        }
        *result = 0;
        return true;
    }
    default:
        break;
    }
#endif
    return QMainWindow::nativeEvent(eventType, message, result);
}

// ==================================================================
//  登录 / 注册
// ==================================================================
QWidget* MainWindow::buildAuthPage()
{
    auto* page = new QWidget;
    page->setObjectName(QStringLiteral("AuthRoot"));
    page->setAttribute(Qt::WA_StyledBackground, true);
    auto* root = new QHBoxLayout(page);
    root->setContentsMargins(82, 42, 82, 40);
    root->setSpacing(56);

    // ---- 左侧品牌区 ----
    auto* left = new QVBoxLayout;
    left->setSpacing(0);
    auto* brandRow = new QHBoxLayout;
    brandRow->setSpacing(12);
    auto* logo = new QLabel(page);
    logo->setPixmap(QIcon(QStringLiteral(":/app.png")).pixmap(54, 54));
    logo->setFixedSize(54, 54);
    brandRow->addWidget(logo);
    auto* brandText = new QVBoxLayout;
    brandText->setSpacing(1);
    brandText->addWidget(Ui::label(QStringLiteral("XCL work"), QStringLiteral("AuthBrand"), page));
    auto* studio = Ui::label(QStringLiteral("D E V E L O P E R   S T U D I O"), QString(), page);
    studio->setStyleSheet(QStringLiteral("color: rgba(255,255,255,0.55); font-size: 9px; font-weight: 600; letter-spacing: 1px;"));
    brandText->addWidget(studio);
    brandRow->addLayout(brandText);
    brandRow->addStretch(1);
    left->addLayout(brandRow);
    left->addSpacing(70);
    auto* headline = Ui::label(QStringLiteral("把想法，\n做成模组。"), QStringLiteral("AuthHeadline"), page);
    headline->setTextFormat(Qt::PlainText);
    headline->setWordWrap(true);
    left->addWidget(headline);
    left->addSpacing(18);
    auto* tagline = Ui::wrapLabel(QStringLiteral("XCL work 是 XCL 的开发者工作台。\nAI 皮肤工坊、给 XCL 找 Bug、DeepSeek R1 模组工厂，一站做完。"), QStringLiteral("AuthTagline"), page);
    tagline->setStyleSheet(QStringLiteral("font-size: 14px; line-height: 20px;"));
    left->addWidget(tagline);
    left->addSpacing(28);
    auto* badges = new QHBoxLayout;
    badges->setSpacing(9);
    badges->addWidget(Ui::label(QStringLiteral("🎨  AI 皮肤"), QStringLiteral("AuthFeature"), page));
    badges->addWidget(Ui::label(QStringLiteral("🐞  找 Bug"), QStringLiteral("AuthFeature"), page));
    badges->addWidget(Ui::label(QStringLiteral("🏭  R1 模组工厂"), QStringLiteral("AuthFeature"), page));
    badges->addStretch(1);
    left->addLayout(badges);
    left->addStretch(1);
    auto* foot1 = Ui::wrapLabel(QStringLiteral("独立开发者工具 · 非 XCL 客户端组件"), QStringLiteral("AuthFooter"), page);
    left->addWidget(foot1);
    left->addSpacing(4);
    auto* foot2 = Ui::wrapLabel(QStringLiteral("本机账号 · 密码加盐哈希 · API Key 只存本机"), QStringLiteral("AuthFooter"), page);
    left->addWidget(foot2);
    root->addLayout(left, 1);

    // ---- 右侧登录卡片 ----
    auto* card = Ui::card(page, QStringLiteral("AuthCard"));
    card->setFixedWidth(448);
    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(34, 28, 34, 24);
    v->setSpacing(8);

    auto* brandMini = new QHBoxLayout;
    brandMini->setSpacing(8);
    auto* miniIcon = new QLabel(card);
    miniIcon->setPixmap(QIcon(QStringLiteral(":/app.png")).pixmap(26, 26));
    brandMini->addWidget(miniIcon);
    brandMini->addWidget(Ui::label(QStringLiteral("XCL work · 账号"), QStringLiteral("Hint"), card));
    brandMini->addStretch(1);
    v->addLayout(brandMini);
    v->addSpacing(2);
    m_authTitle = Ui::label(QStringLiteral("欢迎回来"), QStringLiteral("AuthTitle"), card);
    v->addWidget(m_authTitle);
    m_authSub = Ui::label(QStringLiteral("登录你的本地开发者账号，继续 XCL work。"), QStringLiteral("AuthSub"), card);
    m_authSub->setWordWrap(true);
    v->addWidget(m_authSub);
    v->addSpacing(8);

    auto* seg = Ui::card(card, QStringLiteral("Segmented"));
    auto* segL = new QHBoxLayout(seg);
    segL->setContentsMargins(4, 4, 4, 4);
    segL->setSpacing(4);
    m_tabLogin = new QPushButton(QStringLiteral("登录"), seg);
    m_tabRegister = new QPushButton(QStringLiteral("注册"), seg);
    for (auto* b : { m_tabLogin, m_tabRegister }) {
        b->setCheckable(true);
        b->setObjectName(QStringLiteral("SegTab"));
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(32);
        segL->addWidget(b, 1);
    }
    auto* tabGroup = new QButtonGroup(this);
    tabGroup->setExclusive(true);
    tabGroup->addButton(m_tabLogin, 0);
    tabGroup->addButton(m_tabRegister, 1);
    m_tabLogin->setChecked(true);
    v->addWidget(seg);
    v->addSpacing(4);

    m_authStack = new QStackedWidget(card);

    // ---------- 登录表单 ----------
    auto* loginW = new QWidget(m_authStack);
    auto* lv = new QVBoxLayout(loginW);
    lv->setContentsMargins(0, 4, 0, 0);
    lv->setSpacing(6);
    auto fieldLabel = [](const QString& t, QWidget* parent) {
        auto* l = Ui::label(t, QStringLiteral("FieldLabel"), parent);
        return l;
    };
    lv->addWidget(fieldLabel(QStringLiteral("用户名（你的昵称）"), loginW));
    m_loginUser = Ui::lineEdit(QStringLiteral("输入注册时的昵称"), loginW);
    m_loginUser->setMinimumHeight(38);
    lv->addWidget(m_loginUser);
    lv->addSpacing(4);
    lv->addWidget(fieldLabel(QStringLiteral("密码"), loginW));
    m_loginPass = Ui::lineEdit(QStringLiteral("输入密码"), loginW);
    m_loginPass->setEchoMode(QLineEdit::Password);
    m_loginPass->setMinimumHeight(38);
    lv->addWidget(m_loginPass);
    auto* forgotRow = new QHBoxLayout;
    forgotRow->addStretch(1);
    auto* forgotBtn = Ui::link(QStringLiteral("忘记密码？"), loginW);
    forgotBtn->setToolTip(QStringLiteral("跳转 XCL 官网查询 / 联系管理员"));
    forgotRow->addWidget(forgotBtn);
    lv->addLayout(forgotRow);
    auto* loginErrRow = new QHBoxLayout;
    m_loginError = Ui::wrapLabel(QString(), QStringLiteral("ErrorText"), loginW);
    m_loginError->setVisible(false);
    lv->addWidget(m_loginError);
    m_loginNotice = Ui::wrapLabel(QString(), QStringLiteral("InfoText"), loginW);
    m_loginNotice->setVisible(false);
    lv->addWidget(m_loginNotice);
    lv->addSpacing(4);
    auto* loginBtn = Ui::primary(QStringLiteral("登 录"), loginW, 160);
    loginBtn->setMinimumHeight(42);
    loginBtn->setObjectName(QStringLiteral("PrimaryButton"));
    lv->addWidget(loginBtn);
    auto* toReg = new QHBoxLayout;
    toReg->addStretch(1);
    toReg->addWidget(Ui::label(QStringLiteral("还没有账号？"), QStringLiteral("MutedText"), loginW));
    auto* toRegBtn = Ui::link(QStringLiteral("立即注册"), loginW);
    toReg->addWidget(toRegBtn);
    toReg->addStretch(1);
    lv->addSpacing(4);
    lv->addLayout(toReg);
    auto* loginPrivacy = Ui::wrapLabel(QStringLiteral("账号只保存在这台电脑上，不联网、不上传。"), QStringLiteral("Hint"), loginW);
    loginPrivacy->setAlignment(Qt::AlignCenter);
    lv->addWidget(loginPrivacy);
    m_authStack->addWidget(loginW);

    // ---------- 注册表单 ----------
    auto* regW = new QWidget(m_authStack);
    auto* rv = new QVBoxLayout(regW);
    rv->setContentsMargins(0, 4, 0, 0);
    rv->setSpacing(5);
    auto* nameLbl = fieldLabel(QStringLiteral("姓名 / 昵称（用户名）"), regW);
    rv->addWidget(nameLbl);
    m_regUser = Ui::lineEdit(QStringLiteral("起个昵称 — 请勿填写真实姓名"), regW);
    m_regUser->setMinimumHeight(36);
    rv->addWidget(m_regUser);
    auto* nameHint = Ui::wrapLabel(QStringLiteral("请勿使用真实姓名；这个昵称会显示在 XCL work 里（2–20 位，中文/字母/数字/_-）。"), QStringLiteral("Hint"), regW);
    rv->addWidget(nameHint);
    rv->addSpacing(1);
    rv->addWidget(fieldLabel(QStringLiteral("密码"), regW));
    m_regPass = Ui::lineEdit(QStringLiteral("至少 8 位"), regW);
    m_regPass->setEchoMode(QLineEdit::Password);
    m_regPass->setMinimumHeight(36);
    rv->addWidget(m_regPass);
    rv->addWidget(fieldLabel(QStringLiteral("确认密码（再输入一次）"), regW));
    m_regPass2 = Ui::lineEdit(QStringLiteral("再次输入刚才的密码"), regW);
    m_regPass2->setEchoMode(QLineEdit::Password);
    m_regPass2->setMinimumHeight(36);
    rv->addWidget(m_regPass2);
    rv->addSpacing(2);
    m_regError = Ui::wrapLabel(QString(), QStringLiteral("ErrorText"), regW);
    m_regError->setVisible(false);
    rv->addWidget(m_regError);
    auto* regBtn = Ui::primary(QStringLiteral("注 册 并 进 入"), regW, 180);
    regBtn->setMinimumHeight(42);
    rv->addSpacing(2);
    rv->addWidget(regBtn);
    auto* toLogin = new QHBoxLayout;
    toLogin->addStretch(1);
    toLogin->addWidget(Ui::label(QStringLiteral("已有账号？"), QStringLiteral("MutedText"), regW));
    auto* toLoginBtn = Ui::link(QStringLiteral("去登录"), regW);
    toLogin->addWidget(toLoginBtn);
    toLogin->addStretch(1);
    rv->addLayout(toLogin);
    auto* regPrivacy = Ui::wrapLabel(QStringLiteral("密码用 PBKDF2-HMAC-SHA256 + 随机盐哈希后保存在本机，不保存明文。"), QStringLiteral("Hint"), regW);
    regPrivacy->setAlignment(Qt::AlignCenter);
    rv->addWidget(regPrivacy);
    m_authStack->addWidget(regW);

    v->addWidget(m_authStack);
    v->addSpacing(6);
    auto* siteHint = Ui::wrapLabel(QStringLiteral("忘记密码？点「忘记密码？」会跳转 XCL 官网（xclmc.cn）查询。"), QStringLiteral("Hint"), card);
    siteHint->setAlignment(Qt::AlignCenter);
    v->addWidget(siteHint);
    root->addWidget(card, 0, Qt::AlignVCenter);
    root->addStretch(0);

    auto setMode = [this](int mode) {
        m_authStack->setCurrentIndex(mode);
        m_loginError->setVisible(false);
        m_regError->setVisible(false);
        m_loginNotice->setVisible(false);
        if (mode == 0) {
            m_authTitle->setText(QStringLiteral("欢迎回来"));
            m_authSub->setText(QStringLiteral("登录你的本地开发者账号，继续 XCL work。"));
        } else {
            m_authTitle->setText(QStringLiteral("创建 XCL work 账号"));
            m_authSub->setText(QStringLiteral("填一个昵称（不是真实姓名）和两次密码，账号只保存在本机。"));
        }
    };
    connect(m_tabLogin, &QPushButton::clicked, this, [setMode]() { setMode(0); });
    connect(m_tabRegister, &QPushButton::clicked, this, [setMode]() { setMode(1); });
    connect(toRegBtn, &QPushButton::clicked, this, [this, setMode]() { m_tabRegister->setChecked(true); setMode(1); m_regUser->setFocus(); });
    connect(toLoginBtn, &QPushButton::clicked, this, [this, setMode]() { m_tabLogin->setChecked(true); setMode(0); m_loginUser->setFocus(); });
    connect(forgotBtn, &QPushButton::clicked, this, &MainWindow::doForgotPassword);
    connect(loginBtn, &QPushButton::clicked, this, &MainWindow::doLogin);
    connect(regBtn, &QPushButton::clicked, this, &MainWindow::doRegister);
    connect(m_loginPass, &QLineEdit::returnPressed, this, &MainWindow::doLogin);
    connect(m_loginUser, &QLineEdit::returnPressed, this, [this]() { m_loginPass->setFocus(); });
    connect(m_regPass2, &QLineEdit::returnPressed, this, &MainWindow::doRegister);
    return page;
}

void MainWindow::showAuth()
{
    m_rootStack->setCurrentWidget(m_authPage);
    m_tabLogin->setChecked(true);
    m_authStack->setCurrentIndex(0);
    m_authTitle->setText(QStringLiteral("欢迎回来"));
    m_authSub->setText(QStringLiteral("登录你的本地开发者账号，继续 XCL work。"));
    if (m_loginUser && m_loginUser->text().trimmed().isEmpty())
        m_loginUser->setText(AuthStore::lastUsername());
    if (m_loginPass) m_loginPass->clear();
    if (m_regPass) m_regPass->clear();
    if (m_regPass2) m_regPass2->clear();
    if (m_regError) m_regError->setVisible(false);
    if (m_loginError) m_loginError->setVisible(false);
    if (m_loginNotice) m_loginNotice->setVisible(false);
    if (m_loginUser && m_loginUser->text().trimmed().isEmpty()) m_loginUser->setFocus();
    else if (m_loginPass) m_loginPass->setFocus();
}

void MainWindow::doLogin()
{
    m_loginError->setVisible(false);
    m_loginNotice->setVisible(false);
    QString err;
    const QString user = m_loginUser->text().trimmed();
    const QString pass = m_loginPass->text();
    if (AuthStore::authenticate(user, pass, &err)) {
        m_loginPass->clear();
        enterWorkspace(user);
    } else {
        m_loginError->setText(err);
        m_loginError->setVisible(true);
        m_loginPass->selectAll();
        m_loginPass->setFocus();
    }
}

void MainWindow::doRegister()
{
    m_regError->setVisible(false);
    const QString name = m_regUser->text().trimmed();
    const QString p1 = m_regPass->text();
    const QString p2 = m_regPass2->text();
    QString err;
    if (const QString e = AuthStore::validateUsername(name); !e.isEmpty()) {
        m_regError->setText(e);
        m_regError->setVisible(true);
        m_regUser->setFocus();
        return;
    }
    if (const QString e = AuthStore::validatePassword(p1); !e.isEmpty()) {
        m_regError->setText(e);
        m_regError->setVisible(true);
        m_regPass->setFocus();
        return;
    }
    if (p1 != p2) {
        m_regError->setText(QStringLiteral("两次输入的密码不一致，请重新确认。"));
        m_regError->setVisible(true);
        m_regPass2->selectAll();
        m_regPass2->setFocus();
        return;
    }
    if (!AuthStore::registerAccount(name, p1, &err)) {
        m_regError->setText(err);
        m_regError->setVisible(true);
        return;
    }
    m_regPass->clear();
    m_regPass2->clear();
    enterWorkspace(name);
}

void MainWindow::doForgotPassword()
{
    const QUrl url(xclWorkSiteUrl());
    QDesktopServices::openUrl(url);
    m_loginNotice->setText(QStringLiteral("已打开 XCL 官网：%1\n请在官网查询，或通过官网的反馈渠道联系管理员重置密码。").arg(url.toString()));
    m_loginNotice->setVisible(true);
    m_loginError->setVisible(false);
}

void MainWindow::enterWorkspace(const QString& username)
{
    m_user = username;
    const QString initial = username.isEmpty() ? QStringLiteral("X") : username.left(1).toUpper();
    if (m_sideAvatar) m_sideAvatar->setText(initial);
    if (m_sideName) m_sideName->setText(username);
    if (m_setAvatar) m_setAvatar->setText(initial);
    if (m_setName) m_setName->setText(username);
    m_rootStack->setCurrentWidget(m_shell);
    loadAiUi();
    refreshSkinGallery();
    refreshBugFiles();
    switchPage(0);
}

void MainWindow::logout()
{
    m_user.clear();
    showAuth();
}

// ==================================================================
//  工作区外壳
// ==================================================================
QWidget* MainWindow::buildShell()
{
    auto* shell = new QWidget;
    auto* root = new QHBoxLayout(shell);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ---------- 侧栏 ----------
    auto* side = new QFrame(shell);
    side->setObjectName(QStringLiteral("SideBar"));
    side->setFixedWidth(176);
    auto* sv = new QVBoxLayout(side);
    sv->setContentsMargins(14, 16, 14, 14);
    sv->setSpacing(4);

    auto* brandRow = new QHBoxLayout;
    brandRow->setSpacing(9);
    auto* logo = new QLabel(side);
    logo->setPixmap(QIcon(QStringLiteral(":/app.png")).pixmap(34, 34));
    logo->setFixedSize(34, 34);
    brandRow->addWidget(logo);
    auto* bt = new QVBoxLayout;
    bt->setSpacing(0);
    bt->addWidget(Ui::label(QStringLiteral("XCL work"), QStringLiteral("SideBrand"), side));
    bt->addWidget(Ui::label(QStringLiteral("DEVELOPER STUDIO"), QStringLiteral("SideBrandSmall"), side));
    brandRow->addLayout(bt);
    brandRow->addStretch(1);
    sv->addLayout(brandRow);
    sv->addSpacing(18);

    auto* secLabel = Ui::label(QStringLiteral("工作区"), QStringLiteral("Hint"), side);
    secLabel->setContentsMargins(10, 0, 0, 0);
    sv->addWidget(secLabel);
    sv->addSpacing(2);

    const QStringList navTexts = {
        QStringLiteral("🏠  工作台"),
        QStringLiteral("✨  AI 选择"),
        QStringLiteral("🎨  皮肤工坊"),
        QStringLiteral("🐞  Bug 猎手"),
        QStringLiteral("🏭  模组工厂"),
        QStringLiteral("⚙  设置"),
    };
    auto* navGroup = new QButtonGroup(this);
    navGroup->setExclusive(true);
    for (int i = 0; i < navTexts.size(); ++i) {
        auto* b = new QPushButton(navTexts.at(i), side);
        b->setObjectName(QStringLiteral("NavBtn"));
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        b->setMinimumHeight(40);
        navGroup->addButton(b, i);
        m_navBtns.append(b);
        sv->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, i]() { switchPage(i); });
    }
    sv->addStretch(1);

    auto* chip = new QFrame(side);
    chip->setObjectName(QStringLiteral("UserChip"));
    auto* cv = new QVBoxLayout(chip);
    cv->setContentsMargins(9, 9, 9, 8);
    cv->setSpacing(6);
    auto* cr = new QHBoxLayout;
    cr->setSpacing(8);
    m_sideAvatar = Ui::label(QStringLiteral("X"), QStringLiteral("Avatar"), chip);
    m_sideAvatar->setFixedSize(32, 32);
    m_sideAvatar->setAlignment(Qt::AlignCenter);
    cr->addWidget(m_sideAvatar);
    auto* nv = new QVBoxLayout;
    nv->setSpacing(0);
    m_sideName = Ui::label(QStringLiteral("开发者"), QStringLiteral("UserName"), chip);
    m_sideName->setMaximumWidth(88);
    nv->addWidget(m_sideName);
    nv->addWidget(Ui::label(QStringLiteral("本地开发者账号"), QStringLiteral("UserRole"), chip));
    cr->addLayout(nv, 1);
    cv->addLayout(cr);
    auto* logoutBtn = Ui::link(QStringLiteral("退出登录"), chip);
    logoutBtn->setStyleSheet(QStringLiteral("text-align:left; font-size:11px; color:#8a8fa3;"));
    cv->addWidget(logoutBtn);
    connect(logoutBtn, &QPushButton::clicked, this, &MainWindow::logout);
    sv->addWidget(chip);
    auto* ver = Ui::label(QStringLiteral("XCL work v%1 · 本机优先").arg(QCoreApplication::applicationVersion()), QStringLiteral("Hint"), side);
    ver->setAlignment(Qt::AlignCenter);
    sv->addWidget(ver);
    root->addWidget(side);

    // ---------- 内容区 ----------
    auto* content = new QWidget(shell);
    auto* contentV = new QVBoxLayout(content);
    contentV->setContentsMargins(22, 12, 22, 16);
    contentV->setSpacing(10);

    auto* top = new QHBoxLayout;
    top->setSpacing(10);
    auto* tv = new QVBoxLayout;
    tv->setSpacing(1);
    m_pageTitle = Ui::label(QStringLiteral("工作台"), QStringLiteral("PageTitle"), content);
    m_pageSub = Ui::label(QString(), QStringLiteral("PageSub"), content);
    tv->addWidget(m_pageTitle);
    tv->addWidget(m_pageSub);
    top->addLayout(tv);
    top->addStretch(1);
    m_providerChip = Ui::label(QStringLiteral("AI 就绪"), QStringLiteral("ProviderChip"), content);
    m_providerChip->setAlignment(Qt::AlignCenter);
    top->addWidget(m_providerChip);
    contentV->addLayout(top);

    m_pages = new QStackedWidget(content);
    m_pages->addWidget(buildHomePage());
    m_pages->addWidget(buildAiPage());
    m_pages->addWidget(buildSkinPage());
    m_pages->addWidget(buildBugPage());
    m_pages->addWidget(buildModPage());
    m_pages->addWidget(buildSettingsPage());
    contentV->addWidget(m_pages, 1);
    root->addWidget(content, 1);
    return shell;
}

void MainWindow::switchPage(int index)
{
    if (index < 0 || index >= m_pages->count()) return;
    m_currentPage = index;
    m_pages->setCurrentIndex(index);
    if (index < m_navBtns.size() && !m_navBtns.at(index)->isChecked()) m_navBtns.at(index)->setChecked(true);

    static const QStringList titles = {
        QStringLiteral("工作台"), QStringLiteral("AI 选择"), QStringLiteral("皮肤工坊"),
        QStringLiteral("Bug 猎手"), QStringLiteral("模组工厂"), QStringLiteral("设置")
    };
    static const QStringList subs = {
        QStringLiteral("XCL 开发者工作台 — 把想法做成现实"),
        QStringLiteral("为每个工具挑选最合适的 AI，并配置服务地址与 API Key"),
        QStringLiteral("让 XCL 的 AI 为大家生成 64×64 Minecraft 皮肤"),
        QStringLiteral("让 AI 给 XCL 找 Bug — 选择源码，输出可定位的审查报告"),
        QStringLiteral("DeepSeek R1 一键制作 Fabric 1.20.1 模组，写入你指定的目录"),
        QStringLiteral("账号、数据目录与关于 XCL work")
    };
    m_pageTitle->setText(titles.value(index));
    m_pageSub->setText(subs.value(index));
    updateProviderChipForCurrentPage();

    if (index == 0) refreshHome();
    else if (index == 1) loadAiUi();
    else if (index == 2) {
        refreshProviderChips();
        refreshSkinGallery();
    } else if (index == 3) {
        refreshProviderChips();
        if (m_bugFiles->count() == 0) refreshBugFiles();
        updateBugSelInfo();
    } else if (index == 4) {
        refreshProviderChips();
    } else if (index == 5) {
        if (m_setAvatar) m_setAvatar->setText(m_user.isEmpty() ? QStringLiteral("X") : m_user.left(1).toUpper());
        if (m_setName) m_setName->setText(m_user);
        if (m_setDataDir) m_setDataDir->setText(AuthStore::dataDir());
        const Ai::Config c = Ai::loadConfig();
        if (m_setAiSummary) {
            m_setAiSummary->setText(QStringLiteral("皮肤 → %1　·　Bug → %2　·　模组 → %3\nDeepSeek API Key：%4")
                .arg(Ai::providerLabel(c.skinProvider), Ai::providerLabel(c.bugProvider), Ai::providerLabel(c.modProvider),
                     c.dsKey.trimmed().isEmpty() ? QStringLiteral("未配置") : QStringLiteral("已配置（保存在本机）")));
        }
    }
}

void MainWindow::updateProviderChipForCurrentPage()
{
    if (!m_providerChip) return;
    const Ai::Config c = Ai::loadConfig();
    switch (m_currentPage) {
    case 0: m_providerChip->setText(QStringLiteral("3 个 AI 工具 · 把想法做成现实")); break;
    case 1: m_providerChip->setText(QStringLiteral("XCL AI · DeepSeek R1 · DeepSeek V3 · 自定义")); break;
    case 2: m_providerChip->setText(QStringLiteral("皮肤 AI：") + Ai::providerLabel(c.skinProvider)); break;
    case 3: m_providerChip->setText(QStringLiteral("Bug AI：") + Ai::providerLabel(c.bugProvider)); break;
    case 4: m_providerChip->setText(QStringLiteral("模组 AI：") + Ai::providerLabel(c.modProvider)); break;
    case 5: m_providerChip->setText(QStringLiteral("本地优先 · XCL work v%1").arg(QCoreApplication::applicationVersion())); break;
    default: break;
    }
}

void MainWindow::refreshProviderChips()
{
    const Ai::Config c = Ai::loadConfig();
    if (m_skinProviderChip) m_skinProviderChip->setText(QStringLiteral("使用 AI：") + Ai::providerLabel(c.skinProvider));
    if (m_bugProviderChip) m_bugProviderChip->setText(QStringLiteral("使用 AI：") + Ai::providerLabel(c.bugProvider));
    if (m_modProviderChip) m_modProviderChip->setText(QStringLiteral("使用 AI：") + Ai::providerLabel(c.modProvider));
    updateProviderChipForCurrentPage();
}

// ==================================================================
//  工具函数
// ==================================================================
void MainWindow::openFolder(const QString& path)
{
    if (path.trimmed().isEmpty()) return;
    QDir().mkpath(path);
    QDesktopServices::openUrl(QUrl::fromLocalFile(QDir(path).absolutePath()));
}

void MainWindow::copyText(const QString& text, QLabel* feedback, const QString& okMsg)
{
    QApplication::clipboard()->setText(text);
    if (feedback) {
        feedback->setObjectName(QStringLiteral("SuccessText"));
        feedback->setStyleSheet(QString());
        feedback->setText(okMsg.isEmpty() ? QStringLiteral("已复制到剪贴板") : okMsg);
        feedback->setVisible(true);
    }
}

// ==================================================================
//  首页
// ==================================================================
QWidget* MainWindow::buildHomePage()
{
    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(0, 0, 6, 0);
    v->setSpacing(14);

    auto* hero = Ui::card(content, QStringLiteral("HeroCard"));
    hero->setMinimumHeight(186);
    auto* hl = new QHBoxLayout(hero);
    hl->setContentsMargins(28, 22, 26, 22);
    hl->setSpacing(16);
    auto* hv = new QVBoxLayout;
    hv->setSpacing(6);
    hv->addWidget(Ui::label(QStringLiteral("XCL WORK · DEVELOPER CONSOLE"), QStringLiteral("HeroHello"), hero));
    m_homeHello = Ui::label(QStringLiteral("你好，开发者 👋"), QStringLiteral("HeroTitle"), hero);
    hv->addWidget(m_homeHello);
    auto* sub = Ui::wrapLabel(QStringLiteral("AI 皮肤工坊 · 给 XCL 找 Bug · DeepSeek R1 模组工厂 —— 把想法做成现实。"), QStringLiteral("HeroSub"), hero);
    hv->addWidget(sub);
    hv->addSpacing(6);
    auto* btns = new QHBoxLayout;
    btns->setSpacing(8);
    auto* bSkin = Ui::button(QStringLiteral("🎨 生成一款皮肤"), QStringLiteral("HeroBtnWhite"), hero);
    auto* bBug = Ui::button(QStringLiteral("🐞 给 XCL 找 Bug"), QStringLiteral("HeroBtnOutline"), hero);
    auto* bMod = Ui::button(QStringLiteral("🏭 去模组工厂"), QStringLiteral("HeroBtnOutline"), hero);
    for (auto* b : { bSkin, bBug, bMod }) { b->setMinimumHeight(34); b->setCursor(Qt::PointingHandCursor); btns->addWidget(b); }
    btns->addStretch(1);
    hv->addLayout(btns);
    hl->addLayout(hv, 1);
    auto* bigLogo = new QLabel(hero);
    bigLogo->setPixmap(QIcon(QStringLiteral(":/app.png")).pixmap(118, 118));
    bigLogo->setFixedSize(118, 118);
    hl->addWidget(bigLogo, 0, Qt::AlignVCenter);
    v->addWidget(hero);
    connect(bSkin, &QPushButton::clicked, this, [this]() { switchPage(2); });
    connect(bBug, &QPushButton::clicked, this, [this]() { switchPage(3); });
    connect(bMod, &QPushButton::clicked, this, [this]() { switchPage(4); });

    // 数据条
    auto* stats = new QHBoxLayout;
    stats->setSpacing(12);
    struct Stat { const char* value; const char* label; };
    const Stat st[] = {
        { "3", "个 AI 工具" },
        { "4", "种 AI 接入方式" },
        { "64×64", "Minecraft 经典皮肤" },
        { "1.20.1", "Fabric 模组装载" },
    };
    for (const Stat& s : st) {
        auto* box = Ui::card(content, QStringLiteral("StatBox"));
        auto* bv = new QVBoxLayout(box);
        bv->setContentsMargins(16, 12, 16, 12);
        bv->setSpacing(0);
        bv->addWidget(Ui::label(QString::fromUtf8(s.value), QStringLiteral("StatValue"), box));
        bv->addWidget(Ui::label(QString::fromUtf8(s.label), QStringLiteral("StatLabel"), box));
        stats->addWidget(box, 1);
    }
    v->addLayout(stats);

    // 工具卡片
    auto* cards = new QHBoxLayout;
    cards->setSpacing(12);
    auto makeToolCard = [&](const QString& emoji, const QString& title, const QString& desc,
                            const QString& linkText, int page) {
        auto* card = Ui::card(content, QStringLiteral("ToolCard"));
        card->setMinimumHeight(168);
        auto* cv = new QVBoxLayout(card);
        cv->setContentsMargins(18, 15, 18, 14);
        cv->setSpacing(6);
        auto* ic = Ui::label(emoji, QStringLiteral("ToolIcon"), card);
        ic->setFixedSize(46, 46);
        ic->setAlignment(Qt::AlignCenter);
        cv->addWidget(ic);
        cv->addWidget(Ui::label(title, QStringLiteral("CardTitle"), card));
        cv->addWidget(Ui::wrapLabel(desc, QStringLiteral("CardDesc"), card), 1);
        auto* l = Ui::button(linkText, QStringLiteral("CardLink"), card);
        connect(l, &QPushButton::clicked, this, [this, page]() { switchPage(page); });
        cv->addWidget(l);
        return card;
    };
    cards->addWidget(makeToolCard(QStringLiteral("🎨"), QStringLiteral("皮肤工坊"),
        QStringLiteral("输入一句灵感，XCL 的 AI 设计配色与风格，本地渲染 64×64 皮肤，可导出 PNG / 收藏到作品墙。"),
        QStringLiteral("打开皮肤工坊 →"), 2), 1);
    cards->addWidget(makeToolCard(QStringLiteral("🐞"), QStringLiteral("Bug 猎手"),
        QStringLiteral("选择 XCL 源文件，AI 帮你找空指针、竞态、路径与资源泄漏，输出带文件行号的修复建议。"),
        QStringLiteral("给 XCL 找 Bug →"), 3), 1);
    cards->addWidget(makeToolCard(QStringLiteral("🏭"), QStringLiteral("模组工厂"),
        QStringLiteral("不用 Key：XCL AI 设计简易物品模组（右键效果 + 合成配方）；填 Key 可让 DeepSeek R1 写完整源码。生成 Fabric 1.20.1 工程，写进你指定的目录。"),
        QStringLiteral("开始造模组 →"), 4), 1);
    v->addLayout(cards);

    // AI 状态条
    auto* banner = Ui::card(content, QStringLiteral("InfoBanner"));
    auto* bl = new QHBoxLayout(banner);
    bl->setContentsMargins(16, 10, 12, 10);
    bl->setSpacing(10);
    auto* bv = new QVBoxLayout;
    bv->setSpacing(2);
    m_homeAiState = Ui::label(QString(), QStringLiteral("InfoText"), banner);
    m_homeKeyState = Ui::label(QString(), QStringLiteral("Hint"), banner);
    bv->addWidget(m_homeAiState);
    bv->addWidget(m_homeKeyState);
    bl->addLayout(bv, 1);
    auto* goAi = Ui::link(QStringLiteral("去 AI 选择 →"), banner);
    bl->addWidget(goAi);
    connect(goAi, &QPushButton::clicked, this, [this]() { switchPage(1); });
    v->addWidget(banner);
    v->addStretch(1);

    auto* tip = Ui::label(QStringLiteral("XCL work %1 · AI 生成内容仅供参考，发布前请人工检查并在游戏里测试。").arg(QCoreApplication::applicationVersion()), QStringLiteral("Hint"), content);
    tip->setAlignment(Qt::AlignCenter);
    v->addWidget(tip);
    return Ui::scrollPage(content);
}

void MainWindow::refreshHome()
{
    if (!m_homeHello) return;
    m_homeHello->setText(QStringLiteral("你好，%1 👋 今天想造点什么？").arg(m_user.isEmpty() ? QStringLiteral("开发者") : m_user));
    const Ai::Config c = Ai::loadConfig();
    if (m_homeAiState) {
        m_homeAiState->setText(QStringLiteral("AI 配置：皮肤 → %1　·　Bug → %2　·　模组 → %3")
            .arg(Ai::providerLabel(c.skinProvider), Ai::providerLabel(c.bugProvider), Ai::providerLabel(c.modProvider)));
    }
    if (m_homeKeyState) {
        QStringList bits;
        bits << (c.dsKey.trimmed().isEmpty() ? QStringLiteral("DeepSeek Key：未配置（模组工厂默认用 DeepSeek R1，需要先填写）")
                                           : QStringLiteral("DeepSeek Key：已配置"));
        bits << QStringLiteral("XCL AI：%1").arg(c.xclBase);
        bits << QStringLiteral("账号：%1").arg(m_user);
        m_homeKeyState->setText(bits.join(QStringLiteral("　·　")));
    }
}

// ==================================================================
//  设置
// ==================================================================
QWidget* MainWindow::buildSettingsPage()
{
    auto* content = new QWidget;
    auto* v = new QVBoxLayout(content);
    v->setContentsMargins(0, 0, 6, 0);
    v->setSpacing(12);

    auto* account = Ui::card(content);
    auto* ah = new QHBoxLayout(account);
    ah->setContentsMargins(20, 16, 20, 16);
    ah->setSpacing(12);
    m_setAvatar = Ui::label(QStringLiteral("X"), QStringLiteral("Avatar"), account);
    m_setAvatar->setFixedSize(48, 48);
    m_setAvatar->setAlignment(Qt::AlignCenter);
    m_setAvatar->setStyleSheet(QStringLiteral("font-size:18px; border-radius:24px;"));
    ah->addWidget(m_setAvatar);
    auto* av = new QVBoxLayout;
    av->setSpacing(2);
    m_setName = Ui::label(QStringLiteral("开发者"), QStringLiteral("CardTitle"), account);
    av->addWidget(m_setName);
    av->addWidget(Ui::label(QStringLiteral("本地开发者账号 · 密码以 PBKDF2-HMAC-SHA256 加盐哈希保存"), QStringLiteral("MutedText"), account));
    ah->addLayout(av, 1);
    auto* outBtn = Ui::secondary(QStringLiteral("退出登录"), account);
    ah->addWidget(outBtn);
    connect(outBtn, &QPushButton::clicked, this, &MainWindow::logout);
    v->addWidget(account);

    auto* dataCard = Ui::card(content);
    auto* dv = new QVBoxLayout(dataCard);
    dv->setContentsMargins(20, 16, 20, 16);
    dv->setSpacing(8);
    dv->addWidget(Ui::label(QStringLiteral("数据与隐私"), QStringLiteral("CardTitle"), dataCard));
    auto* pathRow = new QHBoxLayout;
    m_setDataDir = Ui::label(AuthStore::dataDir(), QStringLiteral("MutedText"), dataCard);
    m_setDataDir->setTextInteractionFlags(Qt::TextSelectableByMouse);
    pathRow->addWidget(m_setDataDir, 1);
    auto* openDataBtn = Ui::mini(QStringLiteral("打开数据目录"), dataCard);
    pathRow->addWidget(openDataBtn);
    dv->addLayout(pathRow);
    connect(openDataBtn, &QPushButton::clicked, this, [this]() { openFolder(AuthStore::dataDir()); });
    auto* d1 = Ui::wrapLabel(QStringLiteral("· 账号（accounts.json）、生成的皮肤作品（skins/）与本地配置都在这个目录。\n"
                                            "· 账号与密码不上传；密码只保存加盐哈希，忘记密码请到 XCL 官网查询 / 联系管理员。\n"
            "· AI 请求会直接发送到你选择的服务（XCL AI / DeepSeek / 自定义）；DeepSeek API Key 以明文保存在本机数据目录的 settings.ini 中，请勿共用电脑时泄露。\n"
                                            "· XCL work 不会把源码、皮肤提示词或账号发送给 XCL 官方服务器。"),
                                 QStringLiteral("MutedText"), dataCard);
    d1->setStyleSheet(QStringLiteral("font-size:12px; line-height:18px;"));
    dv->addWidget(d1);
    v->addWidget(dataCard);

    auto* aiCard = Ui::card(content);
    auto* aiv = new QVBoxLayout(aiCard);
    aiv->setContentsMargins(20, 16, 20, 16);
    aiv->setSpacing(8);
    auto* aiHead = new QHBoxLayout;
    aiHead->addWidget(Ui::label(QStringLiteral("AI 配置"), QStringLiteral("CardTitle"), aiCard));
    aiHead->addStretch(1);
    auto* goAi = Ui::link(QStringLiteral("去 AI 选择修改 →"), aiCard);
    aiHead->addWidget(goAi);
    aiv->addLayout(aiHead);
    m_setAiSummary = Ui::wrapLabel(QString(), QStringLiteral("MutedText"), aiCard);
    aiv->addWidget(m_setAiSummary);
    connect(goAi, &QPushButton::clicked, this, [this]() { switchPage(1); });
    v->addWidget(aiCard);

    auto* about = Ui::card(content);
    auto* abv = new QVBoxLayout(about);
    abv->setContentsMargins(20, 16, 20, 16);
    abv->setSpacing(6);
    abv->addWidget(Ui::label(QStringLiteral("关于 XCL work"), QStringLiteral("CardTitle"), about));
    auto* abt = Ui::wrapLabel(QStringLiteral("XCL work v%1 — XCL 的开发者工作台，延续 XCL 的紫色玻璃卡片、侧栏与液态按钮风格。\n"
                                            "独立项目，不是 XCL 启动器组件；与 XCL 共享官网 https://xclmc.cn。\n"
                                            "AI 默认使用 XCL AI 云端服务（免费额度/积分规则以官网为准），也可配置 DeepSeek 或自定义 OpenAI 兼容服务；API Key 只保存在本机。").arg(QCoreApplication::applicationVersion()),
                              QStringLiteral("MutedText"), about);
    abv->addWidget(abt);
    auto* aboutRow = new QHBoxLayout;
    auto* siteBtn = Ui::secondary(QStringLiteral("打开 XCL 官网"), about);
    auto* copyVer = Ui::secondary(QStringLiteral("复制版本信息"), about);
    aboutRow->addWidget(siteBtn);
    aboutRow->addWidget(copyVer);
    aboutRow->addStretch(1);
    abv->addLayout(aboutRow);
    connect(siteBtn, &QPushButton::clicked, this, [this]() { QDesktopServices::openUrl(QUrl(xclWorkSiteUrl())); });
    connect(copyVer, &QPushButton::clicked, this, [this]() { copyText(QStringLiteral("XCL work %1 · XCL 开发者工作台").arg(QCoreApplication::applicationVersion()), nullptr); });
    v->addWidget(about);
    v->addStretch(1);
    return Ui::scrollPage(content);
}
