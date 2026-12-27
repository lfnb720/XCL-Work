#include "FluidButton.h"

#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QCursor>
#include <QFontMetrics>
#include <QEvent>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <cmath>

namespace {

inline QColor mixc(const QColor& a, const QColor& b, qreal t)
{
    t = qBound<qreal>(0.0, t, 1.0);
    return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * t,
                            a.greenF() + (b.greenF() - a.greenF()) * t,
                            a.blueF() + (b.blueF() - a.blueF()) * t,
                            a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}
inline QColor lighten(const QColor& c, qreal amt) { return mixc(c, Qt::white, amt); }
inline QColor darken(const QColor& c, qreal amt) { return mixc(c, Qt::black, amt); }
inline QColor withA(QColor c, int a) { c.setAlpha(qBound(0, a, 255)); return c; }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
inline QPointF eventPos(QMouseEvent* e) { return e->position(); }
#else
inline QPointF eventPos(QMouseEvent* e) { return e->pos(); }
#endif

} // namespace

FluidButton::FluidButton(QWidget* parent) : QPushButton(parent)
{
    setMouseTracking(true);
    setAttribute(Qt::WA_Hover, true);

    m_hoverAnim = new QVariantAnimation(this);
    m_hoverAnim->setDuration(180);
    m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_hoverAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { m_hoverV = v.toReal(); update(); });

    m_pressAnim = new QVariantAnimation(this);
    connect(m_pressAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { m_pressV = v.toReal(); update(); });

    m_sheenAnim = new QVariantAnimation(this);
    m_sheenAnim->setDuration(640);
    m_sheenAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_sheenAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { m_sheenV = v.toReal(); update(); });

    m_rippleAnim = new QVariantAnimation(this);
    m_rippleAnim->setDuration(480);
    m_rippleAnim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_rippleAnim, &QVariantAnimation::valueChanged, this,
            [this](const QVariant& v) { m_rippleV = v.toReal(); update(); });
}

FluidButton::FluidButton(const QString& text, QWidget* parent)
    : FluidButton(parent)
{
    setText(text);
}

FluidButton::~FluidButton() = default;

FluidButton::Kind FluidButton::kind() const
{
    const QString n = objectName();
    if (n == QLatin1String("PrimaryButton")) return Kind::Primary;
    if (n == QLatin1String("LaunchButton")) return Kind::Launch;
    if (n == QLatin1String("DangerButton")) return Kind::Danger;
    if (n == QLatin1String("GhostButton")) return Kind::Ghost;
    if (n == QLatin1String("ToolCard")) return Kind::ToolCard;
    if (n == QLatin1String("TitleButton")) return Kind::Title;
    if (n == QLatin1String("CloseButton")) return Kind::Close;
    if (n == QLatin1String("UpdateBadge")) return Kind::Badge;
    return Kind::Standard;
}

bool FluidButton::isDarkLook() const
{
    const QPalette pal = palette();
    switch (kind()) {
    case Kind::Ghost:
    case Kind::Danger:
    case Kind::Title:
    case Kind::Close:
        // 这些按钮的背景是透明的，调色板里 Button 的 alpha=0；
        // 只能靠文字色的明暗判断（浅色文字 = 深色主题）
        return pal.color(QPalette::ButtonText).lightness() > 170;
    case Kind::Primary:
    case Kind::Launch:
        return false;   // 品牌紫色 / 主按钮：两套主题共用一套发光玻璃
    default:
        return pal.color(QPalette::Button).lightness() < 120;
    }
}

void FluidButton::stopAllAnimations()
{
    if (m_hoverAnim) m_hoverAnim->stop();
    if (m_pressAnim) m_pressAnim->stop();
    if (m_sheenAnim) m_sheenAnim->stop();
    if (m_rippleAnim) m_rippleAnim->stop();
    m_hoverV = 0.0;
    m_pressV = 0.0;
    m_sheenV = 0.0;
    m_rippleV = 0.0;
    m_hovering = false;
}

void FluidButton::animateHover(qreal target, int ms)
{
    if (!m_hoverAnim) return;
    m_hoverAnim->stop();
    m_hoverAnim->setStartValue(m_hoverV);
    m_hoverAnim->setEndValue(target);
    m_hoverAnim->setDuration(ms);
    m_hoverAnim->setEasingCurve(QEasingCurve::OutCubic);
    m_hoverAnim->start();
}

