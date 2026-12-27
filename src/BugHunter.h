#pragma once
// ============================================================
//  XCL work · Bug 猎手
//  选择 XCL 源码文件 → 本地预扫 + 拼装带行号的审查上下文 → 交给 AI 输出 Markdown 报告
// ============================================================
#include <QString>
#include <QStringList>
#include <QVector>

namespace BugHunter {

struct SourceFile {
    QString path;          // 绝对路径
    QString relative;      // 相对 XCL 根目录（用于报告）
    qint64 size = 0;
    int lines = 0;
};

struct Bundle {
    QString code;          // 带文件头 + 行号的代码上下文
    QStringList included;
    QStringList skipped;   // 因超限未包含 / 被截断的文件说明
    QStringList suspicious;// 本地启发式预扫结果（最多 24 条）
    int rawChars = 0;
    bool truncated = false;
};

QStringList sourceRoots();                  // 候选 XCL 源码目录
QVector<SourceFile> listSourceFiles(const QString& root);
Bundle buildBundle(const QString& root, const QStringList& absoluteFiles, int maxRawChars = 36000);
QString systemPrompt();
QString userPrompt(const Bundle& bundle, const QString& xclLabel);
QString reportFileName();

} // namespace BugHunter
