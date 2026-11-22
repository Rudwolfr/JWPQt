#include <QCoreApplication>
#include <QDebug>
#include <QElapsedTimer>
#include <QFile>
#include "kanjinfodata.h"

int main(int argc, char *argv[]) {
  QCoreApplication app(argc, argv);

  qDebug() << "=== Running KanjiInfoData Level & Lazy Loading Unit Test ===";

  KanjiInfoData infoData;

  // Search for kanjinfo.dat in standard locations
  QString datPath;
  QStringList searchPaths = {
      "kanjinfo.dat",
      "../kanjinfo.dat",
      "/home/rodolfo/QT/JWPxp/kanjinfo.dat",
      "/home/rodolfo/.jwpqt/kanjinfo.dat",
      "/usr/share/jwpqt/kanjinfo.dat",
      "/usr/local/share/jwpqt/kanjinfo.dat"
  };

  for (const QString &p : searchPaths) {
    if (QFile::exists(p)) {
      datPath = p;
      break;
    }
  }

  if (datPath.isEmpty() || !infoData.loadFile(datPath)) {
    qWarning() << "Could not find or load kanjinfo.dat for test. Checked paths:" << searchPaths;
    qDebug() << "Test basic level flags without binary file:";

    // Verify level bitmask constants
    Q_ASSERT(INFO_FIXED == 0x01);
    Q_ASSERT(INFO_STRINGS == 0x02);
    Q_ASSERT(INFO_EXTEND == 0x04);
    Q_ASSERT(INFO_ALL == (INFO_FIXED | INFO_STRINGS | INFO_EXTEND));

    KanjiInfoRecord rec;
    rec.clear();
    Q_ASSERT(!rec.valid);
    Q_ASSERT(rec.loadedLevels == 0);

    qDebug() << "PASS: Basic flag structure verified.";
    return 0;
  }

  qDebug() << "Successfully loaded:" << datPath;

  // Test character: '日' (U+65E5 - Sun / Day)
  QChar kanjiSun(0x65E5);

  // 1. Test getInfo with INFO_FIXED
  KanjiInfoRecord recFixed = infoData.getInfo(kanjiSun, INFO_FIXED);
  Q_ASSERT(recFixed.valid);
  Q_ASSERT(recFixed.loadedLevels == INFO_FIXED);
  Q_ASSERT(recFixed.strokes > 0);
  Q_ASSERT(recFixed.bushu > 0);
  Q_ASSERT(recFixed.meanings.isEmpty());
  Q_ASSERT(recFixed.on_yomi.isEmpty());
  Q_ASSERT(recFixed.kun_yomi.isEmpty());
  qDebug() << "PASS 1: INFO_FIXED loaded stroke count:" << recFixed.strokes
           << "bushu:" << recFixed.bushu << "meanings empty:" << recFixed.meanings.isEmpty();

  // 2. Test ensureLoaded for INFO_STRINGS
  bool okStrings = infoData.ensureLoaded(recFixed, INFO_STRINGS);
  Q_ASSERT(okStrings);
  Q_ASSERT(recFixed.loadedLevels == (INFO_FIXED | INFO_STRINGS));
  Q_ASSERT(!recFixed.meanings.isEmpty() || !recFixed.on_yomi.isEmpty());
  qDebug() << "PASS 2: ensureLoaded INFO_STRINGS loaded meanings:" << recFixed.meanings
           << "on_yomi:" << recFixed.on_yomi;

  // 3. Test ensureLoaded for INFO_EXTEND
  bool okExtend = infoData.ensureLoaded(recFixed, INFO_EXTEND);
  Q_ASSERT(okExtend);
  Q_ASSERT(recFixed.loadedLevels == INFO_ALL);
  qDebug() << "PASS 3: ensureLoaded INFO_EXTEND loaded levels:" << recFixed.loadedLevels;

  // 4. Test direct getInfo with INFO_ALL
  KanjiInfoRecord recAll = infoData.getInfo(kanjiSun, INFO_ALL);
  Q_ASSERT(recAll.valid);
  Q_ASSERT(recAll.loadedLevels == INFO_ALL);
  Q_ASSERT(recAll.strokes == recFixed.strokes);
  Q_ASSERT(recAll.bushu == recFixed.bushu);
  Q_ASSERT(recAll.meanings == recFixed.meanings);
  Q_ASSERT(recAll.on_yomi == recFixed.on_yomi);
  Q_ASSERT(recAll.kun_yomi == recFixed.kun_yomi);
  qDebug() << "PASS 4: getInfo INFO_ALL matches step-by-step lazy loaded record exactly.";

  // 5. Test getInfo with INFO_FIXED | INFO_EXTEND (skip strings)
  KanjiInfoRecord recFixedExtend = infoData.getInfo(kanjiSun, INFO_FIXED | INFO_EXTEND);
  Q_ASSERT(recFixedExtend.valid);
  Q_ASSERT(recFixedExtend.loadedLevels == (INFO_FIXED | INFO_EXTEND));
  Q_ASSERT(recFixedExtend.meanings.isEmpty());
  Q_ASSERT(recFixedExtend.strokes == recAll.strokes);
  qDebug() << "PASS 5: getInfo INFO_FIXED|INFO_EXTEND skipped strings properly.";

  // 6. Benchmark INFO_FIXED vs INFO_ALL over 10,000 lookups
  const int NUM_ITERATIONS = 10000;

  QElapsedTimer timerFixed;
  timerFixed.start();
  for (int i = 0; i < NUM_ITERATIONS; i++) {
    KanjiInfoRecord r = infoData.getInfo(kanjiSun, INFO_FIXED);
    Q_UNUSED(r);
  }
  qint64 timeFixedMs = timerFixed.nsecsElapsed() / 1000;

  QElapsedTimer timerAll;
  timerAll.start();
  for (int i = 0; i < NUM_ITERATIONS; i++) {
    KanjiInfoRecord r = infoData.getInfo(kanjiSun, INFO_ALL);
    Q_UNUSED(r);
  }
  qint64 timeAllMs = timerAll.nsecsElapsed() / 1000;

  qDebug() << QString("BENCHMARK (%1 iterations): INFO_FIXED = %2 us vs INFO_ALL = %3 us")
                  .arg(NUM_ITERATIONS)
                  .arg(timeFixedMs)
                  .arg(timeAllMs);

  qDebug() << "=== ALL KANJI INFO DATA TESTS PASSED SUCCESSFULLY! ===";
  return 0;
}