void FluidButton::animatePress(qreal target, int ms, bool bounce)
{
    if (!m_pressAnim) return;
    m_pressAnim->stop();
    m_pressAnim->setStartValue(m_pressV);
    m_pressAnim->setEndValue(target);
    m_pressAnim->setDuration(ms);
    if (bounce) {
        QEasingCurve ec(QEasingCurve::OutBack);
        ec.setOvershoot(1.65);
        m_pressAnim->setEasingCurve(ec);
    } else {
        m_pressAnim->setEasingCurve(QEasingCurve::OutCubic);
    }
    m_pressAnim->start();
}

void FluidButton::startSheen()
{
    if (!m_sheenAnim) return;
    m_sheenAnim->stop();
    m_sheenV = 0.0;
    m_sheenAnim->setStartValue(0.0);
    m_sheenAnim->setEndValue(1.0);
    m_sheenAnim->setDuration(640);
    m_sheenAnim->setEasingCurve(QEasingCurve::OutCubic);
    m_sheenAnim->start();
}

void FluidButton::playTap()
{
    if (!isEnabled()) return;
    // 快速挤压 → 弹性回弹（模拟 iOS 的弹性按压反馈）
    m_rippleV = 0.0;
    m_ripplePos = QPointF(width() * 0.5, height() * 0.5);
    m_rippleAnim->stop();
    m_rippleAnim->setStartValue(0.0);
    m_rippleAnim->setEndValue(1.0);
    m_rippleAnim->setDuration(480);
    m_rippleAnim->setEasingCurve(QEasingCurve::OutCubic);
    m_rippleAnim->start();
    m_pressV = 1.0;
    animatePress(0.0, 560, true);
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void FluidButton::enterEvent(QEnterEvent* e)
#else
void FluidButton::enterEvent(QEvent* e)
#endif
{
    if (isEnabled()) {
        m_hovering = true;
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        m_mousePos = e->position();
#else
        m_mousePos = mapFromGlobal(QCursor::pos());
#endif
        animateHover(1.0, 170);
        startSheen();
    }
    QPushButton::enterEvent(e);
}

void FluidButton::leaveEvent(QEvent* e)
{
    m_hovering = false;
    if (isEnabled())
        animateHover(0.0, 230);
    QPushButton::leaveEvent(e);
}

void FluidButton::mousePressEvent(QMouseEvent* e)
{
    if (e->button() == Qt::LeftButton && isEnabled()) {
        m_ripplePos = eventPos(e);
        m_rippleV = 0.0;
        m_rippleAnim->stop();
        m_rippleAnim->setStartValue(0.0);
        m_rippleAnim->setEndValue(1.0);
        m_rippleAnim->setDuration(480);
        m_rippleAnim->setEasingCurve(QEasingCurve::OutCubic);
        m_rippleAnim->start();

        animatePress(1.0, 70, false);
        update();
    }
    QPushButton::mousePressEvent(e);
}

void FluidButton::mouseReleaseEvent(QMouseEvent* e)
{
    QPushButton::mouseReleaseEvent(e);
    if (e->button() == Qt::LeftButton && isEnabled()) {
        // 松手：OutBack 回弹（会略微过冲，像 iOS 的弹性）
        animatePress(0.0, 520, true);
        if (!underMouse()) {
            m_hovering = false;
            animateHover(0.0, 230);
        }
    }
}

void FluidButton::mouseMoveEvent(QMouseEvent* e)
{
    m_mousePos = eventPos(e);
    if (m_hovering) update();
    QPushButton::mouseMoveEvent(e);
}

void FluidButton::keyPressEvent(QKeyEvent* e)
{
    if ((e->key() == Qt::Key_Space || e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        && isEnabled()
        && !e->isAutoRepeat()) {
        animatePress(1.0, 70, false);
    }
    QPushButton::keyPressEvent(e);
}

void FluidButton::keyReleaseEvent(QKeyEvent* e)
{
    if ((e->key() == Qt::Key_Space || e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter)
        && isEnabled()
        && !e->isAutoRepeat()) {
        animatePress(0.0, 520, true);
    }
    QPushButton::keyReleaseEvent(e);
}

void FluidButton::changeEvent(QEvent* e)
{
    if (e->type() == QEvent::EnabledChange) {
        if (!isEnabled()) {
            stopAllAnimations();
        } else {
            if (underMouse()) animateHover(1.0, 170);
        }
        update();
    } else if (e->type() == QEvent::StyleChange || e->type() == QEvent::PaletteChange
               || e->type() == QEvent::FontChange) {
        update();
    }
    QPushButton::changeEvent(e);
}

// ============================================================
//  绘制
// ============================================================
void FluidButton::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing, true);

    const Kind k = kind();
    const bool en = isEnabled();
    const bool dark = isDarkLook();
    const qreal hv = en ? qBound<qreal>(0.0, m_hoverV, 1.0) : 0.0;
    // isDown() 兜底：回车触发默认按钮 (animateClick) / 键盘触发时也有按压反馈
    const qreal pvRaw = en ? qMax(m_pressV, isDown() ? 0.85 : 0.0) : 0.0;
    const qreal pv = qBound<qreal>(-0.25, pvRaw, 1.25);
    const qreal pvPos = qMax<qreal>(0.0, pv);

    QRectF body = QRectF(rect()).adjusted(2.2, 1.6, -2.2, -3.0);
    if (body.width() < 3.0 || body.height() < 3.0) return;
    const qreal radius = (k == Kind::ToolCard) ? 16.0 : body.height() * 0.5;
    const QColor textCol = palette().color(QPalette::ButtonText);
    const QColor accent = dark ? QColor(0x9b, 0x8c, 0xff) : QColor(0x6c, 0x5c, 0xe7);

    // ---- 扁平按钮（分页箭头等）：平时透明，悬停时浮出一层玻璃 ----
    if (isFlat() && k == Kind::Standard) {
        QColor fg = textCol;
        if (en && hv > 0.01) {
            const QColor fill = dark ? QColor(68, 75, 91, int(215 * hv))
                                     : QColor(232, 234, 245, int(240 * hv));
            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(body, radius, radius);
            fg = mixc(fg, dark ? Qt::white : QColor(0x5a, 0x4b, 0xd4), hv);
        }
        if (!en) fg.setAlpha(105);
        p.setPen(fg);
        p.setFont(font());
        p.drawText(body, Qt::AlignCenter, text());
        return;
    }

    // ---- 禁用态：低对比玻璃，不发光、不缩放 ----
    if (!en) {
        const QColor b = palette().color(QPalette::Button);
        const QColor t = textCol;
        const bool bd = (b.alpha() > 0) ? (b.lightness() < 128)
                                        : (palette().color(QPalette::WindowText).lightness() > 170);
        if (b.alpha() > 0) {
            QLinearGradient g(body.topLeft(), body.bottomLeft());
            g.setColorAt(0.0, lighten(b, 0.14));
            g.setColorAt(0.55, b);
            g.setColorAt(1.0, darken(b, 0.08));
            p.setPen(Qt::NoPen);
            p.setBrush(g);
            p.drawRoundedRect(body, radius, radius);
            p.setBrush(Qt::NoBrush);
            p.setPen(QPen(bd ? withA(Qt::white, 30) : withA(QColor(0x9a, 0xa0, 0xb0), 80), 1.0));
            p.drawRoundedRect(body.adjusted(0.6, 0.6, -0.6, -0.6), radius, radius);
        }
        QFont tf = font();
        if (k == Kind::Launch) tf.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
        p.setFont(tf);
        p.setPen(t);
        const QString shown = QFontMetrics(tf).elidedText(
            text(), Qt::ElideRight, qMax(8, int(body.width() - 16)));
        p.drawText(body.adjusted(8, 0, -8, 0), Qt::AlignCenter, shown);
        return;
    }

    // ---- 根据变体决定玻璃配色 ----
    QColor top, mid, bot, rimTop, rimBot, glow = accent;
    qreal glowA = 0.0;
    qreal bodyOpacity = 1.0;     // Title/Close 平时完全透明，悬停时才浮出

    switch (k) {
    case Kind::Primary: {
        const QColor base(0x6c, 0x5c, 0xe7);
        top = lighten(base, 0.34 + 0.04 * hv);
        mid = lighten(base, 0.06 + 0.05 * hv);
        bot = darken(base, 0.16 - 0.02 * hv);
        rimTop = withA(Qt::white, 150 + int(70 * hv));
        rimBot = withA(Qt::white, 22);
        glow = lighten(base, 0.2);
        glowA = 36 + 34 * hv + 18 * pvPos;
        break;
    }
    case Kind::Launch: {
        top = mixc(QColor(0xa2, 0x95, 0xff), QColor(0xb9, 0xae, 0xff), 0.25 + 0.30 * hv);
        mid = mixc(QColor(0x74, 0x62, 0xf2), QColor(0x80, 0x6e, 0xfa), hv);
        bot = mixc(QColor(0x53, 0x3f, 0xd2), QColor(0x60, 0x4c, 0xe6), hv);
        rimTop = withA(Qt::white, 170 + int(55 * hv));
        rimBot = withA(QColor(0x2a, 0x1e, 0x80), 130);
        glow = QColor(0x7b, 0x68, 0xff);
        glowA = 46 + 40 * hv + 18 * pvPos;
        break;
    }
    case Kind::Danger: {
        const QColor red = textCol;
        if (dark) {
            top = mixc(QColor(70, 40, 45), red, 0.12);
            mid = mixc(QColor(50, 30, 33), red, 0.08);
            bot = mixc(QColor(38, 23, 26), red, 0.06);
        } else {
            top = mixc(QColor(255, 250, 250), red, 0.03);
            mid = mixc(QColor(255, 243, 243), red, 0.04);
            bot = mixc(QColor(255, 233, 233), red, 0.06);
        }
        if (hv > 0) {
            top = mixc(top, red, 0.10 * hv);
            mid = mixc(mid, red, 0.12 * hv);
            bot = mixc(bot, red, 0.12 * hv);
        }
        rimTop = dark ? withA(mixc(Qt::white, red, 0.4), 160) : withA(QColor(0xff, 0xbe, 0xc0), 220);
        rimBot = dark ? withA(Qt::black, 110) : withA(red, 80);
        glow = red;
        glowA = 8 * hv + 10 * pvPos;
        break;
    }
    case Kind::Ghost: {
        if (dark) {
            top = QColor(63, 70, 86); mid = QColor(45, 50, 61); bot = QColor(36, 41, 50);
        } else {
            top = QColor(255, 255, 255); mid = QColor(249, 250, 254); bot = QColor(238, 240, 248);
        }
        top = mixc(top, accent, (dark ? 0.15 : 0.10) * hv);
        mid = mixc(mid, accent, (dark ? 0.15 : 0.10) * hv);
        bot = mixc(bot, accent, (dark ? 0.13 : 0.08) * hv);
        top.setAlpha(dark ? 215 : 228);
        mid.setAlpha(dark ? 215 : 225);
        bot.setAlpha(dark ? 225 : 230);
        rimTop = dark ? withA(Qt::white, 60 + int(80 * hv)) : withA(Qt::white, 255);
        rimBot = dark ? withA(Qt::black, 110) : withA(QColor(0x9a, 0xa1, 0xb8), 110);
        glow = accent;
        glowA = 8 * hv + 10 * pvPos;
        break;
    }
    case Kind::ToolCard: {
        const QColor base = palette().color(QPalette::Button);
        if (dark) {
            top = lighten(base, 0.10 + 0.04 * hv);
            mid = lighten(base, 0.03 + 0.02 * hv);
            bot = darken(base, 0.10);
        } else {
            top = QColor(255, 255, 255);
            mid = QColor(252, 252, 255);
            bot = mixc(base, QColor(0xee, 0xf0, 0xf7), 0.7);
            top = mixc(top, accent, 0.03 * hv);
            mid = mixc(mid, accent, 0.045 * hv);
            bot = mixc(bot, accent, 0.06 * hv);
        }
        rimTop = dark ? withA(Qt::white, 50 + int(70 * hv)) : withA(Qt::white, 255);
        rimBot = dark ? withA(Qt::black, 110) : withA(QColor(0x9a, 0xa1, 0xb8), 90);
        glow = accent;
        glowA = 10 + 26 * hv + 12 * pvPos;
        break;
    }
    case Kind::Title:
    case Kind::Close: {
        bodyOpacity = qBound<qreal>(0.0, hv + 0.4 * pvPos, 1.0);
        if (k == Kind::Close) {
            top = QColor(0xff, 0x7b, 0x7e);
            mid = QColor(0xff, 0x5a, 0x5e);
            bot = QColor(0xe8, 0x3d, 0x43);
            rimTop = withA(Qt::white, 150);
            rimBot = withA(QColor(0x8c, 0x1f, 0x23), 120);
            glow = QColor(0xff, 0x4d, 0x4f);
            glowA = 44 * hv;
        } else {
            top = dark ? QColor(0x3a, 0x40, 0x4d) : QColor(0xef, 0xf0, 0xf4);
            mid = dark ? QColor(0x2d, 0x32, 0x3c) : QColor(0xe6, 0xe8, 0xef);
            bot = dark ? QColor(0x25, 0x29, 0x32) : QColor(0xdb, 0xdd, 0xe6);
            rimTop = dark ? withA(Qt::white, 70) : withA(Qt::white, 255);
            rimBot = dark ? withA(Qt::black, 100) : withA(QColor(0x9a, 0xa1, 0xb8), 90);
            glow = accent;
            glowA = 18 * hv;
        }
        break;
    }
    case Kind::Badge: {
        const QColor base = palette().color(QPalette::Button);
        top = lighten(base, dark ? 0.16 : 0.35);
        mid = base;
        bot = darken(base, dark ? 0.10 : 0.06);
        if (hv > 0) {
            top = lighten(top, 0.08 * hv);
            mid = lighten(mid, 0.08 * hv);
            bot = lighten(bot, 0.05 * hv);
        }
        rimTop = dark ? withA(Qt::white, 70) : withA(Qt::white, 255);
        rimBot = dark ? withA(Qt::black, 110) : withA(accent, 70);
        glow = accent;
        glowA = 10 + 22 * hv;
        break;
    }
    case Kind::Standard:
    default: {
        top = dark ? QColor(0x3e, 0x45, 0x53) : QColor(0xff, 0xff, 0xff);
        mid = dark ? QColor(0x2c, 0x31, 0x3c) : QColor(0xf3, 0xf4, 0xfa);
        bot = dark ? QColor(0x22, 0x26, 0x2f) : QColor(0xe5, 0xe8, 0xf1);
        top = mixc(top, accent, (dark ? 0.10 : 0.08) * hv);
        mid = mixc(mid, accent, (dark ? 0.12 : 0.10) * hv);
        bot = mixc(bot, accent, (dark ? 0.12 : 0.10) * hv);
        rimTop = dark ? withA(Qt::white, 74 + int(58 * hv)) : withA(Qt::white, 255);
        rimBot = dark ? withA(Qt::black, 120) : withA(QColor(0x9a, 0xa1, 0xb8), 105);
        glow = accent;
        glowA = 14 * hv + 10 * pvPos;
        break;
    }
    }

    // ---- 变换：悬停微微抬升 + 按压弹性缩放 ----
    const qreal scale = 1.0 + 0.010 * hv
                        - ((k == Kind::ToolCard) ? 0.030 : 0.060) * pv;
    const QPointF center(width() * 0.5, height() * 0.5);
    p.save();
    p.translate(center);
    p.scale(scale, scale);
    p.translate(-center);
    p.translate(0.0, -1.2 * hv);

    p.save();
    p.setOpacity(p.opacity() * bodyOpacity);

    // 柔和投影
    p.setPen(Qt::NoPen);
    for (int i = 2; i >= 1; --i) {
        const QColor sh = dark ? QColor(0, 0, 0, int((48 + 40 * hv) / i))
                               : QColor(20, 24, 45, int((14 + 22 * hv) / i));
        p.setBrush(sh);
        const qreal e = i * 0.7;
        p.drawRoundedRect(body.translated(0, 1.0 + 1.1 * hv).adjusted(-e, -e, e, e),
                          radius + e, radius + e);
    }

    // 彩色辉光（primary / launch / hover 时浮起）
    if (glowA > 0.5) {
        for (int i = 3; i >= 1; --i) {
            QColor g = glow;
            g.setAlpha(int(qBound<qreal>(0.0, glowA / (i * 1.5), 255.0)));
            p.setBrush(g);
            const qreal e = i * 0.55;
            p.drawRoundedRect(body.adjusted(-e, -e + 0.4, e, e + 0.4), radius + e, radius + e);
        }
    }

    // 玻璃主体
    QLinearGradient bg(body.topLeft(), body.bottomLeft());
    bg.setColorAt(0.0, top);
    bg.setColorAt(0.5, mid);
    bg.setColorAt(1.0, bot);
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(body, radius, radius);

    QPainterPath clip;
    clip.addRoundedRect(body, radius, radius);
    p.save();
    p.setClipPath(clip);

    // 顶部高光带（大块紫玻璃少加一点白，避免悬停时文字对比度下降）
    const bool bigGlass = (k == Kind::Launch || k == Kind::Primary);
    QLinearGradient gloss(body.topLeft(), QPointF(body.left(), body.top() + body.height() * 0.62));
    gloss.setColorAt(0.0, QColor(255, 255, 255, dark ? 34 : (bigGlass ? 64 : 120)));
    gloss.setColorAt(0.55, QColor(255, 255, 255, dark ? 10 : (bigGlass ? 18 : 34)));
    gloss.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.fillRect(body, gloss);

    // 随鼠标移动的反光（液态玻璃的小高光）
    if (hv > 0.01 && body.contains(m_mousePos)) {
        QRadialGradient spec(m_mousePos, qMax(body.width(), body.height()) * 0.95);
        const qreal specScale = bigGlass ? 0.45 : 1.0;
        spec.setColorAt(0.0, QColor(255, 255, 255, int((dark ? 58 : 130) * hv * specScale)));
        spec.setColorAt(0.6, QColor(255, 255, 255, int((dark ? 14 : 30) * hv * specScale)));
        spec.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(body, spec);
    }

    // 斜向扫光（悬停时扫过一次）
    if (m_sheenV > 0.001 && m_sheenV < 0.999) {
        const qreal w = body.width();
        const qreal sw = qMax<qreal>(36.0, w * 0.26);
        const qreal x = body.left() - sw + (w + sw * 2.0) * m_sheenV;
        QLinearGradient sg(x - sw, body.top(), x + sw, body.bottom());
        sg.setColorAt(0.0, QColor(255, 255, 255, 0));
        sg.setColorAt(0.5, QColor(255, 255, 255, dark ? 46 : (bigGlass ? 70 : 115)));
        sg.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(body, sg);
    }

    // 点击水波纹
    if (m_rippleV > 0.001 && m_rippleV < 0.999) {
        const qreal maxR = std::hypot(body.width(), body.height());
        QRadialGradient rg(m_ripplePos, qMax<qreal>(1.0, maxR * m_rippleV));
        const qreal fade = 1.0 - m_rippleV;
        rg.setColorAt(0.0, QColor(255, 255, 255, int((dark ? 95 : 155) * fade * fade)));
        rg.setColorAt(0.55, QColor(255, 255, 255, int((dark ? 52 : 85) * fade * fade)));
        rg.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(body, rg);
    }

    // 底部内阴影（增加厚度感）
    QLinearGradient shade(body.topLeft(), body.bottomLeft());
    shade.setColorAt(0.55, QColor(0, 0, 0, 0));
    shade.setColorAt(1.0, QColor(0, 0, 0, dark ? 70 : 22));
    p.fillRect(body, shade);
    p.restore();

    // 边缘反光
    QLinearGradient rim(body.topLeft(), body.bottomLeft());
    rim.setColorAt(0.0, rimTop);
    rim.setColorAt(0.5, mixc(rimTop, rimBot, 0.5));
    rim.setColorAt(1.0, rimBot);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QBrush(rim), 1.25));
    p.drawRoundedRect(body.adjusted(0.6, 0.6, -0.6, -0.6), radius, radius);

    p.restore();   // bodyOpacity

    // 焦点环
    if (hasFocus() && k != Kind::ToolCard) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(withA(accent, 140), 1.4));
        p.drawRoundedRect(body.adjusted(-0.3, -0.3, 0.3, 0.3), radius + 0.3, radius + 0.3);
    }

    // ---- 文字配色 ----
    QColor fg = textCol;
    switch (k) {
    case Kind::Launch: fg = mixc(QColor(255, 255, 255), QColor(0xef, 0xeb, 0xff), 0.4); break;
    case Kind::Primary: fg = Qt::white; break;
    case Kind::Close: fg = mixc(fg, Qt::white, qBound<qreal>(0.0, hv * 1.15, 1.0)); break;
    case Kind::Title: fg = mixc(fg, dark ? Qt::white : QColor(0x1f, 0x23, 0x28), hv); break;
    case Kind::Danger: fg = mixc(fg, dark ? QColor(0xff, 0x9e, 0xa1) : QColor(0xd6, 0x3c, 0x41), hv); break;
    case Kind::Badge: fg = mixc(fg, dark ? QColor(0xd9, 0xd2, 0xff) : QColor(0x5a, 0x4b, 0xd4), 0.6 * hv); break;
    case Kind::ToolCard: fg = mixc(fg, dark ? Qt::white : QColor(0x4a, 0x3e, 0xd6), 0.85 * hv); break;
    case Kind::Ghost:
    case Kind::Standard:
    default:
        fg = mixc(fg, dark ? Qt::white : QColor(0x5a, 0x4b, 0xd4), 0.9 * hv);
        break;
    }

    // ---- 文本 ----
    if (k == Kind::ToolCard) {
        const QStringList lines = text().split('\n');
        const QString emoji = lines.value(0);
        const QString name = lines.value(1);
        const QString desc = lines.value(2);
        QFont fE = font(); fE.setPixelSize(23);
        QFont fN = font(); fN.setPixelSize(14); fN.setBold(true);
        QFont fD = font(); fD.setPixelSize(12);
        const qreal hE = 27.0, hN = 19.0, hD = 16.0, gap = 1.5;
        const qreal total = hE + gap + hN + gap * 0.5 + hD;
        qreal y = body.top() + (body.height() - total) / 2.0;

        p.setFont(fE);
        p.setPen(mixc(fg, dark ? Qt::white : QColor(0x3c, 0x41, 0x49), 0.5));
        p.drawText(QRectF(body.left(), y, body.width(), hE), Qt::AlignCenter, emoji);
        y += hE + gap;

        p.setFont(fN);
        p.setPen(fg);
        const QString nm = QFontMetrics(fN).elidedText(name, Qt::ElideRight,
                                                       qMax(10, int(body.width() - 16)));
        p.drawText(QRectF(body.left() + 6, y, body.width() - 12, hN), Qt::AlignCenter, nm);
        y += hN + gap * 0.5;

        p.setFont(fD);
        QColor dc = dark ? QColor(0x9a, 0xa0, 0xb2) : QColor(0x7a, 0x80, 0x92);
        dc = mixc(dc, fg, 0.45 * hv);
        p.setPen(dc);
        const QString ds = QFontMetrics(fD).elidedText(desc, Qt::ElideRight,
                                                       qMax(10, int(body.width() - 14)));
        p.drawText(QRectF(body.left() + 4, y, body.width() - 8, hD + 2),
                   Qt::AlignCenter, ds);
    } else {
        QFont tf = font();
        if (k == Kind::Launch) tf.setLetterSpacing(QFont::AbsoluteSpacing, 2.0);
        p.setFont(tf);
        const QRectF tr = body.adjusted(8, 0, -8, 0);
        const QString shown = QFontMetrics(tf).elidedText(text(), Qt::ElideRight,
                                                          qMax(8, int(tr.width())));
        if (k == Kind::Launch || k == Kind::Primary) {
            p.setPen(QColor(0, 0, 0, k == Kind::Launch ? 60 : 50));
            p.drawText(tr.translated(0, 1.1), Qt::AlignCenter, shown);
        }
        p.setPen(fg);
        p.drawText(tr, Qt::AlignCenter, shown);
    }

    p.restore();   // scale/lift transform
}
