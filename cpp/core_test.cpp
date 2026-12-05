#include "src/chl.h"
#include <QFile>
#include <QTextStream>

int main(int argc, char** argv) {
    if (argc < 2) return 2;
    QString error;
    auto doc = ChlDocument::load(QString::fromLocal8Bit(argv[1]), &error);
    if (!doc) {
        QTextStream(stderr) << "load failed: " << error << "\n";
        return 1;
    }
    QFile f(QString::fromLocal8Bit(argv[1]));
    f.open(QIODevice::ReadOnly);
    const QByteArray original = f.readAll();
    const QByteArray rendered = dumpJsonObjects(doc->objects, doc->hadBom).toUtf8();
    int multistreams = 0;
    for (const JObjectPtr& tp : doc->tps)
        if (isMultistream(tp)) ++multistreams;
    int t2miChannels = 0;
    for (const JObjectPtr& channel : doc->channels)
        if (channel->integer("t2miPg", 0) || channel->integer("t2miPlpId", 0))
            ++t2miChannels;
    const QStringList issues = doc->validate();
    for (const QString& issue : issues) QTextStream(stdout) << "issue: " << issue << "\n";
    QTextStream(stdout) << "objects=" << doc->objects.size()
                        << " sats=" << doc->sats.size()
                        << " tps=" << doc->tps.size()
                        << " channels=" << doc->channels.size()
                        << " favs=" << doc->favs.size()
                        << " multistreamTps=" << multistreams
                        << " t2miChannels=" << t2miChannels
                        << " bytes=" << rendered.size()
                        << " original=" << original.size()
                        << " exact=" << (rendered == original ? "yes" : "no") << "\n";
    if (rendered != original) {
        int pos = 0;
        while (pos < rendered.size() && pos < original.size() && rendered[pos] == original[pos]) ++pos;
        QTextStream(stdout) << "first diff at " << pos << "\n";
        QTextStream(stdout) << "rendered: " << rendered.mid(qMax(0, pos - 80), 180) << "\n";
        QTextStream(stdout) << "original: " << original.mid(qMax(0, pos - 80), 180) << "\n";
    }
    if (!issues.isEmpty()) return 5;

    // Synthetic broken document: missing transponder reference + dangling favourite.
    {
        auto doc = std::make_shared<ChlDocument>();
        auto ch = std::make_shared<JObject>();
        ch->set("Type", jv(QStringLiteral("ch")));
        ch->set("TVType", jv(TV));
        ch->set("Index", jv(0));
        ch->set("TPIndex", jv(99));
        ch->set("Name", jv(QStringLiteral("Test channel")));
        doc->addObject(ch);
        auto fav = std::make_shared<JObject>();
        fav->set("Type", jv(QStringLiteral("fav")));
        fav->set("Index", jv(0));
        fav->set("Name", jv(QStringLiteral("Test favourite")));
        QVector<JValue> tvRefs;
        tvRefs.push_back(JValue::number(7LL));
        fav->set("TVChs", JValue::arrayValue(tvRefs));
        doc->addObject(fav);
        const QStringList broken = doc->validate();
        for (const QString& issue : broken) QTextStream(stdout) << "broken issue: " << issue << "\n";
        if (broken.size() != 4) {
            QTextStream(stderr) << "expected 4 validation issues, got " << broken.size() << "\n";
            return 6;
        }
        if (!broken.contains(QStringLiteral("[error] Test channel: missing transponder #99"))) {
            QTextStream(stderr) << "unexpected missing-transponder issue: " << broken.first() << "\n";
            return 6;
        }
        if (!broken.contains(QStringLiteral("[error] Favourite \"Test favourite\" (#0): missing TV channel #7"))) {
            QTextStream(stderr) << "unexpected missing-favourite issue: " << broken.first() << "\n";
            return 6;
        }
    }
    return rendered == original ? 0 : 3;
}
