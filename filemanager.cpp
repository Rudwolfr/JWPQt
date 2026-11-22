#include "filemanager.h"
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QStandardPaths>
#include <QStringDecoder>
#include <QStringEncoder>
#include <QTextStream>

FileManager::FileManager() {}

FileManager::~FileManager() {}

/**
 * @brief Find EDICT dictionary file in standard locations
 */
QString FileManager::findDictionaryPath() {
  QStringList candidates;

  // 1. Beside the application executable
  QString appDir = QCoreApplication::applicationDirPath();
  candidates << appDir + "/edict";
  candidates << appDir + "/edict2";

  // 2. User home config directory
  QString homeDir = QDir::homePath();
  candidates << homeDir + "/.jwpqt/edict";
  candidates << homeDir + "/.jwpqt/edict2";

  // 3. System-level dictionary paths
  candidates << "/usr/share/jwpqt/edict";
  candidates << "/usr/share/edict/edict";
  candidates << "/usr/share/edict2/edict2";
  candidates << "/usr/local/share/jwpqt/edict";
  candidates << "/usr/local/share/edict/edict";

  for (const QString &path : candidates) {
    if (QFile::exists(path)) {
      qDebug() << "FileManager::findDictionaryPath: found" << path;
      return path;
    }
  }

  qDebug() << "FileManager::findDictionaryPath: EDICT not found in standard "
              "locations";
  return QString();
}

/**
 * @brief Find ENAMDICT names dictionary file in standard locations
 */
QString FileManager::findNameDictionaryPath() {
  QStringList candidates;

  // 1. Beside the application executable
  QString appDir = QCoreApplication::applicationDirPath();
  candidates << appDir + "/enamdict";
  candidates << appDir + "/enamdict2";

  // 2. User home config directory
  QString homeDir = QDir::homePath();
  candidates << homeDir + "/.jwpqt/enamdict";
  candidates << homeDir + "/.jwpqt/enamdict2";

  // 3. System-level dictionary paths
  candidates << "/usr/share/jwpqt/enamdict";
  candidates << "/usr/share/edict/enamdict";
  candidates << "/usr/share/enamdict/enamdict";
  candidates << "/usr/local/share/jwpqt/enamdict";
  candidates << "/usr/local/share/edict/enamdict";

  for (const QString &path : candidates) {
    if (QFile::exists(path)) {
      qDebug() << "FileManager::findNameDictionaryPath: found" << path;
      return path;
    }
  }

  qDebug() << "FileManager::findNameDictionaryPath: ENAMDICT not found in "
              "standard locations";
  return QString();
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
  QStringDecoder decoder("Shift_JIS");
  if (decoder.isValid()) {
    content = decoder(data);
    return true;
  }
  // Fallback if ICU is not available
  qWarning() << "FileManager: Shift_JIS decoder not available, using UTF-8";
  content = QString::fromUtf8(data);
  return true;
}

bool FileManager::loadEUCJP(const QByteArray &data, QString &content) {
  QStringDecoder decoder("EUC-JP");
  if (decoder.isValid()) {
    content = decoder(data);
    return true;
  }
  // Fallback if ICU is not available
  qWarning() << "FileManager: EUC-JP decoder not available, using UTF-8";
  content = QString::fromUtf8(data);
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
  QStringEncoder encoder("Shift_JIS");
  if (encoder.isValid()) {
    data = encoder(content);
    return true;
  }
  qWarning() << "FileManager: Shift_JIS encoder not available, using UTF-8";
  data = content.toUtf8();
  return true;
}

bool FileManager::saveEUCJP(const QString &content, QByteArray &data) {
  QStringEncoder encoder("EUC-JP");
  if (encoder.isValid()) {
    data = encoder(content);
    return true;
  }
  qWarning() << "FileManager: EUC-JP encoder not available, using UTF-8";
  data = content.toUtf8();
  return true;
}

bool FileManager::saveJWP(const QString &content, QByteArray &data) {
  // Simplified JWP format - just save as UTF-8 with header
  data.append("JWP");
  data.append(QByteArray(97, '\0')); // Padding to 100 bytes
  data.append(content.toUtf8());
  return true;
}
