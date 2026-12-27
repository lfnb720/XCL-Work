#include "AiService.h"
#include "AuthStore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QTimer>
#include <QUrl>

namespace Ai {

QStringList providerIds()
{
    return { QStringLiteral("xcl"), QStringLiteral("ds-r1"), QStringLiteral("ds-v3"), QStringLiteral("custom") };
}

QString providerLabel(const QString& id)
{
    if (id == QLatin1String("ds-r1")) return QStringLiteral("DeepSeek R1");
    if (id == QLatin1String("ds-v3")) return QStringLiteral("DeepSeek V3");
    if (id == QLatin1String("custom")) return QStringLiteral("自定义 AI");
    return QStringLiteral("XCL AI（云端）");
}

static QString normId(const QString& id, const QString& fallback)
{
    return providerIds().contains(id) ? id : fallback;
}

Config loadConfig()
{
    QSettings s(AuthStore::settingsFile(), QSettings::IniFormat);
    Config c;
    c.skinProvider = normId(s.value(QStringLiteral("work/ai/skin"), c.skinProvider).toString(), c.skinProvider);
    c.bugProvider = normId(s.value(QStringLiteral("work/ai/bug"), c.bugProvider).toString(), c.bugProvider);
    c.modProvider = normId(s.value(QStringLiteral("work/ai/mod"), c.modProvider).toString(), c.modProvider);
    c.xclBase = s.value(QStringLiteral("work/ai/xcl/baseUrl"), c.xclBase).toString();
    c.xclModel = s.value(QStringLiteral("work/ai/xcl/model"), c.xclModel).toString();
    c.xclKey = s.value(QStringLiteral("work/ai/xcl/key"), QString()).toString();
    // v0.1.1：XCL AI 默认切到云端网关；老版本默认填的是本机 7B 地址，自动迁移（仍可手动改回 127.0.0.1:8080）。
    const QString oldLocal = QStringLiteral("http://127.0.0.1:8080/v1");
    if (c.xclBase.trimmed() == oldLocal || c.xclBase.trimmed() == oldLocal + QLatin1Char('/'))
        c.xclBase = Config().xclBase;
    c.dsBase = s.value(QStringLiteral("work/ai/deepseek/baseUrl"), c.dsBase).toString();
    c.dsKey = s.value(QStringLiteral("work/ai/deepseek/key"), QString()).toString();
    c.customBase = s.value(QStringLiteral("work/ai/custom/baseUrl"), c.customBase).toString();
    c.customModel = s.value(QStringLiteral("work/ai/custom/model"), c.customModel).toString();
    c.customKey = s.value(QStringLiteral("work/ai/custom/key"), QString()).toString();
    // 没有 DeepSeek Key 时不强制卡在 DeepSeek：自动回退到免 Key 的 XCL AI。
    if (c.dsKey.trimmed().isEmpty()) {
        auto fix = [](QString& p) { if (p == QLatin1String("ds-r1") || p == QLatin1String("ds-v3")) p = QStringLiteral("xcl"); };
        fix(c.skinProvider);
        fix(c.bugProvider);
        fix(c.modProvider);
    }
    return c;
}

void saveConfig(const Config& c)
{
    QSettings s(AuthStore::settingsFile(), QSettings::IniFormat);
    s.setValue(QStringLiteral("work/ai/skin"), c.skinProvider);
    s.setValue(QStringLiteral("work/ai/bug"), c.bugProvider);
    s.setValue(QStringLiteral("work/ai/mod"), c.modProvider);
    s.setValue(QStringLiteral("work/ai/xcl/baseUrl"), c.xclBase);
    s.setValue(QStringLiteral("work/ai/xcl/model"), c.xclModel);
    s.setValue(QStringLiteral("work/ai/xcl/key"), c.xclKey);
    s.setValue(QStringLiteral("work/ai/deepseek/baseUrl"), c.dsBase);
    s.setValue(QStringLiteral("work/ai/deepseek/key"), c.dsKey);
    s.setValue(QStringLiteral("work/ai/custom/baseUrl"), c.customBase);
    s.setValue(QStringLiteral("work/ai/custom/model"), c.customModel);
    s.setValue(QStringLiteral("work/ai/custom/key"), c.customKey);
    s.sync();
}

ProviderConfig resolveProvider(const Config& c, const QString& id)
{
    if (id == QLatin1String("ds-r1"))
        return { id, providerLabel(id), c.dsBase, QStringLiteral("deepseek-reasoner"), c.dsKey };
    if (id == QLatin1String("ds-v3"))
        return { id, providerLabel(id), c.dsBase, QStringLiteral("deepseek-chat"), c.dsKey };
    if (id == QLatin1String("custom"))
        return { id, providerLabel(id), c.customBase, c.customModel, c.customKey };
    return { QStringLiteral("xcl"), providerLabel(QStringLiteral("xcl")), c.xclBase, c.xclModel, c.xclKey };
}

QString defaultProviderFor(const Config& c, const QString& tool)
{
    if (tool == QLatin1String("skin")) return c.skinProvider;
    if (tool == QLatin1String("bug")) return c.bugProvider;
    return c.modProvider;
}

void setProviderFor(Config& c, const QString& tool, const QString& id)
{
    if (!providerIds().contains(id)) return;
    if (tool == QLatin1String("skin")) c.skinProvider = id;
    else if (tool == QLatin1String("bug")) c.bugProvider = id;
    else if (tool == QLatin1String("mod")) c.modProvider = id;
}

} // namespace Ai

