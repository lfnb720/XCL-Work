#include "SkinForge.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QPainter>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QtMath>

namespace SkinForge {

static QColor shade(const QColor& c, int delta)
{
    return QColor(qBound(0, c.red() + delta, 255),
                  qBound(0, c.green() + delta, 255),
                  qBound(0, c.blue() + delta, 255), c.alpha());
}

static QString normPattern(const QString& raw)
{
    const QString s = raw.toLower();
    if (s.contains(QStringLiteral("stripe")) || s.contains(QStringLiteral("条"))) return QStringLiteral("stripes");
    if (s.contains(QStringLiteral("check")) || s.contains(QStringLiteral("格"))) return QStringLiteral("checker");
    if (s.contains(QStringLiteral("sakura")) || s.contains(QStringLiteral("樱")) || s.contains(QStringLiteral("flower")) || s.contains(QStringLiteral("花"))) return QStringLiteral("sakura");
    if (s.contains(QStringLiteral("tech")) || s.contains(QStringLiteral("cyber")) || s.contains(QStringLiteral("赛博")) || s.contains(QStringLiteral("机械")) || s.contains(QStringLiteral("电路"))) return QStringLiteral("tech");
    return QStringLiteral("stars");
}

QString systemPrompt()
{
    return QStringLiteral(
        "你是 XCL work 的「皮肤设计师」，为 Minecraft 玩家设计 64×64 经典（4px 手臂）皮肤方案。\n"
        "你只负责给配色和风格方案，具体的像素图由 XCL work 的渲染器按你的方案绘制。\n"
        "请发挥创意，但配色要协调、可读：主色不超过 4–6 个；肤色自然；眼睛与头发颜色对比清楚。\n"
        "只输出一个 JSON 对象（不要 Markdown 代码块、不要解释），格式：\n"
        "{\n"
        "  \"name\": \"皮肤名称（2–12 个中文字符，有画面感）\",\n"
        "  \"description\": \"一句话介绍（不超过 40 字）\",\n"
        "  \"style\": \"风格关键词（如 cyber / cute / forest / knight / sakura / starry）\",\n"
        "  \"pattern\": \"stars / stripes / checker / sakura / tech 之一\",\n"
        "  \"ears\": true 或 false,\n"
        "  \"palette\": {\n"
        "    \"hair\": \"#rrggbb\", \"outfit\": \"#rrggbb\", \"trim\": \"#rrggbb\",\n"
        "    \"skin\": \"#rrggbb\", \"eyes\": \"#rrggbb\", \"pants\": \"#rrggbb\", \"shoes\": \"#rrggbb\"\n"
        "  }\n"
        "}\n"
        "要求：耳朵（ears=true）适合猫/狐/兽耳主题；不要设计披风或额外肢体；颜色必须是有效的 #rrggbb。");
}

QString userPrompt(const QString& idea, quint32 seed)
{
    return QStringLiteral("请为下面的想法设计一款 Minecraft 皮肤：\n%1\n\n本次随机灵感值：%2（请给出独特、不落俗套的名字与配色）。")
        .arg(idea.trimmed()).arg(seed);
}

static QJsonObject extractJsonObject(const QString& aiText)
{
    QString s = aiText.trimmed();
    // 去掉 ```json ... ``` 围栏
    const int fence = s.indexOf(QStringLiteral("```"));
    if (fence >= 0) {
        int start = s.indexOf(QLatin1Char('\n'), fence);
        if (start >= 0) {
            int end = s.indexOf(QStringLiteral("```"), start + 1);
            if (end > start) s = s.mid(start + 1, end - start - 1).trimmed();
        }
    }
    int a = s.indexOf(QLatin1Char('{'));
    int b = s.lastIndexOf(QLatin1Char('}'));
    if (a < 0 || b <= a) return {};
    QJsonParseError pe{};
    const QJsonDocument d = QJsonDocument::fromJson(s.mid(a, b - a + 1).toUtf8(), &pe);
    if (pe.error != QJsonParseError::NoError || !d.isObject()) return {};
    return d.object();
}

static QColor colorFrom(const QJsonValue& v, const QColor& def)
{
    if (!v.isString()) return def;
    QColor c(v.toString().trimmed());
    return c.isValid() ? c : def;
}

static QString cleanPlanName(QString s)
{
    s = s.trimmed();
    const int bar = s.indexOf(QRegularExpression(QStringLiteral("[|｜]")));
    if (bar > 0) s = s.left(bar).trimmed();
    s.remove(QRegularExpression(QStringLiteral("^[\\s\"'“”‘’]+|[\\s\"'“”‘’]+$")));
    if (s.size() > 24) s = s.left(24);
    return s;
}

static void tidyPalette(Plan& p)
{
    // AI 偶尔把所有颜色都给成同一个霓虹色：保留主色，但肤色要像肤色、点缀要和主色有区分。
    if (p.skin.hslSaturation() > 210 && p.skin.lightness() > 110) p.skin = Plan().skin;
    const int diff = qAbs(p.outfit.red() - p.trim.red()) + qAbs(p.outfit.green() - p.trim.green()) + qAbs(p.outfit.blue() - p.trim.blue());
    if (diff < 48) p.trim = p.outfit.lighter(155);
    if (p.eyes.red() == p.hair.red() && p.eyes.green() == p.hair.green() && p.eyes.blue() == p.hair.blue())
        p.eyes = QColor("#ffd166");
}

bool parsePlan(const QString& aiText, Plan* out, QString* error)
{
    if (error) error->clear();
    const QJsonObject o = extractJsonObject(aiText);
    Plan p;
    if (!o.isEmpty()) {
        p.name = cleanPlanName(o.value(QStringLiteral("name")).toString().trimmed().left(24));
        p.description = o.value(QStringLiteral("description")).toString().trimmed().left(100);
        p.style = o.value(QStringLiteral("style")).toString().trimmed().left(40);
        {
            const QString pat = o.value(QStringLiteral("pattern")).toString().trimmed();
            p.pattern = normPattern(pat.isEmpty() ? p.style : pat);
        }
        const QJsonValue ev = o.value(QStringLiteral("ears"));
        p.ears = ev.isBool() ? ev.toBool() : (o.value(QStringLiteral("hat")).toString().contains(QStringLiteral("ear"), Qt::CaseInsensitive));
        const QJsonObject pal = o.value(QStringLiteral("palette")).toObject();
        if (pal.isEmpty()) {
            // 容忍把颜色直接放在顶层
            p.hair = colorFrom(o.value(QStringLiteral("hair")), p.hair);
            p.outfit = colorFrom(o.value(QStringLiteral("outfit")), p.outfit);
            p.trim = colorFrom(o.value(QStringLiteral("trim")), p.trim);
            p.skin = colorFrom(o.value(QStringLiteral("skin")), p.skin);
            p.eyes = colorFrom(o.value(QStringLiteral("eyes")), p.eyes);
            p.pants = colorFrom(o.value(QStringLiteral("pants")), p.pants);
            p.shoes = colorFrom(o.value(QStringLiteral("shoes")), p.shoes);
        } else {
            p.hair = colorFrom(pal.value(QStringLiteral("hair")), p.hair);
            p.outfit = colorFrom(pal.value(QStringLiteral("outfit")), p.outfit);
            p.trim = colorFrom(pal.value(QStringLiteral("trim")), p.trim);
            p.skin = colorFrom(pal.value(QStringLiteral("skin")), p.skin);
            p.eyes = colorFrom(pal.value(QStringLiteral("eyes")), p.eyes);
            p.pants = colorFrom(pal.value(QStringLiteral("pants")), p.pants);
            p.shoes = colorFrom(pal.value(QStringLiteral("shoes")), p.shoes);
        }
    } else {
        // 兼容 1.7B 的 XCL AI：它有时会输出「名字：… 配色：hair: #…」这样的文字方案而不是 JSON。
        const QString text = aiText.trimmed();
        if (text.isEmpty()) {
            if (error) *error = QStringLiteral("AI 返回的内容是空的，请重试或换一个 AI。");
            return false;
        }
        auto grabField = [&](const QString& keys) -> QString {
            const QRegularExpression re(QStringLiteral("(?:%1)\\s*[:：=]\\s*([^\\n\\r]+)").arg(keys),
                                        QRegularExpression::CaseInsensitiveOption);
            const auto m = re.match(text);
            return m.hasMatch() ? m.captured(1).trimmed() : QString();
        };
        p.name = cleanPlanName(grabField(QStringLiteral("名字|名称|皮肤名|name")));
        QString desc = grabField(QStringLiteral("描述|简介|说明|description"));
        if (desc.size() > 100) desc = desc.left(100);
        p.description = desc;
        p.style = grabField(QStringLiteral("风格|style")).left(40);
        const QString patField = grabField(QStringLiteral("图案|pattern|纹理"));
        auto detectPattern = [](const QString& s) {
            if (s.contains(QStringLiteral("star"), Qt::CaseInsensitive) || s.contains(QStringLiteral("星"))) return QStringLiteral("stars");
            if (s.contains(QStringLiteral("stripe"), Qt::CaseInsensitive) || s.contains(QStringLiteral("条"))) return QStringLiteral("stripes");
            if (s.contains(QStringLiteral("check"), Qt::CaseInsensitive) || s.contains(QStringLiteral("格"))) return QStringLiteral("checker");
            if (s.contains(QStringLiteral("sakura"), Qt::CaseInsensitive) || s.contains(QStringLiteral("樱")) || s.contains(QStringLiteral("花"))) return QStringLiteral("sakura");
            if (s.contains(QStringLiteral("tech"), Qt::CaseInsensitive) || s.contains(QStringLiteral("cyber"), Qt::CaseInsensitive)
                || s.contains(QStringLiteral("赛博")) || s.contains(QStringLiteral("机械")) || s.contains(QStringLiteral("电路"))) return QStringLiteral("tech");
            return QString();
        };
        QString pat = detectPattern(patField);
        if (pat.isEmpty()) {
            const QString rest = text;
            if (rest.contains(QStringLiteral("stars"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("星"))) pat = QStringLiteral("stars");
            else if (rest.contains(QStringLiteral("stripes"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("条纹"))) pat = QStringLiteral("stripes");
            else if (rest.contains(QStringLiteral("checker"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("格纹"))) pat = QStringLiteral("checker");
            else if (rest.contains(QStringLiteral("sakura"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("樱花"))) pat = QStringLiteral("sakura");
            else if (rest.contains(QStringLiteral("tech"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("cyber"), Qt::CaseInsensitive) || rest.contains(QStringLiteral("赛博"))) pat = QStringLiteral("tech");
        }
        p.pattern = pat.isEmpty() ? QStringLiteral("stars") : pat;
        p.ears = text.contains(QStringLiteral("耳朵：true"), Qt::CaseInsensitive) || text.contains(QStringLiteral("耳朵: true"), Qt::CaseInsensitive)
                 || text.contains(QStringLiteral("ears：true"), Qt::CaseInsensitive) || text.contains(QStringLiteral("ears: true"), Qt::CaseInsensitive)
                 || text.contains(QStringLiteral("猫耳")) || text.contains(QStringLiteral("狐耳")) || text.contains(QStringLiteral("兽耳"));

        const QRegularExpression cre(QStringLiteral(
            "(hair|头发|发色|outfit|外套|上衣|trim|点缀|装饰|skin|肤色|皮肤|eyes|眼睛|瞳色|pants|裤子|shoes|鞋子)"
            "\\s*[\"']?\\s*[:：=]\\s*[\"']?(#[0-9a-fA-F]{6})"), QRegularExpression::CaseInsensitiveOption);
        int roleHits = 0;
        auto it = cre.globalMatch(text);
        while (it.hasNext()) {
            const auto m = it.next();
            const QString k = m.captured(1).toLower();
            const QColor c(m.captured(2));
            if (!c.isValid()) continue;
            if (k.contains(QStringLiteral("hair")) || k.contains(QStringLiteral("发"))) p.hair = c;
            else if (k.contains(QStringLiteral("outfit")) || k.contains(QStringLiteral("衣"))) p.outfit = c;
            else if (k.contains(QStringLiteral("trim")) || k.contains(QStringLiteral("点")) || k.contains(QStringLiteral("饰"))) p.trim = c;
            else if (k.contains(QStringLiteral("skin")) || k.contains(QStringLiteral("肤"))) p.skin = c;
            else if (k.contains(QStringLiteral("eye")) || k.contains(QStringLiteral("眼")) || k.contains(QStringLiteral("瞳"))) p.eyes = c;
            else if (k.contains(QStringLiteral("pants")) || k.contains(QStringLiteral("裤"))) p.pants = c;
            else if (k.contains(QStringLiteral("shoe")) || k.contains(QStringLiteral("鞋"))) p.shoes = c;
            ++roleHits;
        }
        if (roleHits == 0) {
            const QRegularExpression hexRe(QStringLiteral("#[0-9a-fA-F]{6}"));
            QStringList hexes;
            auto hi = hexRe.globalMatch(text);
            while (hi.hasNext() && hexes.size() < 7) hexes << hi.next().captured(0);
            if (!hexes.isEmpty()) {
                p.hair = QColor(hexes.value(0)); p.outfit = QColor(hexes.value(1, hexes.value(0)));
                p.trim = QColor(hexes.value(2, p.outfit.lighter(155).name())); p.pants = QColor(hexes.value(3, p.pants.name()));
                p.shoes = QColor(hexes.value(4, p.shoes.name())); p.eyes = QColor(hexes.value(5, p.eyes.name()));
                if (hexes.size() >= 7) p.skin = QColor(hexes.value(6));
                ++roleHits;
            }
        }
        if (p.name.isEmpty() && roleHits == 0 && !p.ears && pat.isEmpty()) {
            if (error) *error = QStringLiteral("AI 返回的内容既不是 JSON，也没识别出名字/配色；请重试或换一个 AI（推荐 DeepSeek R1）。");
            return false;
        }
        if (p.name.isEmpty()) p.name = QStringLiteral("AI 设计皮肤");
    }
    tidyPalette(p);
    if (p.name.isEmpty()) p.name = QStringLiteral("未命名皮肤");
    if (p.description.isEmpty()) p.description = QStringLiteral("XCL work AI 皮肤工坊生成");
    if (p.style.isEmpty()) p.style = QStringLiteral("xcl");
    if (out) *out = p;
    return true;
}

Plan fallbackPlan(const QString& idea)
{
    const QString k = idea.toLower();
    Plan p;
    p.style = QStringLiteral("offline");
    p.description = QStringLiteral("离线快速设计（未调用 AI）");
    struct Preset { const char* key; const char* name; const char* hair; const char* outfit; const char* trim; const char* eyes; const char* pants; const char* shoes; const char* pattern; bool ears; };
    const Preset presets[] = {
        { "紫", "紫夜星语", "#3b2a68", "#6c5ce7", "#b9a7ff", "#ffd166", "#2b2b3a", "#f06595", "stars", false },
        { "cyber", "赛博霓虹", "#1d1f3a", "#6c5ce7", "#22d3ee", "#ff4d8d", "#1a1b2e", "#22d3ee", "tech", true },
        { "赛博", "赛博霓虹", "#1d1f3a", "#6c5ce7", "#22d3ee", "#ff4d8d", "#1a1b2e", "#22d3ee", "tech", true },
        { "粉", "樱色心跳", "#f7a8c4", "#ff8fb1", "#ffe0ec", "#ff5c8a", "#5b3a53", "#c45072", "sakura", true },
        { "樱", "樱色心跳", "#f7a8c4", "#ff8fb1", "#ffe0ec", "#ff5c8a", "#5b3a53", "#c45072", "sakura", true },
        { "蓝", "深海回响", "#1f3a5f", "#2c6bed", "#8fd3ff", "#f5d98b", "#15263d", "#0f1c2e", "stripes", false },
        { "海", "深海回响", "#1f3a5f", "#2c6bed", "#8fd3ff", "#f5d98b", "#15263d", "#0f1c2e", "stripes", false },
        { "绿", "森语旅人", "#2f4a2c", "#3e8e5a", "#b7e4a1", "#f3d37a", "#2a3328", "#6b4e35", "checker", false },
        { "森", "森语旅人", "#2f4a2c", "#3e8e5a", "#b7e4a1", "#f3d37a", "#2a3328", "#6b4e35", "checker", false },
        { "红", "赤焰骑士", "#3a1d23", "#c0392b", "#f6c28b", "#ffd166", "#2a1c20", "#7a1f1f", "stripes", false },
        { "金", "星辉王冠", "#5c4028", "#e2b84a", "#fff1b8", "#6c5ce7", "#2d2a3a", "#8c6420", "stars", false },
        { "白", "雪落无声", "#e9ecf5", "#9fb4ff", "#ffffff", "#6c5ce7", "#596080", "#3b4060", "stars", true },
        { "黑", "夜行猫影", "#20222b", "#3a3d52", "#b9a7ff", "#ffd166", "#191a22", "#6c5ce7", "stars", true },
        { "猫", "夜行猫影", "#20222b", "#3a3d52", "#b9a7ff", "#ffd166", "#191a22", "#6c5ce7", "stars", true },
        { "狐", "赤狐幻梦", "#b84a2a", "#f0a35e", "#fff0d4", "#ffd166", "#3a2020", "#7a2f1a", "sakura", true },
    };
    for (const Preset& pr : presets) {
        if (k.contains(QString::fromUtf8(pr.key))) {
            p.name = QString::fromUtf8(pr.name);
            p.hair = QColor(pr.hair); p.outfit = QColor(pr.outfit); p.trim = QColor(pr.trim);
            p.eyes = QColor(pr.eyes); p.pants = QColor(pr.pants); p.shoes = QColor(pr.shoes);
            p.pattern = QString::fromUtf8(pr.pattern); p.ears = pr.ears;
            break;
        }
    }
    if (p.name.isEmpty()) {
        p.name = QStringLiteral("星屑旅人");
        p.hair = QColor("#3b2a68"); p.outfit = QColor("#6c5ce7"); p.trim = QColor("#b9a7ff");
        p.eyes = QColor("#ffd166"); p.pants = QColor("#2b2b3a"); p.shoes = QColor("#f06595");
        p.pattern = QStringLiteral("stars");
        p.ears = k.contains(QStringLiteral("耳")) || k.contains(QStringLiteral("兽"));
    }
    p.skin = QColor("#f6d5c8");
    return p;
}

static void fillPattern(QPainter& p, QRandomGenerator& rng, const QRect& r, const Plan& plan,
                        bool outfitArea)
{
    const QColor base = outfitArea ? plan.outfit : plan.pants;
    const QColor tr = plan.trim;
    if (plan.pattern == QLatin1String("stripes")) {
        for (int y = r.top() + 2; y < r.bottom(); y += 4)
            p.fillRect(r.left(), y, r.width(), 1, QColor(tr.red(), tr.green(), tr.blue(), outfitArea ? 150 : 90));
    } else if (plan.pattern == QLatin1String("checker")) {
        for (int y = r.top(); y < r.bottom(); ++y)
            for (int x = r.left(); x < r.right(); ++x)
                if (((x - r.left()) + (y - r.top())) % 4 == 0)
                    p.fillRect(x, y, 1, 1, QColor(tr.red(), tr.green(), tr.blue(), 140));
    } else if (plan.pattern == QLatin1String("sakura")) {
        for (int i = 0; i < 8; ++i) {
            const int x = r.left() + rng.bounded(r.width());
            const int y = r.top() + rng.bounded(r.height());
            p.fillRect(x, y, 1, 1, QColor(0xff, 0xd9, 0xe6));
        }
    } else if (plan.pattern == QLatin1String("tech")) {
        for (int y = r.top() + 1; y < r.bottom(); y += 3) {
            const int x = r.left() + rng.bounded(qMax(1, r.width() - 2));
            p.fillRect(x, y, qMin(2, r.width()), 1, QColor(0x8f, 0xff, 0xff));
        }
    } else {
        // stars
        for (int i = 0; i < 7; ++i) {
            const int x = r.left() + rng.bounded(r.width());
            const int y = r.top() + rng.bounded(r.height());
            p.fillRect(x, y, 1, 1, tr.lighter(130));
        }
    }
    Q_UNUSED(base);
}

QImage renderSkin(const Plan& plan)
{
    QImage img(64, 64, QImage::Format_ARGB32);
    img.fill(Qt::transparent);
    QPainter p(&img);
    p.setRenderHint(QPainter::Antialiasing, false);

    const QColor hair = plan.hair, hairHi = plan.hair.lighter(140), hairLo = plan.hair.darker(135);
    const QColor outfit = plan.outfit, outfitLo = plan.outfit.darker(120), trim = plan.trim;
    const QColor skin = plan.skin, skinLo = plan.skin.darker(125), blush = QColor(0xf2, 0x9e, 0xb8);
    const QColor eyes = plan.eyes, pants = plan.pants, pantsLo = plan.pants.darker(120), shoes = plan.shoes;
    QRandomGenerator rng(qHash(plan.name + plan.style + plan.pattern) ^ 0x5A17u);

    auto fill = [&](int x, int y, int w, int h, const QColor& c) { p.fillRect(x, y, w, h, c); };
    auto px = [&](int x, int y, const QColor& c) { p.fillRect(x, y, 1, 1, c); };

    // ---------- Head ----------
    fill(8, 8, 8, 8, skin);                    // face
    fill(8, 0, 8, 8, hair);                    // top
    fill(16, 0, 8, 8, hairLo);                 // bottom
    fill(24, 8, 8, 8, hair);                   // back
    fill(0, 8, 8, 8, hair);                    // right
    fill(16, 8, 8, 8, hair);                   // left
    // side hair / skin
    fill(0, 12, 8, 4, skin); fill(16, 12, 8, 4, skin);
    fill(0, 8, 2, 8, hair); fill(6, 8, 2, 8, hair);
    fill(16, 8, 2, 8, hair); fill(22, 8, 2, 8, hair);
    // bangs
    fill(8, 8, 8, 3, hair);
    px(8, 11, hair); px(15, 11, hair); px(10, 11, hair); px(13, 11, hair);
    px(9, 10, hairHi); px(12, 10, hairHi); px(14, 9, hairHi);
    // face: eyes / blush / mouth
    px(10, 12, eyes); px(11, 12, eyes); px(13, 12, eyes); px(14, 12, eyes);
    px(10, 13, eyes.darker(130)); px(11, 13, eyes.darker(130));
    px(13, 13, eyes.darker(130)); px(14, 13, eyes.darker(130));
    px(10, 12, Qt::white); px(13, 12, Qt::white);
    px(9, 14, blush); px(15, 14, blush);
    px(11, 15, skin.darker(150)); px(12, 15, skin.darker(150));
    // back hair highlight
    fill(24, 8, 8, 2, hairHi);
    px(27, 10, trim); px(29, 12, trim); px(26, 14, hairHi);
    // hat layer: ears / hairpin
    if (plan.ears) {
        auto earLeft = [&](int ox, int oy) {
            px(ox + 1, oy + 0, hair.lighter(120)); px(ox + 2, oy + 0, hair.lighter(120));
            px(ox + 0, oy + 1, hair.lighter(120)); px(ox + 1, oy + 1, trim); px(ox + 2, oy + 1, trim); px(ox + 3, oy + 1, hair.lighter(120));
            px(ox + 0, oy + 2, hair); px(ox + 1, oy + 2, trim); px(ox + 2, oy + 2, trim); px(ox + 3, oy + 2, hair);
        };
        earLeft(40, 8);       // front hat
        fill(40, 8, 8, 3, Qt::transparent);
        earLeft(40, 8);
        // right ear (front): mirror
        px(45, 8, hair.lighter(120)); px(46, 8, hair.lighter(120));
        px(44, 9, hair.lighter(120)); px(45, 9, trim); px(46, 9, trim); px(47, 9, hair.lighter(120));
        px(44, 10, hair); px(45, 10, trim); px(46, 10, trim); px(47, 10, hair);
        // top layer ears
        fill(40, 0, 4, 4, Qt::transparent); fill(44, 0, 4, 4, Qt::transparent);
        px(41, 0, hair); px(42, 0, hair); px(40, 1, hair); px(41, 1, trim); px(42, 1, trim); px(43, 1, hair);
        px(45, 0, hair); px(46, 0, hair); px(44, 1, hair); px(45, 1, trim); px(46, 1, trim); px(47, 1, hair);
        // back ears hint
        px(57, 8, hairHi); px(58, 8, hairHi); px(56, 9, hairHi); px(57, 9, trim); px(58, 9, trim);
        px(62, 8, hairHi); px(63, 8, hairHi); px(60, 9, trim); px(61, 9, trim); px(62, 9, hairHi); px(63, 9, hairHi);
    } else {
        // hairpin / star
        px(11, 9, trim); px(13, 9, trim); px(12, 10, trim);
        px(12, 8, trim.lighter(130));
    }

    // ---------- Body ----------
    fill(20, 20, 8, 12, outfit);
    fill(32, 20, 8, 12, outfit);
    fill(16, 20, 4, 12, outfit);
    fill(28, 20, 4, 12, outfitLo);
    fill(20, 16, 8, 4, outfit);
    fill(28, 16, 8, 4, pants);
    fill(20, 20, 8, 1, trim);                    // collar
    fill(23, 21, 2, 7, trim);                    // zipper
    fill(20, 29, 8, 1, pantsLo);                 // belt
    px(24, 30, trim); px(24, 31, trim);
    fillPattern(p, rng, QRect(20, 21, 8, 8), plan, true);
    fillPattern(p, rng, QRect(32, 21, 8, 10), plan, true);
    fillPattern(p, rng, QRect(16, 21, 4, 10), plan, true);
    fillPattern(p, rng, QRect(28, 21, 4, 10), plan, true);
    px(20, 23, trim); px(27, 23, trim);          // shoulder accents

    // ---------- Arms ----------
    auto drawArm = [&](int fx, int bx, int rx, int lx, int tx, int bx2, int baseY) {
        fill(fx, baseY, 4, 8, outfit); fill(bx, baseY, 4, 8, outfit);
        fill(rx, baseY, 4, 8, outfitLo); fill(lx, baseY, 4, 8, outfitLo);
        fill(fx, baseY + 8, 4, 4, skin); fill(bx, baseY + 8, 4, 4, skin);
        fill(rx, baseY + 8, 4, 4, skinLo); fill(lx, baseY + 8, 4, 4, skinLo);
        fill(fx, baseY + 7, 4, 1, trim); fill(bx, baseY + 7, 4, 1, trim);
        fill(tx, baseY - 4, 4, 4, outfit); fill(bx2, baseY - 4, 4, 4, skinLo);
        fillPattern(p, rng, QRect(fx, baseY + 1, 4, 6), plan, true);
        fillPattern(p, rng, QRect(bx, baseY + 1, 4, 6), plan, true);
        // fingers
        px(fx, baseY + 11, skinLo); px(fx + 3, baseY + 11, skinLo);
    };
    drawArm(44, 52, 40, 48, 44, 48, 20);      // right arm: front 44,20 / top 44,16
    drawArm(36, 44, 32, 40, 36, 40, 52);      // left arm: front 36,52 / top 36,48

    // ---------- Legs ----------
    auto drawLeg = [&](int fx, int bx, int rx, int lx, int tx, int bx2, int baseY) {
        fill(fx, baseY, 4, 12, pants); fill(bx, baseY, 4, 12, pants);
        fill(rx, baseY, 4, 12, pantsLo); fill(lx, baseY, 4, 12, pantsLo);
        fill(fx, baseY + 10, 4, 2, shoes); fill(bx, baseY + 10, 4, 2, shoes);
        fill(rx, baseY + 10, 4, 2, shoes.darker(120)); fill(lx, baseY + 10, 4, 2, shoes.darker(120));
        fill(fx, baseY + 9, 4, 1, trim); fill(bx, baseY + 9, 4, 1, trim);
        fill(tx, baseY - 4, 4, 4, pants); fill(bx2, baseY - 4, 4, 4, shoes.darker(140));
        fillPattern(p, rng, QRect(fx, baseY + 1, 4, 7), plan, false);
    };
    drawLeg(4, 12, 0, 8, 4, 8, 20);            // right leg: front 4,20 / top 4,16
    drawLeg(20, 28, 16, 24, 20, 24, 52);        // left leg: front 20,52 / top 20,48

    p.end();
    return img;
}

QImage renderPreview(const Plan& plan)
{
    const QImage skin = renderSkin(plan);
    QImage out(16, 32, QImage::Format_ARGB32);
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing, false);
    auto blit = [&](const QRect& src, const QPoint& dst) {
        p.drawImage(dst, skin.copy(src));
    };
    // front view: head, body, arms, legs, hat hats overlay
    blit(QRect(8, 8, 8, 8), QPoint(4, 0));
    blit(QRect(40, 8, 8, 8), QPoint(4, 0));      // hat layer
    blit(QRect(20, 20, 8, 12), QPoint(4, 8));
    blit(QRect(44, 20, 4, 12), QPoint(0, 8));    // right arm
    blit(QRect(36, 52, 4, 12), QPoint(12, 8));   // left arm
    blit(QRect(4, 20, 4, 12), QPoint(4, 20));    // right leg
    blit(QRect(20, 52, 4, 12), QPoint(8, 20));   // left leg
    p.end();
    return out;
}

QString slugify(const QString& name)
{
    QString s = name.trimmed();
    s.replace(QRegularExpression(QStringLiteral("[\\\\/:*?\"<>|\\s]+")), QStringLiteral("-"));
    s.replace(QRegularExpression(QStringLiteral("-+")), QStringLiteral("-"));
    while (s.startsWith(QLatin1Char('-')) || s.startsWith(QLatin1Char('.'))) s.remove(0, 1);
    while (s.endsWith(QLatin1Char('-')) || s.endsWith(QLatin1Char('.'))) s.chop(1);
    if (s.isEmpty()) s = QStringLiteral("xcl-skin");
    if (s.size() > 40) s = s.left(40);
    return s;
}

bool saveSkinPng(const QImage& skin, const QString& dir, const Plan& plan,
                 QString* savedPath, QString* error)
{
    if (error) error->clear();
    if (!QDir().mkpath(dir)) {
        if (error) *error = QStringLiteral("无法创建目录：") + dir;
        return false;
    }
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    QString path = QDir(dir).filePath(slugify(plan.name) + QStringLiteral("-") + stamp + QStringLiteral(".png"));
    int n = 2;
    while (QFileInfo::exists(path))
        path = QDir(dir).filePath(slugify(plan.name) + QStringLiteral("-") + stamp + QStringLiteral("-") + QString::number(n++) + QStringLiteral(".png"));
    if (!skin.save(path, "PNG")) {
        if (error) *error = QStringLiteral("PNG 保存失败：") + path;
        return false;
    }
    if (savedPath) *savedPath = path;
    return true;
}

} // namespace SkinForge
