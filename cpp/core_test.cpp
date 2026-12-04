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
    return rendered == original ? 0 : 3;
}