// ==================================================================
//  AiClient
// ==================================================================
AiClient::AiClient(QObject* parent) : QObject(parent)
{
    m_nam = new QNetworkAccessManager(this);
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, [this]() {
        if (m_reply) { m_timeout = true; m_reply->abort(); }
    });
}

AiClient::~AiClient()
{
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->abort();
        m_reply->deleteLater();
        m_reply = nullptr;
    }
}

QString AiClient::endpointFor(const QString& baseUrl)
{
    QString u = baseUrl.trimmed();
    while (u.endsWith(QLatin1Char('/'))) u.chop(1);
    if (u.isEmpty()) return {};
    if (u.endsWith(QLatin1String("/chat/completions"), Qt::CaseInsensitive)) return u;
    return u + QStringLiteral("/chat/completions");
}

bool AiClient::send(const Ai::ProviderConfig& provider, const QString& system,
                    const QString& user, int maxTokens, double temperature,
                    bool stream, QString* error, int timeoutMs)
{
    if (error) error->clear();
    if (m_reply) {
        // 同一客户端只保留一个请求：新请求覆盖旧请求。
        QNetworkReply* old = m_reply;
        m_reply = nullptr;
        old->disconnect(this);
        old->abort();
        old->deleteLater();
    }
    m_buffer.clear();
    m_content.clear();
    m_reasoning.clear();
    m_sseError.clear();
    m_sawSse = false;
    m_cancelled = false;
    m_timeout = false;
    m_wantStream = stream;
    m_baseUrl = provider.baseUrl;

    const QString url = endpointFor(provider.baseUrl);
    const QUrl qu(url);
    if (!qu.isValid() || qu.host().isEmpty()
        || (qu.scheme() != QLatin1String("http") && qu.scheme() != QLatin1String("https"))) {
        if (error) *error = QStringLiteral("AI 服务地址无效：%1\n请到「AI 选择」填写正确的服务地址。").arg(provider.baseUrl);
        return false;
    }
    if (provider.model.trimmed().isEmpty()) {
        if (error) *error = QStringLiteral("模型名为空，请到「AI 选择」填写模型名。");
        return false;
    }

    QJsonArray msgs;
    if (!system.trimmed().isEmpty()) {
        QJsonObject m;
        m.insert(QStringLiteral("role"), QStringLiteral("system"));
        m.insert(QStringLiteral("content"), system);
        msgs.append(m);
    }
    QJsonObject um;
    um.insert(QStringLiteral("role"), QStringLiteral("user"));
    um.insert(QStringLiteral("content"), user);
    msgs.append(um);

    QJsonObject body;
    body.insert(QStringLiteral("model"), provider.model.trimmed());
    body.insert(QStringLiteral("messages"), msgs);
    body.insert(QStringLiteral("stream"), stream);
    body.insert(QStringLiteral("max_tokens"), qBound(16, maxTokens, 8192));
    const bool reasoningModel = provider.model.contains(QLatin1String("reasoner"), Qt::CaseInsensitive)
                                || provider.id == QLatin1String("ds-r1");
    if (!reasoningModel) {
        body.insert(QStringLiteral("temperature"), temperature);
        body.insert(QStringLiteral("top_p"), 0.9);
    }

    QNetworkRequest req{qu};
    req.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));
    req.setRawHeader("Accept", "text/event-stream, application/json");
    req.setRawHeader("User-Agent", "XCL-work/0.1.2 (Qt)");
    if (!provider.apiKey.trimmed().isEmpty())
        req.setRawHeader("Authorization", QByteArray("Bearer ") + provider.apiKey.trimmed().toUtf8());

    m_timer->start(qMax(5000, timeoutMs));
    QNetworkReply* reply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
    m_reply = reply;
    connect(reply, &QNetworkReply::readyRead, this, &AiClient::onReadyRead);
    connect(reply, &QNetworkReply::finished, this, &AiClient::onReplyFinished);
    emit started();
    return true;
}

