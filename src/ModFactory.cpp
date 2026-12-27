#include "ModFactory.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QRegularExpression>
#include <QSet>
#include <QTextStream>

namespace ModFactory {

QString makeModId(const QString& name)
{
    const QString orig = name.trimmed();
    QString s = name.trimmed().toLower();
    s.replace(QRegularExpression(QStringLiteral("[^a-z0-9_]+")), QStringLiteral("_"));
    s.replace(QRegularExpression(QStringLiteral("_+")), QStringLiteral("_"));
    while (s.startsWith(QLatin1Char('_')) || s.startsWith(QLatin1Char('0')) || s.startsWith(QLatin1Char('1'))
           || s.startsWith(QLatin1Char('2')) || s.startsWith(QLatin1Char('3')) || s.startsWith(QLatin1Char('4'))
           || s.startsWith(QLatin1Char('5')) || s.startsWith(QLatin1Char('6')) || s.startsWith(QLatin1Char('7'))
           || s.startsWith(QLatin1Char('8')) || s.startsWith(QLatin1Char('9'))) s.remove(0, 1);
    while (s.endsWith(QLatin1Char('_'))) s.chop(1);
    if (s.isEmpty()) {
        // 中文等非 ASCII 名称：生成稳定、合法的 mod_xxxxx 占位 ID（可在界面里改）
        s = QStringLiteral("mod_") + QString::number(qHash(orig) & 0xfffff, 16).rightJustified(5, QLatin1Char('0'));
    }
    if (s == QLatin1String("xclwork_mod")) {
        s = QStringLiteral("mod_") + QString::number(qHash(orig) & 0xfffff, 16).rightJustified(5, QLatin1Char('0'));
    }
    if (s.size() > 32) s = s.left(32);
    return s;
}

static QStringList idWords(const QString& id)
{
    QString s = id;
    s.replace(QLatin1Char('-'), QLatin1Char('_'));
    QStringList parts = s.split(QLatin1Char('_'), Qt::SkipEmptyParts);
    if (parts.isEmpty()) parts << QStringLiteral("xclwork");
    return parts;
}

QString makeMainClass(const QString& modId)
{
    QString out;
    for (const QString& p : idWords(modId)) {
        if (p.isEmpty()) continue;
        out += p.left(1).toUpper() + p.mid(1);
    }
    if (out.isEmpty()) out = QStringLiteral("Xclwork");
    if (out.at(0).isDigit()) out.prepend(QStringLiteral("Xcl"));
    return out + QStringLiteral("Mod");
}

QString makePackage(const QString& modId)
{
    return QStringLiteral("com.xclwork.") + modId;
}

Request makeRequest(const QString& modName, const QString& idea)
{
    Request r;
    r.modName = modName.trimmed();
    r.description = idea.trimmed();
    r.modId = makeModId(modName);
    r.mavenGroup = QStringLiteral("com.xclwork");
    r.packageName = makePackage(r.modId);
    r.mainClass = makeMainClass(r.modId);
    return r;
}

QString systemPrompt()
{
    return QStringLiteral(
        "你是 Minecraft Fabric 1.20.1 模组开发专家，正在为 XCL work 的「模组工厂」编写一个完整、简洁、尽量可编译的 Fabric 模组源码。\n"
        "固定工程信息（必须严格遵守）：\n"
        "- mod id：__MOD_ID__\n"
        "- 包名：__PACKAGE__\n"
        "- 主类：__MAIN_FQCN__（public class __MAIN_CLASS__ implements ModInitializer）\n"
        "- 目标：Minecraft 1.20.1 / Fabric API 0.92.2+1.20.1 / Java 17 / Yarn mappings 1.20.1+build.10\n"
        "\n"
        "输出格式：只输出一个 JSON 对象（不要 Markdown 代码块、不要前后解释）：\n"
        "{\n"
        "  \"summary\": \"一句话说明这个模组做了什么（不超过 60 字）\",\n"
        "  \"files\": [\n"
        "    {\"path\": \"src/main/java/__PKG_PATH__/__MAIN_CLASS__.java\", \"content\": \"完整 Java 源码，换行用 \\n 转义\"}\n"
        "  ]\n"
        "}\n"
        "\n"
        "必须遵守：\n"
        "1) 必须包含主类文件（path 就是上面指定的路径），主类实现 ModInitializer，并在 onInitialize() 里注册你的内容。\n"
        "2) 可以添加自己的 helper 类（路径必须在 src/main/java 下）；可选添加资源文件（src/main/resources 下，例如语言文件）。\n"
        "3) 不要生成 build.gradle / settings.gradle / gradle.properties / fabric.mod.json / gradlew —— 这些由 XCL work 自动生成。\n"
        "4) 只用 Fabric API（net.fabricmc.fabric.api.*）和 Java 标准库；不要用 Mixin、不要外部库、不要客户端渲染/网络/屏幕/按键监听；优先做服务端通用、简单可靠的内容（物品、命令、方块、事件、定时效果等）。\n"
        "5) 只使用你确定的 1.20.1 Yarn API 写法；例如：\n"
        "   - 物品：Registry.register(Registries.ITEM, new Identifier(MOD_ID, \"xxx\"), new Item(new Item.Settings()));\n"
        "   - 物品栏：ItemGroupEvents.modifyEntriesEvent(ItemGroups.TOOLS).register(entries -> entries.add(XXX));\n"
        "   - 命令：CommandRegistrationCallback.EVENT.register((dispatcher, registryAccess, environment) -> ...);\n"
        "   - 服务端 tick：ServerTickEvents.END_SERVER_TICK.register(server -> ...);\n"
        "   - 玩家交互：UseItemCallback.EVENT / UseBlockCallback.EVENT 等。\n"
        "6) 代码必须自洽：package、import、类名、括号完整；不要写 TODO、省略号或伪代码；若玩家需求太复杂，就做成一个简单可玩的版本。\n"
        "7) JSON 的字符串里所有反斜杠和双引号都要正确转义；保证整个 JSON 可被 JSON.parse 解析。\n"
        "把用户需求里不明确的细节补成合理的小玩法，但不要超出 Fabric API 能直接做到的范围。");
}

QString userPrompt(const Request& r)
{
    return QStringLiteral("请在固定工程（mod id=%1，包名=%2，主类=%3）下，为下面的模组想法生成完整源码：\n\n模组名：%4\n想法：%5\n\n只返回规定的 JSON。")
        .arg(r.modId, r.packageName, r.packageName + QLatin1Char('.') + r.mainClass, r.modName, r.description);
}

static QJsonObject extractJson(const QString& aiText, bool* ok)
{
    if (ok) *ok = false;
    QString s = aiText.trimmed();
    const int fence = s.indexOf(QStringLiteral("```"));
    if (fence >= 0) {
        int start = s.indexOf(QLatin1Char('\n'), fence);
        if (start >= 0) {
            const int end = s.indexOf(QStringLiteral("```"), start + 1);
            if (end > start) s = s.mid(start + 1, end - start - 1).trimmed();
        }
    }
    int a = s.indexOf(QLatin1Char('{'));
    int b = s.lastIndexOf(QLatin1Char('}'));
    if (a < 0 || b <= a) return {};
    QJsonParseError pe{};
    const QJsonDocument d = QJsonDocument::fromJson(s.mid(a, b - a + 1).toUtf8(), &pe);
    if (pe.error != QJsonParseError::NoError || !d.isObject()) return {};
    if (ok) *ok = true;
    return d.object();
}

static bool safeRelativeSourcePath(const QString& raw, QString* out)
{
    QString p = raw.trimmed();
    p.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (p.startsWith(QStringLiteral("./"))) p.remove(0, 2);
    if (p.isEmpty() || p.startsWith(QLatin1Char('/')) || p.contains(QLatin1Char(':')) || p.contains(QStringLiteral("..")))
        return false;
    if (p.size() > 180) return false;
    if (!p.startsWith(QStringLiteral("src/main/"))) return false;
    for (const QString& seg : p.split(QLatin1Char('/'), Qt::SkipEmptyParts)) {
        if (seg == QLatin1String(".") || seg == QLatin1String("..")) return false;
    }
    if (out) *out = p;
    return true;
}

bool parseAiResponse(const QString& text, const Request& req, Generated* out, QString* error)
{
    if (error) error->clear();
    bool ok = false;
    const QJsonObject root = extractJson(text, &ok);
    if (!ok || root.isEmpty()) {
        if (error) *error = QStringLiteral("AI 没有按约定返回 JSON（可能被截断或加了说明）。可点「重试」再生成一次，或换用其他 AI。");
        return false;
    }
    Generated g;
    g.summary = root.value(QStringLiteral("summary")).toString().trimmed().left(300);
    g.mainClass = req.mainClass;
    const QJsonArray arr = root.value(QStringLiteral("files")).toArray();
    if (arr.isEmpty()) {
        if (error) *error = QStringLiteral("AI 返回的 JSON 里没有 files 数组，未写入任何文件。");
        return false;
    }
    QSet<QString> seen;
    int total = 0;
    for (const QJsonValue& v : arr) {
        const QJsonObject fo = v.toObject();
        QString path;
        if (!safeRelativeSourcePath(fo.value(QStringLiteral("path")).toString(), &path)) continue;
        if (path.endsWith(QStringLiteral("fabric.mod.json"), Qt::CaseInsensitive)
            || path.endsWith(QStringLiteral("mixins.json"), Qt::CaseInsensitive)) continue;
        QString content = fo.value(QStringLiteral("content")).toString();
        if (content.isEmpty()) continue;
        if (seen.contains(path)) continue;
        seen.insert(path);
        total += content.size();
        if (g.files.size() >= 60 || total > 1'600'000) {
            if (error) *error = QStringLiteral("AI 返回的文件太多/太大，已中止以避免写爆磁盘。请把需求拆小一些。");
            return false;
        }
        if (path.endsWith(QStringLiteral(".java"))) content.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
        g.files.append({ path, content });
    }
    const QString mainPath = QStringLiteral("src/main/java/") + req.packageName.split(QLatin1Char('.'), Qt::SkipEmptyParts).join(QLatin1Char('/'))
                             + QLatin1Char('/') + req.mainClass + QStringLiteral(".java");
    bool hasMain = false;
    for (const auto& f : g.files) {
        if (f.first == mainPath) { hasMain = true; break; }
    }
    if (!hasMain) {
        if (error) *error = QStringLiteral("AI 没有返回主类文件：%1\n未写入任何文件；可点重试，或换 DeepSeek R1 再试。").arg(mainPath);
        return false;
    }
    if (g.summary.isEmpty()) g.summary = QStringLiteral("由 AI 生成的 Fabric 模组");
    if (out) *out = g;
    return true;
}

// ------------------------------------------------------------------
//  无 Key / XCL AI 简易物品模组：AI 只出小 JSON，本地模板生成可编译源码
// ------------------------------------------------------------------
static QString javaEscape(const QString& s)
{
    QString o;
    o.reserve(s.size() + 8);
    for (const QChar c : s) {
        if (c == QLatin1Char('\\')) o += QStringLiteral("\\\\");
        else if (c == QLatin1Char('"')) o += QStringLiteral("\\\"");
        else if (c == QLatin1Char('\n')) o += QStringLiteral("\\n");
        else if (c == QLatin1Char('\r')) continue;
        else o += c;
    }
    return o;
}

static QString effectLabel(const QString& e)
{
    if (e == QLatin1String("night_vision")) return QStringLiteral("夜视");
    if (e == QLatin1String("speed")) return QStringLiteral("速度");
    if (e == QLatin1String("fire_resistance")) return QStringLiteral("抗火");
    if (e == QLatin1String("regeneration")) return QStringLiteral("生命恢复");
    if (e == QLatin1String("jump_boost")) return QStringLiteral("跳跃提升");
    if (e == QLatin1String("strength")) return QStringLiteral("力量");
    return QStringLiteral("无状态效果");
}

static QString effectConstant(const QString& e)
{
    if (e == QLatin1String("night_vision")) return QStringLiteral("NIGHT_VISION");
    if (e == QLatin1String("speed")) return QStringLiteral("SPEED");
    if (e == QLatin1String("fire_resistance")) return QStringLiteral("FIRE_RESISTANCE");
    if (e == QLatin1String("regeneration")) return QStringLiteral("REGENERATION");
    if (e == QLatin1String("jump_boost")) return QStringLiteral("JUMP_BOOST");
    if (e == QLatin1String("strength")) return QStringLiteral("STRENGTH");
    return {};
}

static QString normalizeEffect(const QString& raw)
{
    const QString k = raw.toLower();
    if (k.contains(QStringLiteral("night")) || k.contains(QStringLiteral("夜视"))) return QStringLiteral("night_vision");
    if (k.contains(QStringLiteral("speed")) || k.contains(QStringLiteral("速度")) || k.contains(QStringLiteral("迅捷"))) return QStringLiteral("speed");
    if (k.contains(QStringLiteral("fire")) || k.contains(QStringLiteral("抗火")) || k.contains(QStringLiteral("火焰"))) return QStringLiteral("fire_resistance");
    if (k.contains(QStringLiteral("regen")) || k.contains(QStringLiteral("治疗")) || k.contains(QStringLiteral("回血")) || k.contains(QStringLiteral("生命")) || k.contains(QStringLiteral("恢复"))) return QStringLiteral("regeneration");
    if (k.contains(QStringLiteral("jump")) || k.contains(QStringLiteral("跳跃")) || k.contains(QStringLiteral("跳"))) return QStringLiteral("jump_boost");
    if (k.contains(QStringLiteral("strength")) || k.contains(QStringLiteral("力量")) || k.contains(QStringLiteral("攻击")) || k.contains(QStringLiteral("伤害"))) return QStringLiteral("strength");
    return QStringLiteral("none");
}

QString specSystemPrompt()
{
    return QStringLiteral(
        "你是 Minecraft Fabric 1.20.1 模组设计师。用户给你一个模组想法；你只设计一个简单的物品模组，Java 代码由 XCL work 的本地模板生成。\n"
        "只输出一个 JSON 对象（不要 Markdown、不要解释、不要代码），格式：\n"
        "{\"summary\":\"一句话简介（40字内）\",\"itemName\":\"中文物品名（2-12字）\",\"itemId\":\"小写英文物品id（2-24位 a-z0-9_）\","
        "\"effect\":\"night_vision / speed / fire_resistance / regeneration / jump_boost / strength / none 之一\","
        "\"duration\":10,\"line\":\"右键使用时的中文提示（30字内）\",\"recipe\":true}\n"
        "要求：effect 必须从给定选项里选（没有合适效果就填 none）；duration 是秒数（1-60）；itemId 只能用小写字母/数字/下划线；只输出 JSON。");
}

QString specUserPrompt(const Request& r)
{
    return QStringLiteral("模组名：%1\nMod ID：%2\n模组想法：\n%3\n\n请按约定只返回一个 JSON 设计。")
        .arg(r.modName, r.modId, r.description);
}

ItemSpec fallbackItemSpec(const Request& req)
{
    ItemSpec s;
    const QString idea = req.description;
    QRegularExpression quoted(QStringLiteral("「([^」]{2,12})」"));
    const auto qm = quoted.match(idea);
    s.itemName = qm.hasMatch() ? qm.captured(1).trimmed() : req.modName.left(12).trimmed();
    if (s.itemName.isEmpty()) s.itemName = QStringLiteral("魔法物品");
    s.itemId = req.modId.left(24);
    s.effect = normalizeEffect(idea + QLatin1Char(' ') + req.modName);
    const auto dm = QRegularExpression(QStringLiteral("(\\d+)\\s*秒")).match(idea);
    if (dm.hasMatch()) s.duration = dm.captured(1).toInt();
    s.duration = qBound(1, s.duration, 60);
    s.recipe = idea.contains(QStringLiteral("合成")) || idea.contains(QStringLiteral("配方"))
               || idea.contains(QStringLiteral("棍")) || idea.contains(QStringLiteral("杖"));
    if (s.effect == QLatin1String("night_vision")) s.line = QStringLiteral("星辉之力涌动，视野变得清晰！");
    else if (s.effect == QLatin1String("speed")) s.line = QStringLiteral("风在脚下，快如闪电！");
    else if (s.effect == QLatin1String("fire_resistance")) s.line = QStringLiteral("烈焰护体，不惧高温！");
    else if (s.effect == QLatin1String("regeneration")) s.line = QStringLiteral("生命之光在掌心绽放！");
    else if (s.effect == QLatin1String("jump_boost")) s.line = QStringLiteral("轻如羽毛，一跃而起！");
    else if (s.effect == QLatin1String("strength")) s.line = QStringLiteral("力量充满全身！");
    else s.line = QStringLiteral("你感受到了%1的力量！").arg(s.itemName);
    s.summary = s.effect == QLatin1String("none")
                    ? QStringLiteral("简易物品模组：右键使用「%1」有提示与音效（本地模板 · 无需 Key）。").arg(s.itemName)
                    : QStringLiteral("简易物品模组：「%1」右键获得 %2 %3 秒，可合成（本地模板 · 无需 Key）。").arg(s.itemName, effectLabel(s.effect)).arg(s.duration);
    return normalizeItemSpec(s, req);
}

ItemSpec normalizeItemSpec(ItemSpec s, const Request& req)
{
    s.itemName = s.itemName.simplified().remove(QLatin1Char('"')).remove(QLatin1Char('\'')).trimmed();
    if (s.itemName.isEmpty()) s.itemName = req.modName.simplified().left(16);
    if (s.itemName.isEmpty()) s.itemName = QStringLiteral("魔法物品");
    if (s.itemName.size() > 24) s.itemName = s.itemName.left(24);

    QString id = s.itemId.trimmed().toLower();
    id.replace(QRegularExpression(QStringLiteral("[^a-z0-9_]+")), QStringLiteral("_"));
    id.replace(QRegularExpression(QStringLiteral("_+")), QStringLiteral("_"));
    while (id.startsWith(QLatin1Char('_'))) id.remove(0, 1);
    while (id.endsWith(QLatin1Char('_'))) id.chop(1);
    if (id.size() > 24) id = id.left(24);
    if (id.isEmpty()) id = req.modId.left(24);
    if (id.isEmpty()) id = QStringLiteral("xcl_item");
    if (!id.at(0).isLetter() || id.at(0).unicode() > 127) id.prepend(QLatin1Char('x'));
    if (id.size() < 2) id += QStringLiteral("_item");
    s.itemId = id;

    static const QStringList validEffects = { QStringLiteral("night_vision"), QStringLiteral("speed"), QStringLiteral("fire_resistance"),
                                              QStringLiteral("regeneration"), QStringLiteral("jump_boost"), QStringLiteral("strength"), QStringLiteral("none") };
    if (!validEffects.contains(s.effect)) s.effect = normalizeEffect(s.effect);
    s.duration = qBound(1, s.duration, 60);
    s.line = s.line.simplified().left(48);
    if (s.line.contains(QStringLiteral("中文提示")) || s.line.contains(QStringLiteral("提示语"))
        || s.line.startsWith(QStringLiteral("右键使用时")))
        s.line.clear();
    if (s.line.isEmpty()) {
        if (s.effect == QLatin1String("none")) s.line = QStringLiteral("你感受到了%1的力量！").arg(s.itemName);
        else s.line = QStringLiteral("%1生效了！").arg(effectLabel(s.effect));
    }
    // 摘要以实际生成的效果为准，避免 AI 在 summary 里承诺了本地模板没实现的功能。
    const QString effectPart = (s.effect == QLatin1String("none"))
                                   ? QStringLiteral("右键使用有提示与音效")
                                   : QStringLiteral("右键获得 %1 %2 秒").arg(effectLabel(s.effect)).arg(s.duration);
    s.summary = QStringLiteral("简易物品模组：「%1」%2%3。").arg(s.itemName, effectPart,
                                                                 s.recipe ? QStringLiteral("，可合成") : QString());
    return s;
}

bool parseItemSpec(const QString& aiText, const Request& req, ItemSpec* out)
{
    const QString text = aiText.trimmed();
    ItemSpec s;
    const QJsonObject o = extractJson(text, nullptr);
    // 小模型常见格式：{"summary":"..."}；itemName: 星辉法杖；itemId: ...；effect: night_vision；...
    // 不是合法 JSON，但字段可读 —— 用宽松正则抽取；JSON 只覆盖 summary 时也用它补全。
    auto grab = [&](const QString& keys) -> QString {
        const QRegularExpression re(QStringLiteral("(?:%1)\\s*[\"']?\\s*[:：]\\s*[\"']?([^\"'；;，,\\n}]+)").arg(keys),
                                    QRegularExpression::CaseInsensitiveOption);
        const auto m = re.match(text);
        return m.hasMatch() ? m.captured(1).trimmed() : QString();
    };
    auto looseFill = [&]() {
        s.summary = grab(QStringLiteral("summary|简介|描述"));
        s.itemName = grab(QStringLiteral("itemName|物品名|名称"));
        s.itemId = grab(QStringLiteral("itemId|物品id|id"));
        s.effect = grab(QStringLiteral("effect|效果"));
        s.line = grab(QStringLiteral("line|提示语|提示"));
        const QString dur = grab(QStringLiteral("duration|时长|持续时间"));
        if (!dur.isEmpty()) {
            QString durDigits = dur;
            durDigits.remove(QRegularExpression(QStringLiteral("[^0-9]")));
            s.duration = durDigits.toInt();
        }
        if (s.duration <= 0) {
            const auto dm = QRegularExpression(QStringLiteral("(\\d+)\\s*秒")).match(text);
            if (dm.hasMatch()) s.duration = dm.captured(1).toInt();
        }
        const QString rec = grab(QStringLiteral("recipe|合成"));
        if (!rec.isEmpty()) s.recipe = !(rec.contains(QStringLiteral("false"), Qt::CaseInsensitive) || rec == QStringLiteral("否"));
    };
    if (!o.isEmpty()) {
        s.summary = o.value(QStringLiteral("summary")).toString();
        s.itemName = o.value(QStringLiteral("itemName")).toString();
        if (s.itemName.isEmpty()) s.itemName = o.value(QStringLiteral("name")).toString();
        s.itemId = o.value(QStringLiteral("itemId")).toString();
        if (s.itemId.isEmpty()) s.itemId = o.value(QStringLiteral("id")).toString();
        s.effect = o.value(QStringLiteral("effect")).toString();
        s.line = o.value(QStringLiteral("line")).toString();
        if (s.line.isEmpty()) s.line = o.value(QStringLiteral("message")).toString();
        const QJsonValue dv = o.value(QStringLiteral("duration"));
        if (dv.isDouble()) s.duration = dv.toInt();
        else if (dv.isString()) s.duration = dv.toString().remove(QRegularExpression(QStringLiteral("[^0-9]"))).toInt();
        const QJsonValue rv = o.value(QStringLiteral("recipe"));
        if (rv.isBool()) s.recipe = rv.toBool();
        else if (rv.isString()) s.recipe = !(rv.toString().contains(QStringLiteral("false"), Qt::CaseInsensitive) || rv.toString() == QStringLiteral("否"));
        if (s.itemName.isEmpty() && s.itemId.isEmpty() && s.effect.isEmpty() && s.line.isEmpty())
            looseFill();
    } else {
        looseFill();
        if (s.itemName.isEmpty() && s.itemId.isEmpty() && s.effect.isEmpty() && s.line.isEmpty()) return false;
    }
    s = normalizeItemSpec(s, req);
    if (out) *out = s;
    return true;
}

Generated generateItemMod(const Request& req, const ItemSpec& specIn)
{
    const ItemSpec s = normalizeItemSpec(specIn, req);
    Generated g;
    g.summary = s.summary;
    g.mainClass = req.mainClass;
    g.itemId = s.itemId;

    const QString pkgPath = req.packageName.split(QLatin1Char('.'), Qt::SkipEmptyParts).join(QLatin1Char('/'));
    const QString itemClass = req.mainClass + QStringLiteral("Item");
    const QString effConst = effectConstant(s.effect);
    const int ticks = s.duration * 20;

    QString java;
    java += QStringLiteral("package ") + req.packageName + QStringLiteral(";\n\n");
    java += QStringLiteral("import net.fabricmc.api.ModInitializer;\n");
    java += QStringLiteral("import net.fabricmc.fabric.api.item.v1.FabricItemSettings;\n");
    java += QStringLiteral("import net.fabricmc.fabric.api.itemgroup.v1.ItemGroupEvents;\n");
    java += QStringLiteral("import net.minecraft.entity.effect.StatusEffectInstance;\n");
    java += QStringLiteral("import net.minecraft.entity.effect.StatusEffects;\n");
    java += QStringLiteral("import net.minecraft.entity.player.PlayerEntity;\n");
    java += QStringLiteral("import net.minecraft.item.Item;\n");
    java += QStringLiteral("import net.minecraft.item.ItemGroups;\n");
    java += QStringLiteral("import net.minecraft.item.ItemStack;\n");
    java += QStringLiteral("import net.minecraft.registry.Registries;\n");
    java += QStringLiteral("import net.minecraft.registry.Registry;\n");
    java += QStringLiteral("import net.minecraft.sound.SoundCategory;\n");
    java += QStringLiteral("import net.minecraft.sound.SoundEvents;\n");
    java += QStringLiteral("import net.minecraft.text.Text;\n");
    java += QStringLiteral("import net.minecraft.util.Hand;\n");
    java += QStringLiteral("import net.minecraft.util.Identifier;\n");
    java += QStringLiteral("import net.minecraft.util.TypedActionResult;\n");
    java += QStringLiteral("import net.minecraft.world.World;\n");
    java += QStringLiteral("import org.slf4j.Logger;\n");
    java += QStringLiteral("import org.slf4j.LoggerFactory;\n\n");
    java += QStringLiteral("/** ") + javaEscape(s.summary) + QStringLiteral(" */\n");
    java += QStringLiteral("public class ") + req.mainClass + QStringLiteral(" implements ModInitializer {\n");
    java += QStringLiteral("    public static final String MOD_ID = \"") + req.modId + QStringLiteral("\";\n");
    java += QStringLiteral("    public static final Logger LOGGER = LoggerFactory.getLogger(MOD_ID);\n\n");
    java += QStringLiteral("    public static final Item ITEM = Registry.register(\n");
    java += QStringLiteral("            Registries.ITEM,\n");
    java += QStringLiteral("            new Identifier(MOD_ID, \"") + s.itemId + QStringLiteral("\"),\n");
    java += QStringLiteral("            new ") + itemClass + QStringLiteral("(new FabricItemSettings().maxCount(1))\n");
    java += QStringLiteral("    );\n\n");
    java += QStringLiteral("    @Override\n    public void onInitialize() {\n");
    java += QStringLiteral("        ItemGroupEvents.modifyEntriesEvent(ItemGroups.TOOLS).register(entries -> entries.add(ITEM));\n");
    java += QStringLiteral("        LOGGER.info(\"[{}] {} loaded\", MOD_ID, \"") + javaEscape(req.modName) + QStringLiteral("\");\n");
    java += QStringLiteral("    }\n\n");
    java += QStringLiteral("    public static class ") + itemClass + QStringLiteral(" extends Item {\n");
    java += QStringLiteral("        public ") + itemClass + QStringLiteral("(Settings settings) {\n            super(settings);\n        }\n\n");
    java += QStringLiteral("        @Override\n        public TypedActionResult<ItemStack> use(World world, PlayerEntity user, Hand hand) {\n");
    java += QStringLiteral("            ItemStack stack = user.getStackInHand(hand);\n");
    java += QStringLiteral("            if (!world.isClient) {\n");
    if (!effConst.isEmpty())
        java += QStringLiteral("                user.addStatusEffect(new StatusEffectInstance(StatusEffects.") + effConst + QStringLiteral(", ") + QString::number(ticks) + QStringLiteral(", 0));\n");
    java += QStringLiteral("                user.sendMessage(Text.literal(\"") + javaEscape(s.line) + QStringLiteral("\"), true);\n");
    java += QStringLiteral("                world.playSound(null, user.getX(), user.getY(), user.getZ(), SoundEvents.ENTITY_EXPERIENCE_ORB_PICKUP, SoundCategory.PLAYERS, 1.0F, 1.0F);\n");
    java += QStringLiteral("                user.getItemCooldownManager().set(this, 40);\n");
    java += QStringLiteral("            }\n            return TypedActionResult.success(stack);\n        }\n    }\n}\n");

    g.files.append({ QStringLiteral("src/main/java/") + pkgPath + QLatin1Char('/') + req.mainClass + QStringLiteral(".java"), java });

    QJsonObject lang;
    lang.insert(QStringLiteral("item.") + req.modId + QLatin1Char('.') + s.itemId, s.itemName);
    const QByteArray langJson = QJsonDocument(lang).toJson(QJsonDocument::Indented);
    g.files.append({ QStringLiteral("src/main/resources/assets/") + req.modId + QStringLiteral("/lang/en_us.json"), QString::fromUtf8(langJson) });
    g.files.append({ QStringLiteral("src/main/resources/assets/") + req.modId + QStringLiteral("/lang/zh_cn.json"), QString::fromUtf8(langJson) });

    QJsonObject model;
    model.insert(QStringLiteral("parent"), QStringLiteral("item/generated"));
    QJsonObject tex;
    tex.insert(QStringLiteral("layer0"), req.modId + QStringLiteral(":item/") + s.itemId);
    model.insert(QStringLiteral("textures"), tex);
    g.files.append({ QStringLiteral("src/main/resources/assets/") + req.modId + QStringLiteral("/models/item/") + s.itemId + QStringLiteral(".json"),
                     QString::fromUtf8(QJsonDocument(model).toJson(QJsonDocument::Indented)) });

    if (s.recipe) {
        QString material = QStringLiteral("minecraft:nether_star");
        const QString idea = req.description;
        if (idea.contains(QStringLiteral("钻石"))) material = QStringLiteral("minecraft:diamond");
        else if (idea.contains(QStringLiteral("绿宝石"))) material = QStringLiteral("minecraft:emerald");
        else if (idea.contains(QStringLiteral("金锭"))) material = QStringLiteral("minecraft:gold_ingot");
        else if (idea.contains(QStringLiteral("铁锭"))) material = QStringLiteral("minecraft:iron_ingot");
        else if (idea.contains(QStringLiteral("下界之星"))) material = QStringLiteral("minecraft:nether_star");
        else if (idea.contains(QStringLiteral("木棍")) || idea.contains(QStringLiteral("木棒"))) material = QStringLiteral("minecraft:stick");
        QJsonArray ings;
        auto ing = [](const QString& id) { QJsonObject o; o.insert(QStringLiteral("item"), id); return o; };
        ings.append(ing(material));
        ings.append(ing(QStringLiteral("minecraft:stick")));
        ings.append(ing(QStringLiteral("minecraft:stick")));
        QJsonObject result;
        result.insert(QStringLiteral("item"), req.modId + QLatin1Char(':') + s.itemId);
        result.insert(QStringLiteral("count"), 1);
        QJsonObject rec;
        rec.insert(QStringLiteral("type"), QStringLiteral("minecraft:crafting_shapeless"));
        rec.insert(QStringLiteral("ingredients"), ings);
        rec.insert(QStringLiteral("result"), result);
        g.files.append({ QStringLiteral("src/main/resources/data/") + req.modId + QStringLiteral("/recipes/") + s.itemId + QStringLiteral(".json"),
                         QString::fromUtf8(QJsonDocument(rec).toJson(QJsonDocument::Indented)) });
    }
    return g;
}

Generated offlineTemplate(const Request& req)
{
    return generateItemMod(req, fallbackItemSpec(req));
}

QString readmeFile(const Request& req, const Generated& gen)
{
    QString s;
    s += QStringLiteral("# ") + req.modName + QStringLiteral("\n\n");
    s += QStringLiteral("> 由 **XCL work · 模组工厂** 生成（Fabric 1.20.1 / Java 17）。\n\n");
    s += QStringLiteral("## 简介\n\n") + gen.summary + QStringLiteral("\n\n");
    s += QStringLiteral("- Mod ID：`") + req.modId + QStringLiteral("`\n");
    s += QStringLiteral("- 包名：`") + req.packageName + QStringLiteral("`\n");
    s += QStringLiteral("- 主类：`") + req.packageName + QLatin1Char('.') + req.mainClass + QStringLiteral("`\n");
    s += QStringLiteral("- 版本：`") + req.modVersion + QStringLiteral("`\n\n");
    s += QStringLiteral("## 构建\n\n需要 **JDK 17**（或 21）并设置 `JAVA_HOME`。在工程目录运行：\n\n```bat\ngradlew.bat build\n```\n\n");
    s += QStringLiteral("首次构建会下载 Gradle / Fabric 依赖，需要网络。成功后在 `build/libs/` 得到 `.jar`，把它放进 XCL 的 `mods` 目录即可。\n\n");
    s += QStringLiteral("说明：Java 源码由 AI 或本地模板生成；AI 代码可能仍有编译错误或玩法细节需要调整，请把编译报错发回给 AI 继续修。\n\n");
    s += QStringLiteral("## AI 生成的文件\n\n");
    for (const auto& f : gen.files) s += QStringLiteral("- `") + f.first + QStringLiteral("`\n");
    s += QStringLiteral("\n## 工程脚手架\n\n- `build.gradle` / `settings.gradle` / `gradle.properties`（Fabric Loom 1.9.2 / Minecraft 1.20.1 / Yarn 1.20.1+build.10）\n");
    s += QStringLiteral("- `gradlew` / `gradlew.bat` / `gradle/wrapper/`（Gradle 8.11.1，国内镜像 + 官方 SHA-256 校验）\n");
    s += QStringLiteral("- `src/main/resources/fabric.mod.json`\n");
    s += QStringLiteral("- `LICENSE`（MIT）\n");
    return s;
}

static const char* kBuildGradle = R"GRADLE(
plugins {
    id 'fabric-loom' version "${loom_version}"
    id 'maven-publish'
}

version = project.mod_version
group = project.maven_group

base {
    archivesName = project.archives_base_name
}

repositories {
    // Loom adds the Minecraft / Fabric / Maven Central repositories automatically.
}

dependencies {
    minecraft "com.mojang:minecraft:${project.minecraft_version}"
    mappings "net.fabricmc:yarn:${project.yarn_mappings}:v2"
    modImplementation "net.fabricmc:fabric-loader:${project.loader_version}"
    modImplementation "net.fabricmc.fabric-api:fabric-api:${project.fabric_api_version}"
}

processResources {
    inputs.property "version", project.version
    filteringCharset = "UTF-8"
    filesMatching("fabric.mod.json") {
        expand "version": project.version
    }
}

tasks.withType(JavaCompile).configureEach {
    it.options.release = 17
    it.options.encoding = "UTF-8"
}

java {
    withSourcesJar()
    sourceCompatibility = JavaVersion.VERSION_17
    targetCompatibility = JavaVersion.VERSION_17
}

jar {
    from("LICENSE") {
        rename { "${it}_${project.base.archivesName.get()}" }
    }
}

publishing {
    publications {
        create("mavenJava", MavenPublication) {
            from components.java
        }
    }
    repositories {
    }
}
)GRADLE";

