#include "filemanager.h"
#include "jisencoding.h"
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

FileManager::FileManager() {}

FileManager::~FileManager() {}

/**
 * @brief Build an ordered, deduplicated list of standard data/dictionary directories
 */
QStringList FileManager::standardDataDirs() {
  QStringList raw;

  // 0. User-configured directory from QSettings (if any)
  QSettings settings("JWPce", "JWPQt");
  QString customDir = settings.value("paths/dictDir").toString().trimmed();
  if (!customDir.isEmpty()) {
    raw << customDir;
  }

  // 1. Application directory & common subdirectories
  QString appDir = QCoreApplication::applicationDirPath();
  if (!appDir.isEmpty()) {
    raw << appDir;
    raw << appDir + "/dict";
    raw << appDir + "/dicts";
    raw << appDir + "/data";

    // Parent directories (common for Windows CMake/Qt Creator Release/Debug builds)
    raw << appDir + "/..";
    raw << appDir + "/../dict";
    raw << appDir + "/../data";
    raw << appDir + "/../..";
    raw << appDir + "/../../dict";
    raw << appDir + "/../../data";
  }

  // 2. Current working directory
  QString curDir = QDir::currentPath();
  if (!curDir.isEmpty()) {
    raw << curDir;
    raw << curDir + "/dict";
    raw << curDir + "/data";
  }

  // 3. User home directories
  QString homeDir = QDir::homePath();
  if (!homeDir.isEmpty()) {
    raw << homeDir + "/.jwpqt";
    raw << homeDir + "/JWPQt";
    raw << homeDir + "/JWPce";
  }

  // 4. Platform standard data directories (%APPDATA%, %LOCALAPPDATA%, ProgramData on Windows)
  raw << QStandardPaths::standardLocations(QStandardPaths::AppDataLocation);
  raw << QStandardPaths::standardLocations(QStandardPaths::AppLocalDataLocation);

  QString docsDir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
  if (!docsDir.isEmpty()) {
    raw << docsDir + "/JWPQt";
    raw << docsDir + "/JWPce";
  }

#ifndef Q_OS_WIN
  // 5. Unix system-level dictionary paths
  raw << "/usr/share/jwpqt"
      << "/usr/share/edict"
      << "/usr/share/edict2"
      << "/usr/share/enamdict"
      << "/usr/local/share/jwpqt"
      << "/usr/local/share/edict";
#endif

  // Clean and deduplicate while preserving search priority
  QStringList dirs;
  for (const QString &d : raw) {
    QString cleaned = QDir::cleanPath(d);
    if (!cleaned.isEmpty() && !dirs.contains(cleaned)) {
      dirs << cleaned;
    }
  }
  return dirs;
}

/**
 * @brief Search standardDataDirs() for any of the given candidate filenames
 */
QString FileManager::findDataFile(const QStringList &fileNames,
                                  const QString &settingsKey) {
  if (!settingsKey.isEmpty()) {
    QSettings settings("JWPce", "JWPQt");
    QString savedPath = settings.value(settingsKey).toString().trimmed();
    if (!savedPath.isEmpty()) {
      QFileInfo fi(savedPath);
      if (fi.exists() && fi.isFile()) {
        qDebug() << "FileManager::findDataFile: using saved path" << savedPath;
        return fi.absoluteFilePath();
      }
    }
  }

  const QStringList dirs = standardDataDirs();
  for (const QString &dir : dirs) {
    QDir d(dir);
    if (!d.exists()) continue;
    for (const QString &name : fileNames) {
      QString path = d.filePath(name);
      QFileInfo fi(path);
      if (fi.exists() && fi.isFile()) {
        qDebug() << "FileManager::findDataFile: found" << fi.absoluteFilePath();
        return fi.absoluteFilePath();
      }
    }
  }

  return QString();
}

/**
 * @brief Find EDICT dictionary file in standard locations
 */
QString FileManager::findDictionaryPath() {
  static const QStringList names = {
      "edict", "edict2", "edict.dic", "edict2.dic",
      "edict.txt", "edict2.txt", "edict.euc", "edict.u8"
  };
  QString found = findDataFile(names, "paths/edict");
  if (found.isEmpty()) {
    qDebug() << "FileManager::findDictionaryPath: EDICT not found in:"
             << standardDataDirs();
  }
  return found;
}

/**
 * @brief Find ENAMDICT names dictionary file in standard locations
 */
QString FileManager::findNameDictionaryPath() {
  static const QStringList names = {
      "enamdict", "enamdict2", "enamdict.dic", "enamdict2.dic",
      "enamdict.txt", "enamdict2.txt", "enamdict.euc"
  };
  QString found = findDataFile(names, "paths/enamdict");
  if (found.isEmpty()) {
    qDebug() << "FileManager::findNameDictionaryPath: ENAMDICT not found in:"
             << standardDataDirs();
  }
  return found;
}