void AiClient::cancel()
{
    if (!m_reply) return;
    m_cancelled = true;
    m_reply->abort();
}

void AiClient::onReadyRead()
{
    if (!m_reply) return;
    m_buffer += m_reply->readAll();
    if (m_wantStream && !m_sawSse) {
        const QByteArray ct = m_reply->header(QNetworkRequest::ContentTypeHeader).toString().toLatin1().toLower();
        if (m_buffer.contains("data:") || ct.contains("event-stream")) m_sawSse = true;
    }
    if (m_wantStream && m_sawSse) processSse(false);
}

void AiClient::processSse(bool flush)
{
    auto handleLine = [this](QByteArray line) {
        line = line.trimmed();
        if (!line.startsWith("data:")) return;
        const QByteArray payload = line.mid(5).trimmed();
        if (payload.isEmpty() || payload == "[DONE]") return;
        QJsonParseError pe{};
        const QJsonDocument doc = QJsonDocument::fromJson(payload, &pe);
        if (pe.error != QJsonParseError::NoError || !doc.isObject()) return;
        const QJsonObject o = doc.object();
        if (o.contains(QStringLiteral("error"))) {
            const QJsonValue ev = o.value(QStringLiteral("error"));
            m_sseError = ev.isObject() ? ev.toObject().value(QStringLiteral("message")).toString() : ev.toString();
            if (m_sseError.isEmpty()) m_sseError = QStringLiteral("AI 服务返回了错误");
            return;
        }
        const QJsonArray choices = o.value(QStringLiteral("choices")).toArray();
        if (choices.isEmpty()) return;
        const QJsonObject c = choices.at(0).toObject();
        const QJsonObject d = c.value(QStringLiteral("delta")).toObject();
        const QJsonObject msg = c.value(QStringLiteral("message")).toObject();
        const QString r = !d.value(QStringLiteral("reasoning_content")).toString().isEmpty()
                              ? d.value(QStringLiteral("reasoning_content")).toString()
                              : msg.value(QStringLiteral("reasoning_content")).toString();
        const QString t = !d.value(QStringLiteral("content")).toString().isEmpty()
                              ? d.value(QStringLiteral("content")).toString()
                              : msg.value(QStringLiteral("content")).toString();
        if (!r.isEmpty()) { m_reasoning += r; emit reasoningDelta(r); }
        if (!t.isEmpty()) { m_content += t; emit contentDelta(t); }
    };
    for (;;) {
        const int idx = m_buffer.indexOf('\n');
        if (idx < 0) break;
        const QByteArray line = m_buffer.left(idx);
        m_buffer.remove(0, idx + 1);
        handleLine(line);
    }
    if (flush && !m_buffer.trimmed().isEmpty()) {
        handleLine(m_buffer);
        m_buffer.clear();
    }
}

void AiClient::onReplyFinished()
{
    if (!m_reply) return;
    QNetworkReply* reply = m_reply;
    m_reply = nullptr;
    if (m_timer) m_timer->stop();

    const int httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const int netErr = static_cast<int>(reply->error());
    const QString rawErr = reply->errorString();
    m_buffer += reply->readAll();
    reply->deleteLater();

    if (m_cancelled) {
        emit finished(m_content, m_reasoning);
        return;
    }
    if (m_timeout) {
        emitFailed(QStringLiteral("等了很久 AI 还没回完，已超时（300 秒）。\n可以点「停止」后重试；R1 做长任务时可以换更短的需求，或改用其他 AI。"),
                   QStringLiteral("timeout 300s, url=%1").arg(endpointFor(m_baseUrl)));
        return;
    }

    if (m_wantStream && m_sawSse) {
        processSse(true);
        if (!m_sseError.isEmpty()) {
            emitFailed(QStringLiteral("AI 服务返回了错误：%1\n请到「AI 选择」检查 API Key、余额与模型名。").arg(m_sseError),
                       QStringLiteral("SSE error: %1").arg(m_sseError));
            return;
        }
    } else {
        const QJsonDocument doc = QJsonDocument::fromJson(m_buffer.trimmed());
        if (doc.isObject()) {
            const QJsonObject o = doc.object();
            if (o.contains(QStringLiteral("error"))) {
                const QJsonValue ev = o.value(QStringLiteral("error"));
                m_sseError = ev.isObject() ? ev.toObject().value(QStringLiteral("message")).toString() : ev.toString();
            } else {
                const QJsonArray choices = o.value(QStringLiteral("choices")).toArray();
                if (!choices.isEmpty()) {
                    const QJsonObject m = choices.at(0).toObject().value(QStringLiteral("message")).toObject();
                    m_content = m.value(QStringLiteral("content")).toString();
                    m_reasoning = m.value(QStringLiteral("reasoning_content")).toString();
                }
            }
        }
        if (!m_sseError.isEmpty()) {
            emitFailed(QStringLiteral("AI 服务返回了错误：%1\n请到「AI 选择」检查 API Key、余额与模型名。").arg(m_sseError),
                       QStringLiteral("JSON error: %1").arg(m_sseError));
            return;
        }
    }

    if (m_content.trimmed().isEmpty() && m_reasoning.trimmed().isEmpty()) {
        const QString body = QString::fromUtf8(m_buffer).simplified().left(500);
        const QString detail = QStringLiteral("network=%1 http=%2 err=%3 body=%4").arg(netErr).arg(httpStatus).arg(rawErr, body);
        if (netErr == 0 && httpStatus == 200)
            emitFailed(QStringLiteral("AI 没有返回内容。\n可以再试一次；若一直为空，请到「AI 选择」确认模型名与服务是否支持 OpenAI 兼容接口。"), detail);
        else
            emitFailed(friendlyError(netErr, httpStatus, rawErr, body), detail);
        return;
    }
    emit finished(m_content, m_reasoning);
}

