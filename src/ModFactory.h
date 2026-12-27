#pragma once
// ============================================================
//  XCL work · 模组工厂
//  DeepSeek R1 生成 Fabric 1.20.1 模组源码 → 写入用户指定目录的完整工程
//  （Gradle 脚手架 / wrapper / fabric.mod.json 由程序生成，AI 只写业务代码）
// ============================================================
#include <QPair>
#include <QString>
#include <QVector>

namespace ModFactory {

struct Request {
    QString modName;
    QString modId;
    QString description;
    QString mavenGroup;
    QString packageName;
    QString mainClass;
    QString mcVersion = QStringLiteral("1.20.1");
    QString modVersion = QStringLiteral("1.0.0");
};

struct Generated {
    QString summary;
    QString mainClass;
    QString itemId;                            // 简易物品模式：用于复制物品贴图（可空）
    QVector<QPair<QString, QString>> files;   // path, content（仅 AI 生成的 src/main 文件）
};

// 无 Key / XCL AI 简易物品模组：AI 只设计一个小 JSON（物品名/效果/时长/提示语），
// 由本地模板生成能编译的 Fabric 1.20.1 物品模组（右键触发效果 + 合成配方）。
struct ItemSpec {
    QString summary;
    QString itemName;
    QString itemId;
    QString effect = QStringLiteral("none");   // night_vision/speed/fire_resistance/regeneration/jump_boost/strength/none
    int duration = 10;                          // 秒
    QString line;
    bool recipe = true;
};

QString makeModId(const QString& name);
QString makeMainClass(const QString& modId);
QString makePackage(const QString& modId);
Request makeRequest(const QString& modName, const QString& idea);
QString systemPrompt();
QString userPrompt(const Request& req);
bool parseAiResponse(const QString& text, const Request& req, Generated* out, QString* error);
Generated offlineTemplate(const Request& req);
QString specSystemPrompt();
QString specUserPrompt(const Request& req);
ItemSpec fallbackItemSpec(const Request& req);
ItemSpec normalizeItemSpec(ItemSpec spec, const Request& req);
bool parseItemSpec(const QString& aiText, const Request& req, ItemSpec* out);
Generated generateItemMod(const Request& req, const ItemSpec& spec);
bool writeProject(const Request& req, const Generated& gen, const QString& parentDir,
                  QString* projectDir, QString* error);
QString readmeFile(const Request& req, const Generated& gen);

} // namespace ModFactory
