#pragma once
// ============================================================
//  XCL work · 本地账号系统
//  - 账号保存在 AppData 的 accounts.json（不联网）
//  - 密码用 PBKDF2-HMAC-SHA256 + 随机盐，只存摘要
//  - 忘记密码：由界面跳转 XCL 官网查询 / 联系管理员
// ============================================================
#include <QString>

namespace AuthStore {

QString dataDir();                         // AppData 下的 XCL work 数据目录（自动创建）
QString accountsFile();
QString settingsFile();                    // 数据目录下的 settings.ini（AI 配置 / 上次用户 / 输出目录）
QString validateUsername(const QString& raw);   // 返回错误文案；空 = 合法
QString validatePassword(const QString& raw);
bool registerAccount(const QString& username, const QString& password, QString* error);
bool authenticate(const QString& username, const QString& password, QString* error);
QString lastUsername();
void setLastUsername(const QString& username);
int accountCount();

} // namespace AuthStore