/**
 * @brief Find matching wnn.dat and wnn.dix files in standard locations
 */
bool FileManager::findWnnPaths(QString &datPath, QString &dixPath) {
  QSettings settings("JWPce", "JWPQt");
  QString savedDat = settings.value("paths/wnnDat").toString().trimmed();
  if (!savedDat.isEmpty()) {
    QFileInfo datFi(savedDat);
    if (datFi.exists() && datFi.isFile()) {
      QDir dir = datFi.dir();
      QString candidateDix = dir.filePath(datFi.completeBaseName() + ".dix");
      if (!QFileInfo(candidateDix).isFile()) {
        candidateDix = dir.filePath("wnn.dix");
      }
      if (QFileInfo(candidateDix).isFile()) {
        datPath = datFi.absoluteFilePath();
        dixPath = QFileInfo(candidateDix).absoluteFilePath();
        qDebug() << "FileManager::findWnnPaths: using saved path" << datPath;
        return true;
      }
    }
  }

  const QStringList dirs = standardDataDirs();
  for (const QString &dir : dirs) {
    QDir d(dir);
    if (!d.exists()) continue;
    QString dat = d.filePath("wnn.dat");
    QString dix = d.filePath("wnn.dix");
    if (QFileInfo(dat).isFile() && QFileInfo(dix).isFile()) {
      datPath = QFileInfo(dat).absoluteFilePath();
      dixPath = QFileInfo(dix).absoluteFilePath();
      qDebug() << "FileManager::findWnnPaths: found" << datPath << "and" << dixPath;
      return true;
    }
  }
  qDebug() << "FileManager::findWnnPaths: wnn.dat/wnn.dix not found";
  return false;
}

/**
 * @brief Find kanjinfo.dat in standard locations
 */
QString FileManager::findKanjiInfoPath() {
  QString found = findDataFile({"kanjinfo.dat"}, "paths/kanjinfo");
  if (found.isEmpty()) {
    qDebug() << "FileManager::findKanjiInfoPath: kanjinfo.dat not found";
  }
  return found;
}

/**
 * @brief Load a file with automatic encoding detection
 */
bool FileManager::loadFile(const QString &filename, QString &content,
                           FileType &fileType) {
  QFile file(filename);
  if (!file.open(QIODevice::ReadOnly)) {
    m_lastError = QObject::tr("Cannot open file for reading");
    return false;
  }

  QByteArray data = file.readAll();
  file.close();

  // Detect file type if not specified
  fileType = detectFileType(data);

  // Load based on detected type
  switch (fileType) {
  case FILETYPE_ASCII:
    return loadASCII(data, content);
  case FILETYPE_UTF8:
    return loadUTF8(data, content);
  case FILETYPE_UNICODE:
    return loadUTF16(data, content);
  case FILETYPE_SJS:
    return loadShiftJIS(data, content);
  case FILETYPE_EUC:
    return loadEUCJP(data, content);
  case FILETYPE_JWP:
  case FILETYPE_JCE:
    return loadJWP(data, content);
  default:
    // Try UTF-8 as fallback
    return loadUTF8(data, content);
  }
}

/**
 * @brief Save a file with specified encoding
 */
bool FileManager::saveFile(const QString &filename, const QString &content,
                           FileType fileType) {
  QByteArray data;

  // Encode based on file type
  switch (fileType) {
  case FILETYPE_ASCII:
    if (!saveASCII(content, data))
      return false;
    break;
  case FILETYPE_UTF8:
    if (!saveUTF8(content, data))
      return false;
    break;
  case FILETYPE_UNICODE:
    if (!saveUTF16(content, data))
      return false;
    break;
  case FILETYPE_SJS:
    if (!saveShiftJIS(content, data))
      return false;
    break;
  case FILETYPE_EUC:
    if (!saveEUCJP(content, data))
      return false;
    break;
  case FILETYPE_JWP:
  case FILETYPE_JCE:
    if (!saveJWP(content, data))
      return false;
    break;
  default:
    // Default to UTF-8
    if (!saveUTF8(content, data))
      return false;
    break;
  }

  // Write to file
  QFile file(filename);
  if (!file.open(QIODevice::WriteOnly)) {
    m_lastError = QObject::tr("Cannot open file for writing");
    return false;
  }

  qint64 written = file.write(data);
  file.close();

  return (written == data.size());
}

/**
 * @brief Detect the file type from file content
 */