void AiClient::emitFailed(const QString& userMessage, const QString& detail)
{
    emit failed(userMessage, detail);
}

QString AiClient::friendlyError(int networkError, int httpStatus, const QString& raw,
                                const QString& body) const
{
    // 优先显示 XCL AI 网关返回的中文提示（积分用完/卡密无效/免费体验已用完等）。
    if (httpStatus == 401 || httpStatus == 402 || httpStatus == 429) {
        const QString serverMsg = QJsonDocument::fromJson(body.toUtf8()).object()
                                      .value(QStringLiteral("error")).toObject()
                                      .value(QStringLiteral("message")).toString().trimmed();
        if (!serverMsg.isEmpty()) {
            if (serverMsg.contains(QStringLiteral("xclmc.cn/ai")) || serverMsg.contains(QStringLiteral("积分")) || serverMsg.contains(QStringLiteral("卡密")) || serverMsg.contains(QStringLiteral("免费")))
                return serverMsg;
            if (httpStatus == 402 || httpStatus == 429)
                return serverMsg + QStringLiteral("\n\nXCL AI 积分/卡密：https://xclmc.cn/ai");
        }
    }
    if (httpStatus == 401 || httpStatus == 403)
        return QStringLiteral("AI 服务拒绝了请求（HTTP %1）：API Key 无效或没有权限。\n请到「AI 选择」检查 API Key。").arg(httpStatus);
    if (httpStatus == 402)
        return QStringLiteral("DeepSeek 账户余额不足（HTTP 402）。\n请到 DeepSeek 开放平台充值后重试，或切换其他 AI。");
    if (httpStatus == 404)
        return QStringLiteral("AI 服务返回 404：\n请到「AI 选择」检查服务地址与模型名是否正确。\n当前地址：%1").arg(m_baseUrl);
    if (httpStatus == 429)
        return QStringLiteral("AI 服务返回 429：请求太频繁或额度受限，请稍后再试。");
    if (httpStatus >= 500)
        return QStringLiteral("AI 服务内部出错（HTTP %1），请稍后重试或查看服务端日志。").arg(httpStatus);
    if (httpStatus == 400)
        return QStringLiteral("AI 服务返回 400：请求被拒绝（可能是参数/模型名不对，或输入太长）。\n可以换短一点的内容再试。");

    switch (static_cast<QNetworkReply::NetworkError>(networkError)) {
    case QNetworkReply::ConnectionRefusedError:
    return QStringLiteral("连接不上 AI 服务：%1 无法连接。\n· 默认 XCL AI（云端）：请检查网络后重试；\n· 想用本机 7B：请先运行 XCL 的 assistant/scripts/start_local_xcl.ps1，并把服务地址改成 http://127.0.0.1:8080/v1；\n· 如果用 DeepSeek：请到「AI 选择」检查服务地址 / 网络。").arg(m_baseUrl);
    case QNetworkReply::HostNotFoundError:
        return QStringLiteral("找不到 AI 服务地址：%1\n请到「AI 选择」检查服务地址。").arg(m_baseUrl);
    case QNetworkReply::TimeoutError:
        return QStringLiteral("连接 AI 服务超时：%1\n请检查网络或服务是否正常。").arg(m_baseUrl);
    case QNetworkReply::RemoteHostClosedError:
        return QStringLiteral("AI 服务提前断开了连接。可能是服务重启、超时或账户余额不足，请稍后重试。");
    default:
        break;
    }
    return QStringLiteral("请求 AI 服务失败：%1\n当前地址：%2。请到「AI 选择」检查配置。").arg(raw, m_baseUrl);
}
