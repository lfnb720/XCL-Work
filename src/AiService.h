#pragma once
// ============================================================
//  XCL work · AI 选择 / OpenAI 兼容流式客户端
//  支持：XCL AI（云端 https://xclmc.cn/api/ai/v1，也可改回本机 7B 8080）、DeepSeek R1 / V3、自定义
// ============================================================
#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;
class QNetworkReply;
class QTimer;

namespace Ai {

struct Config {
    // 各工具默认使用哪个 AI: xcl / ds-r1 / ds-v3 / custom
    QString skinProvider = QStringLiteral("xcl");
    QString bugProvider = QStringLiteral("xcl");
    QString modProvider = QStringLiteral("xcl");

QString xclBase = QStringLiteral("https://xclmc.cn/api/ai/v1");
    QString xclModel = QStringLiteral("xcl-assistant");
    QString xclKey;

    QString dsBase = QStringLiteral("https://api.deepseek.com");
    QString dsKey;

    QString customBase = QStringLiteral("http://127.0.0.1:8080/v1");
    QString customModel = QStringLiteral("xcl-assistant");
    QString customKey;
};

struct ProviderConfig {
    QString id;
    QString label;
    QString baseUrl;
    QString model;
    QString apiKey;
};

Config loadConfig();
void saveConfig(const Config& cfg);
QStringList providerIds();
QString providerLabel(const QString& id);
ProviderConfig resolveProvider(const Config& cfg, const QString& id);
QString defaultProviderFor(const Config& cfg, const QString& tool); // tool: skin/bug/mod
void setProviderFor(Config& cfg, const QString& tool, const QString& id);

} // namespace Ai

class AiClient : public QObject {
    Q_OBJECT
public:
    explicit AiClient(QObject* parent = nullptr);
    ~AiClient() override;

    bool busy() const { return m_reply != nullptr; }

    // 发起一次对话请求；返回 false 表示参数/配置问题（error 给出用户可读提示）。
    bool send(const Ai::ProviderConfig& provider, const QString& system,
              const QString& user, int maxTokens = 2048, double temperature = 0.3,
              bool stream = true, QString* error = nullptr, int timeoutMs = 300000);
    void cancel();

    static QString endpointFor(const QString& baseUrl);

signals:
    void started();
    void reasoningDelta(const QString& chunk);
    void contentDelta(const QString& chunk);
    void finished(const QString& content, const QString& reasoning);
    void failed(const QString& userMessage, const QString& detail);

private:
    void onReadyRead();
    void onReplyFinished();
    void processSse(bool flush);
    void emitFailed(const QString& userMessage, const QString& detail);
    QString friendlyError(int networkError, int httpStatus, const QString& raw,
                          const QString& body) const;

    QNetworkAccessManager* m_nam = nullptr;
    QNetworkReply* m_reply = nullptr;
    QTimer* m_timer = nullptr;
    QByteArray m_buffer;
    QString m_content;
    QString m_reasoning;
    QString m_sseError;
    QString m_baseUrl;
    bool m_sawSse = false;
    bool m_cancelled = false;
    bool m_timeout = false;
    bool m_wantStream = true;
};

Q_DECLARE_METATYPE(Ai::ProviderConfig)