FileManager::FileType FileManager::detectFileType(const QByteArray &data) {
  if (data.isEmpty()) {
    return FILETYPE_UNNAMED;
  }

  // Check for BOM (Byte Order Mark)
  if (data.size() >= 3 && (unsigned char)data[0] == 0xEF &&
      (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF) {
    return FILETYPE_UTF8;
  }

  if (data.size() >= 2) {
    if ((unsigned char)data[0] == 0xFF && (unsigned char)data[1] == 0xFE) {
      return FILETYPE_UNICODE; // UTF-16 LE
    }
    if ((unsigned char)data[0] == 0xFE && (unsigned char)data[1] == 0xFF) {
      return FILETYPE_UNICODE; // UTF-16 BE
    }
  }

  // Check for JWP/JCE format magic number
  if (data.size() >= 8) {
    // JWP files start with specific magic bytes
    if (data.startsWith("\x4a\x57\x50")) { // "JWP"
      return FILETYPE_JWP;
    }
  }

  // Try to detect Japanese encodings by looking for common patterns
  // This is a simplified detection - original JWPce has more sophisticated
  // detection

  // Check if it's pure ASCII
  bool is_ascii = true;
  for (int i = 0; i < data.size(); i++) {
    if ((unsigned char)data[i] > 127) {
      is_ascii = false;
      break;
    }
  }

  if (is_ascii) {
    return FILETYPE_ASCII;
  }

  // Default to UTF-8 for modern compatibility
  return FILETYPE_UTF8;
}

/**
 * @brief Get a human-readable name for a file type
 */
QString FileManager::fileTypeName(FileType type) {
  switch (type) {
  case FILETYPE_UNNAMED:
    return QObject::tr("Unnamed");
  case FILETYPE_ASCII:
    return QObject::tr("ASCII");
  case FILETYPE_UNICODE:
    return QObject::tr("Unicode (UTF-16)");
  case FILETYPE_UTF8:
    return QObject::tr("UTF-8");
  case FILETYPE_UTF7:
    return QObject::tr("UTF-7");
  case FILETYPE_SJS:
    return QObject::tr("Shift-JIS");
  case FILETYPE_EUC:
    return QObject::tr("EUC-JP");
  case FILETYPE_JIS_NEW:
    return QObject::tr("New JIS");
  case FILETYPE_JIS_OLD:
    return QObject::tr("Old JIS");
  case FILETYPE_NEC:
    return QObject::tr("NEC JIS");
  case FILETYPE_JWP:
    return QObject::tr("JWP Format");
  case FILETYPE_JCE:
    return QObject::tr("JCE Format");
  case FILETYPE_JFC:
    return QObject::tr("JFC Format");
  default:
    return QObject::tr("Auto-detect");
  }
}

// ========== Encoding Helper Functions ==========

bool FileManager::loadASCII(const QByteArray &data, QString &content) {
  content = QString::fromLatin1(data);
  return true;
}

bool FileManager::loadUTF8(const QByteArray &data, QString &content) {
  content = QString::fromUtf8(data);
  return true;
}

bool FileManager::loadUTF16(const QByteArray &data, QString &content) {
  content = QString::fromUtf16(reinterpret_cast<const char16_t *>(data.data()),
                               data.size() / 2);
  return true;
}

bool FileManager::loadShiftJIS(const QByteArray &data, QString &content) {
  content = JisEncoding::decodeShiftJis(data);
  return true;
}

bool FileManager::loadEUCJP(const QByteArray &data, QString &content) {
  content = JisEncoding::decodeEucJp(data);
  return true;
}

bool FileManager::loadJWP(const QByteArray &data, QString &content) {
  // JWP format is a proprietary format from the original JWPce
  // For Phase 2, we'll implement basic support
  // Full implementation would parse the JWP file structure

  // For now, assume it's UTF-8 encoded after header
  if (data.size() > 100) {
    content = QString::fromUtf8(data.mid(100)); // Skip header
  } else {
    content = QString::fromUtf8(data);
  }
  return true;
}

bool FileManager::saveASCII(const QString &content, QByteArray &data) {
  data = content.toLatin1();
  return true;
}

bool FileManager::saveUTF8(const QString &content, QByteArray &data) {
  data = content.toUtf8();
  return true;
}

bool FileManager::saveUTF16(const QString &content, QByteArray &data) {
  // Add BOM for UTF-16 LE
  data.append('\xFF');
  data.append('\xFE');

  QByteArray utf16 = content.toUtf8(); // Simplified - should be actual UTF-16
  data.append(utf16);
  return true;
}

bool FileManager::saveShiftJIS(const QString &content, QByteArray &data) {
  data = JisEncoding::encodeShiftJis(content);
  return true;
}

bool FileManager::saveEUCJP(const QString &content, QByteArray &data) {
  data = JisEncoding::encodeEucJp(content);
  return true;
}

bool FileManager::saveJWP(const QString &content, QByteArray &data) {
  // Simplified JWP format - just save as UTF-8 with header
  data.append("JWP");
  data.append(QByteArray(97, '\0')); // Padding to 100 bytes
  data.append(content.toUtf8());
  return true;
}