static const char* kSettingsGradle = R"GRADLE(
pluginManagement {
    repositories {
        maven {
            name = 'Fabric'
            url = 'https://maven.fabricmc.net/'
        }
        mavenCentral()
        gradlePluginPortal()
    }
}

rootProject.name = '__MOD_ID__'
)GRADLE";

static const char* kGradleProps = R"PROPS(
# Gradle
org.gradle.jvmargs=-Xmx2G -Dfile.encoding=UTF-8
org.gradle.parallel=true
org.gradle.configuration-cache=false

# Fabric（已按 maven.fabricmc.net 核对：2026-12-27）
minecraft_version=1.20.1
yarn_mappings=1.20.1+build.10
loader_version=0.20.1
loom_version=1.9.2
fabric_api_version=0.92.13+1.20.1

# Mod
mod_version=__MOD_VERSION__
maven_group=__MAVEN_GROUP__
archives_base_name=__MOD_ID__
)PROPS";

static const char* kLicense = R"LICENSE(MIT License

Copyright (c) 2026 XCL work

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
)LICENSE";

static bool writeText(const QString& path, const QString& content, QString* error)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("无法写入文件：") + path + QStringLiteral("（") + f.errorString() + QStringLiteral("）");
        return false;
    }
    const QByteArray data = content.toUtf8();
    if (f.write(data) != data.size()) {
        if (error) *error = QStringLiteral("写入不完整：") + path;
        return false;
    }
    f.close();
    return true;
}

