#pragma once
// ============================================================
//  FluidButton —— iOS 26「液态玻璃」风格的自绘按钮
//  - 玻璃质感：多层渐变 + 顶部高光 + 随鼠标移动的反光 + 边缘反光 + 底部内阴影
//  - 交互：悬停抬升 + 斜向扫光；按下弹性缩放，松手用 OutBack 回弹；
//          点击位置扩散水波纹；禁用状态自动降级
//  - 兼容 Qt 6 (MSVC x64) 与 Qt 5.15 (MinGW x86)
//  - 颜色尽量从调色板读取，自动适配浅色/深色主题与现有 QSS 里的文字配色
// ============================================================
#include <QPushButton>
#include <QPointF>

class QVariantAnimation;

class FluidButton : public QPushButton {
    Q_OBJECT
public:
    explicit FluidButton(QWidget* parent = nullptr);
    explicit FluidButton(const QString& text, QWidget* parent = nullptr);
    ~FluidButton() override;

    // 给侧栏/特殊场景用：主动触发一次「按一下」的弹性动画
    void playTap();

protected:
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    void enterEvent(QEnterEvent* e) override;
#else
    void enterEvent(QEvent* e) override;
#endif
    void leaveEvent(QEvent* e) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseReleaseEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void keyReleaseEvent(QKeyEvent* e) override;
    void changeEvent(QEvent* e) override;
    void paintEvent(QPaintEvent* e) override;

private:
    enum class Kind {
        Standard, Primary, Launch, Danger, Ghost, ToolCard, Title, Close, Badge
    };
    Kind kind() const;
    bool isDarkLook() const;
    void animateHover(qreal target, int ms);
    void animatePress(qreal target, int ms, bool bounce);
    void startSheen();
    void stopAllAnimations();

    QVariantAnimation* m_hoverAnim = nullptr;
    QVariantAnimation* m_pressAnim = nullptr;
    QVariantAnimation* m_sheenAnim = nullptr;
    QVariantAnimation* m_rippleAnim = nullptr;

    qreal m_hoverV = 0.0;
    qreal m_pressV = 0.0;
    qreal m_sheenV = 0.0;
    qreal m_rippleV = 0.0;
    QPointF m_mousePos;
    QPointF m_ripplePos;
    bool m_hovering = false;
};
