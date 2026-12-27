#include "AuthStore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPasswordDigestor>
#include <QRandomGenerator>
#include <QSettings>
#include <QStandardPaths>

namespace AuthStore {

static constexpr int kIterations = 120000;

QString dataDir()
{
    // 便携优先：程序旁边的 data/；不可写时再回退到 AppData / 文档 / 临时目录。
    // 这样无论从资源管理器、命令行还是自测启动，同一份安装看到的是同一批账号/皮肤/设置；
    // 也避免某些受限环境下 AppData 目录创建失败导致注册写不进去。
    static QString cached;
    if (!cached.isEmpty()) return cached;

    auto usable = [](const QString& dir) -> QString {
        if (dir.trimmed().isEmpty()) return {};
        if (!QDir().mkpath(dir)) return {};
        QFile probe(QDir(dir).filePath(QStringLiteral(".write-probe")));
        if (!probe.open(QIODevice::WriteOnly | QIODevice::Truncate)) return {};
        const bool ok = probe.write("xcl-work") == 8;
        probe.close();
        QFile::remove(probe.fileName());
        return ok ? QDir(dir).absolutePath() : QString();
    };

    const QString overrideDir = qEnvironmentVariable("XCLWORK_DATA_DIR").trimmed();
    if (!overrideDir.isEmpty()) {
        QDir().mkpath(overrideDir);
        cached = QDir(overrideDir).absolutePath();
        return cached;
    }
    QStringList candidates;
    candidates << (QCoreApplication::applicationDirPath() + QStringLiteral("/data"));
    candidates << QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    candidates << (QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/XCL work"));
    candidates << (QDir::tempPath() + QStringLiteral("/XCL work"));
    for (const QString& c : candidates) {
        if (const QString ok = usable(c); !ok.isEmpty()) {
            cached = ok;
            return cached;
        }
    }
    cached = QDir::homePath() + QStringLiteral("/.xclwork");
    QDir().mkpath(cached);
    return cached;
}

QString accountsFile()
{
    return dataDir() + QStringLiteral("/accounts.json");
}

QString settingsFile()
{
    return dataDir() + QStringLiteral("/settings.ini");
}

static QJsonArray loadAccounts()
{
    QFile f(accountsFile());
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    return doc.object().value(QStringLiteral("accounts")).toArray();
}

static bool saveAccounts(const QJsonArray& arr)
{
    QJsonObject root;
    root.insert(QStringLiteral("format"), 1);
    root.insert(QStringLiteral("updatedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    root.insert(QStringLiteral("accounts"), arr);
    QFile f(accountsFile());
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) return false;
    const QByteArray data = QJsonDocument(root).toJson(QJsonDocument::Indented);
    if (f.write(data) != data.size()) return false;
    f.close();
    return true;
}

QString validateUsername(const QString& raw)
{
    const QString name = raw.trimmed();
    if (name.isEmpty()) return QStringLiteral("请输入昵称（用户名）");
    if (name.size() < 2) return QStringLiteral("昵称至少 2 个字符");
    if (name.size() > 20) return QStringLiteral("昵称最多 20 个字符");
    for (const QChar c : name) {
        if (c.isLetterOrNumber() || c == QLatin1Char('_') || c == QLatin1Char('-')) continue;
        return QStringLiteral("昵称只能包含中文、字母、数字、下划线或短横线");
    }
    if (name.contains(QStringLiteral("密码")) || name.contains(QStringLiteral("password"), Qt::CaseInsensitive))
        return QStringLiteral("昵称不能包含「密码」字样");
    return {};
}

QString validatePassword(const QString& raw)
{
    if (raw.isEmpty()) return QStringLiteral("请输入密码");
    if (raw.size() < 8) return QStringLiteral("密码至少 8 位（建议字母 + 数字混合）");
    if (raw.size() > 128) return QStringLiteral("密码太长了（最多 128 位）");
    return {};
}

static QByteArray derive(const QString& password, const QByteArray& salt)
{
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256,
                                              password.toUtf8(), salt, kIterations, 32);
}

int accountCount()
{
    return loadAccounts().size();
}

bool registerAccount(const QString& username, const QString& password, QString* error)
{
    const QString name = username.trimmed();
    if (error) error->clear();
    if (const QString e = validateUsername(name); !e.isEmpty()) {
        if (error) *error = e;
        return false;
    }
    if (const QString e = validatePassword(password); !e.isEmpty()) {
        if (error) *error = e;
        return false;
    }
    QJsonArray arr = loadAccounts();
    for (const QJsonValue& v : arr) {
        const QJsonObject o = v.toObject();
        if (o.value(QStringLiteral("username")).toString().compare(name, Qt::CaseInsensitive) == 0) {
            if (error) *error = QStringLiteral("这个昵称已经被注册了，换一个吧");
            return false;
        }
    }
    QByteArray salt(16, Qt::Uninitialized);
    for (int i = 0; i < salt.size(); ++i)
        salt[i] = static_cast<char>(QRandomGenerator::global()->bounded(256));
    const QByteArray hash = derive(password, salt);

    QJsonObject acct;
    acct.insert(QStringLiteral("username"), name);
    acct.insert(QStringLiteral("salt"), QString::fromLatin1(salt.toHex()));
    acct.insert(QStringLiteral("hash"), QString::fromLatin1(hash.toHex()));
    acct.insert(QStringLiteral("iterations"), kIterations);
    acct.insert(QStringLiteral("kdf"), QStringLiteral("pbkdf2-hmac-sha256"));
    acct.insert(QStringLiteral("createdAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    arr.append(acct);
    if (!saveAccounts(arr)) {
        if (error) *error = QStringLiteral("无法写入账号文件：") + accountsFile();
        return false;
    }
    setLastUsername(name);
    return true;
}

bool authenticate(const QString& username, const QString& password, QString* error)
{
    const QString name = username.trimmed();
    if (error) error->clear();
    if (name.isEmpty() || password.isEmpty()) {
        if (error) *error = QStringLiteral("请输入用户名和密码");
        return false;
    }
    const QJsonArray arr = loadAccounts();
    for (const QJsonValue& v : arr) {
        const QJsonObject o = v.toObject();
        if (o.value(QStringLiteral("username")).toString().compare(name, Qt::CaseInsensitive) != 0) continue;
        const QByteArray salt = QByteArray::fromHex(o.value(QStringLiteral("salt")).toString().toLatin1());
        const QByteArray expect = QByteArray::fromHex(o.value(QStringLiteral("hash")).toString().toLatin1());
        const QByteArray got = derive(password, salt);
        unsigned char diff = 0;
        const int n = qMin(expect.size(), got.size());
        for (int i = 0; i < n; ++i) diff |= static_cast<unsigned char>(expect[i] ^ got[i]);
        if (diff == 0 && expect.size() == got.size()) {
            setLastUsername(o.value(QStringLiteral("username")).toString());
            return true;
        }
        if (error) *error = QStringLiteral("密码不正确，再试一次（忘记密码可点右下角「忘记密码」）");
        return false;
    }
    if (error) *error = QStringLiteral("没有找到这个用户名，先注册一个吧");
    return false;
}

QString lastUsername()
{
    QSettings s(settingsFile(), QSettings::IniFormat);
    return s.value(QStringLiteral("work/lastUser")).toString();
}

void setLastUsername(const QString& username)
{
    QSettings s(settingsFile(), QSettings::IniFormat);
    s.setValue(QStringLiteral("work/lastUser"), username);
    s.sync();
}

} // namespace AuthStore