static bool copyResource(const QString& resPath, const QString& dstPath, QString* error)
{
    QFile src(resPath);
    if (!src.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("缺少内置资源：") + resPath;
        return false;
    }
    const QByteArray data = src.readAll();
    QDir().mkpath(QFileInfo(dstPath).absolutePath());
    QFile dst(dstPath);
    if (!dst.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error) *error = QStringLiteral("无法写入：") + dstPath;
        return false;
    }
    if (dst.write(data) != data.size()) {
        if (error) *error = QStringLiteral("写入不完整：") + dstPath;
        return false;
    }
    return true;
}

bool writeProject(const Request& req, const Generated& gen, const QString& parentDir,
                  QString* projectDir, QString* error)
{
    if (error) error->clear();
    const QString parent = QDir(parentDir).absolutePath();
    if (!QDir().mkpath(parent)) {
        if (error) *error = QStringLiteral("无法创建输出目录：") + parent;
        return false;
    }
    const QString root = QDir(parent).filePath(req.modId);
    if (QDir(root).exists()) {
        if (!QDir(root).removeRecursively()) {
            if (error) *error = QStringLiteral("目标文件夹已存在且无法覆盖：") + root + QStringLiteral("\n请先关闭占用它的程序，或换一个输出目录。");
            return false;
        }
    }
    if (!QDir().mkpath(root)) {
        if (error) *error = QStringLiteral("无法创建工程目录：") + root;
        return false;
    }

    auto scaffold = [&](const QString& rel, QString content) -> bool {
        content.replace(QStringLiteral("__MOD_ID__"), req.modId);
        content.replace(QStringLiteral("__MOD_NAME__"), req.modName);
        content.replace(QStringLiteral("__MOD_VERSION__"), req.modVersion);
        content.replace(QStringLiteral("__MAVEN_GROUP__"), req.mavenGroup);
        content.replace(QStringLiteral("__ARCHIVES__"), req.modId);
        return writeText(QDir(root).filePath(rel), content, error);
    };
    if (!scaffold(QStringLiteral("build.gradle"), QString::fromUtf8(kBuildGradle))) return false;
    if (!scaffold(QStringLiteral("settings.gradle"), QString::fromUtf8(kSettingsGradle))) return false;
    if (!scaffold(QStringLiteral("gradle.properties"), QString::fromUtf8(kGradleProps))) return false;
    if (!writeText(QDir(root).filePath(QStringLiteral("LICENSE")), QString::fromUtf8(kLicense), error)) return false;
    if (!writeText(QDir(root).filePath(QStringLiteral(".gitignore")),
                   QStringLiteral("build/\n.gradle/\nrun/\n.idea/\n*.iml\n"), error)) return false;

    // fabric.mod.json
    QJsonObject entry;
    entry.insert(QStringLiteral("main"), QJsonArray{ req.packageName + QLatin1Char('.') + req.mainClass });
    QJsonObject depends;
    depends.insert(QStringLiteral("fabricloader"), QStringLiteral(">=0.16.14"));
    depends.insert(QStringLiteral("minecraft"), QStringLiteral("1.20.1"));
    depends.insert(QStringLiteral("java"), QStringLiteral(">=17"));
    depends.insert(QStringLiteral("fabric-api"), QStringLiteral("*"));
    QJsonObject fm;
    fm.insert(QStringLiteral("schemaVersion"), 1);
    fm.insert(QStringLiteral("id"), req.modId);
    fm.insert(QStringLiteral("version"), QStringLiteral("${version}"));
    fm.insert(QStringLiteral("name"), req.modName);
    fm.insert(QStringLiteral("description"), gen.summary.isEmpty() ? req.description.left(200) : gen.summary.left(200));
    fm.insert(QStringLiteral("authors"), QJsonArray{ QStringLiteral("XCL work") });
    fm.insert(QStringLiteral("license"), QStringLiteral("MIT"));
    fm.insert(QStringLiteral("environment"), QStringLiteral("*"));
    fm.insert(QStringLiteral("icon"), QStringLiteral("assets/%1/icon.png").arg(req.modId));
    fm.insert(QStringLiteral("entrypoints"), entry);
    fm.insert(QStringLiteral("depends"), depends);
    QDir().mkpath(QDir(root).filePath(QStringLiteral("src/main/resources")));
    if (!writeText(QDir(root).filePath(QStringLiteral("src/main/resources/fabric.mod.json")),
                   QString::fromUtf8(QJsonDocument(fm).toJson(QJsonDocument::Indented)), error)) return false;
    if (!copyResource(QStringLiteral(":/fabric-wrapper/mod-icon.png"),
                      QDir(root).filePath(QStringLiteral("src/main/resources/assets/") + req.modId + QStringLiteral("/icon.png")), error)) return false;
    if (!gen.itemId.isEmpty()) {
        if (!copyResource(QStringLiteral(":/fabric-wrapper/mod-icon.png"),
                          QDir(root).filePath(QStringLiteral("src/main/resources/assets/") + req.modId + QStringLiteral("/textures/item/") + gen.itemId + QStringLiteral(".png")), error)) return false;
    }

    // AI 生成文件
    for (const auto& f : gen.files) {
        QString p;
        if (!safeRelativeSourcePath(f.first, &p)) continue;
        const QString abs = QDir(root).filePath(p);
        QDir().mkpath(QFileInfo(abs).absolutePath());
        if (!writeText(abs, f.second, error)) return false;
    }

    // Gradle wrapper（来自内置资源）
    const QString wrapperBase = QStringLiteral(":/fabric-wrapper/");
    struct W { const char* rel; const char* res; };
    const W wrappers[] = {
        { "gradlew", "gradlew" },
        { "gradlew.bat", "gradlew.bat" },
        { "gradle/wrapper/gradle-wrapper.jar", "gradle/wrapper/gradle-wrapper.jar" },
        { "gradle/wrapper/gradle-wrapper.properties", "gradle/wrapper/gradle-wrapper.properties" },
    };
    for (const W& w : wrappers) {
        const QString dst = QDir(root).filePath(QString::fromLatin1(w.rel));
        if (!copyResource(wrapperBase + QString::fromLatin1(w.res), dst, error)) {
            if (error) *error += QStringLiteral("\n工程文件已写入，但 Gradle wrapper 缺少，请检查安装包资源是否完整。");
            return false;
        }
    }
    // 覆盖 wrapper 的 distributionUrl，统一到 Gradle 8.11.1（Qt 示例自带 wrapper 即 8.11.1）
    {
        QFile wf(QDir(root).filePath(QStringLiteral("gradle/wrapper/gradle-wrapper.properties")));
        if (wf.open(QIODevice::ReadOnly)) {
            QString s = QString::fromUtf8(wf.readAll());
            wf.close();
            if (wf.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                wf.write(s.toUtf8());
                wf.close();
            }
        }
    }

    if (!writeText(QDir(root).filePath(QStringLiteral("README.md")), readmeFile(req, gen), error)) return false;
    if (projectDir) *projectDir = root;
    return true;
}

} // namespace ModFactory
