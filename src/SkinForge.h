#pragma once
// ============================================================
//  XCL work · 皮肤工坊
//  AI 给出配色 / 风格方案 → 本地渲染 64×64 Minecraft 经典皮肤 PNG
// ============================================================
#include <QColor>
#include <QImage>
#include <QString>

namespace SkinForge {

struct Plan {
    QString name;
    QString description;
    QString style;
    QString pattern = QStringLiteral("stars");
    bool ears = false;
    QColor hair = QColor("#3b2a68");
    QColor outfit = QColor("#6c5ce7");
    QColor trim = QColor("#b9a7ff");
    QColor skin = QColor("#f6d5c8");
    QColor eyes = QColor("#ffd166");
    QColor pants = QColor("#2b2b3a");
    QColor shoes = QColor("#f06595");
};

QString systemPrompt();
QString userPrompt(const QString& idea, quint32 seed);
bool parsePlan(const QString& aiText, Plan* out, QString* error);
Plan fallbackPlan(const QString& idea);

QImage renderSkin(const Plan& plan);       // 64×64 ARGB
QImage renderPreview(const Plan& plan);    // 16×32 正面角色拼图（放大前）
bool saveSkinPng(const QImage& skin, const QString& dir, const Plan& plan,
                 QString* savedPath, QString* error);
QString slugify(const QString& name);

} // namespace SkinForge
