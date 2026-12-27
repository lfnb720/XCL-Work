#pragma once
// 小组件工厂：让各页面构建代码更短、更一致
#include <QCheckBox>
#include <QComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QTextEdit>
#include <QVBoxLayout>

#include "FluidButton.h"

namespace Ui {

inline QLabel* label(const QString& text, const QString& objectName = QString(), QWidget* parent = nullptr)
{
    auto* l = new QLabel(text, parent);
    if (!objectName.isEmpty()) l->setObjectName(objectName);
    l->setTextFormat(Qt::PlainText);
    l->setWordWrap(false);
    return l;
}

inline QLabel* wrapLabel(const QString& text, const QString& objectName = QString(), QWidget* parent = nullptr)
{
    auto* l = label(text, objectName, parent);
    l->setWordWrap(true);
    return l;
}

inline QFrame* card(QWidget* parent = nullptr, const QString& objectName = QStringLiteral("Card"))
{
    auto* f = new QFrame(parent);
    f->setObjectName(objectName);
    f->setFrameShape(QFrame::NoFrame);
    f->setAttribute(Qt::WA_StyledBackground, true);
    return f;
}

inline QFrame* softCard(QWidget* parent = nullptr)
{
    return card(parent, QStringLiteral("CardSoft"));
}

inline FluidButton* primary(const QString& text, QWidget* parent = nullptr, int minWidth = 132)
{
    auto* b = new FluidButton(text, parent);
    b->setObjectName(QStringLiteral("PrimaryButton"));
    b->setCursor(Qt::PointingHandCursor);
    b->setMinimumHeight(38);
    b->setMinimumWidth(minWidth);
    return b;
}

inline QPushButton* button(const QString& text, const QString& objectName, QWidget* parent = nullptr)
{
    auto* b = new QPushButton(text, parent);
    b->setObjectName(objectName);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

inline QPushButton* secondary(const QString& text, QWidget* parent = nullptr)
{
    auto* b = button(text, QStringLiteral("SecondaryBtn"), parent);
    b->setMinimumHeight(34);
    return b;
}

inline QPushButton* chip(const QString& text, QWidget* parent = nullptr)
{
    auto* b = button(text, QStringLiteral("ChipBtn"), parent);
    return b;
}

inline QPushButton* link(const QString& text, QWidget* parent = nullptr)
{
    auto* b = button(text, QStringLiteral("LinkBtn"), parent);
    return b;
}

inline QPushButton* mini(const QString& text, QWidget* parent = nullptr)
{
    auto* b = button(text, QStringLiteral("MiniBtn"), parent);
    return b;
}

inline QScrollArea* scrollPage(QWidget* content, QWidget* parent = nullptr)
{
    auto* sa = new QScrollArea(parent);
    sa->setObjectName(QStringLiteral("PageScroll"));
    sa->setWidgetResizable(true);
    sa->setFrameShape(QFrame::NoFrame);
    sa->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    sa->setWidget(content);
    content->setObjectName(QStringLiteral("PageSurface"));
    return sa;
}

inline QLineEdit* lineEdit(const QString& placeholder = QString(), QWidget* parent = nullptr)
{
    auto* e = new QLineEdit(parent);
    e->setPlaceholderText(placeholder);
    e->setClearButtonEnabled(true);
    return e;
}

inline QTextEdit* textEdit(const QString& placeholder = QString(), int minHeight = 80, QWidget* parent = nullptr)
{
    auto* t = new QTextEdit(parent);
    t->setPlaceholderText(placeholder);
    t->setMinimumHeight(minHeight);
    t->setAcceptRichText(false);
    t->setTabChangesFocus(true);
    return t;
}

inline QComboBox* combo(QWidget* parent = nullptr)
{
    auto* c = new QComboBox(parent);
    c->setCursor(Qt::PointingHandCursor);
    c->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    return c;
}

// 状态行：kind 0 = 次要灰字，1 = 错误红，2 = 成功绿
inline void setStatus(QLabel* l, const QString& text, int kind = 0)
{
    if (!l) return;
    l->setText(text);
    l->setVisible(!text.isEmpty());
    if (kind == 1)
        l->setStyleSheet(QStringLiteral("color:#d63c41; background:#fff2f2; border:1px solid #ffdada; border-radius:9px; padding:7px 10px; font-size:12px;"));
    else if (kind == 2)
        l->setStyleSheet(QStringLiteral("color:#0e9f6e; background:#effbf5; border:1px solid #c9f2df; border-radius:9px; padding:7px 10px; font-size:12px;"));
    else
        l->setStyleSheet(QStringLiteral("color:#7c8394; font-size:12px; background:transparent; border:none; padding:0px;"));
}

inline QWidget* row(QWidget* parent = nullptr)
{
    auto* w = new QWidget(parent);
    auto* h = new QHBoxLayout(w);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(8);
    return w;
}

} // namespace Ui
