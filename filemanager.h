#ifndef FILEMANAGER_H
#define FILEMANAGER_H

#include <QStringList>
#include <QString>
// Note: QTextCodec has been removed in Qt6
// Using QString's built-in encoding methods instead

/**
 * @brief File manager for opening and saving files with Japanese encoding
 * support
 *
 * This class simplifies the original JWP_file complex file I/O system.
 * It handles various Japanese text encodings and file formats.
 */
class FileManager {
public:
  // File encoding types (from original FILETYPE_* constants)
  enum FileType {
    FILETYPE_UNNAMED,    // Unnamed new file
    FILETYPE_AUTODETECT, // Autodetect file type
    FILETYPE_ASCII,      // ASCII text
    FILETYPE_UNICODE,    // Unicode (UTF-16)
    FILETYPE_UTF8,       // UTF-8
    FILETYPE_UTF7,       // UTF-7
    FILETYPE_SJS,        // Shift-JIS
    FILETYPE_EUC,        // EUC-JP
    FILETYPE_JIS_NEW,    // New JIS
    FILETYPE_JIS_OLD,    // Old JIS
    FILETYPE_NEC,        // NEC JIS
    FILETYPE_JWP,        // JWP format
    FILETYPE_JCE,        // JCE format
    FILETYPE_JFC         // JFC format
  };

  FileManager();
  ~FileManager();

  /**
   * @brief Load a file with automatic encoding detection
   * @param filename Path to the file
   * @param content Output parameter for file contents
   * @param fileType Output parameter for detected file type
   * @return true if successful, false otherwise
   */
  bool loadFile(const QString &filename, QString &content, FileType &fileType);

  /**
   * @brief Save a file with specified encoding
   * @param filename Path to the file
   * @param content Content to save
   * @param fileType Encoding to use for saving
   * @return true if successful, false otherwise
   */
  bool saveFile(const QString &filename, const QString &content,
                FileType fileType);

  /**
   * @brief Detect the file type from file content
   * @param data File data
   * @return Detected file type
   */
  static FileType detectFileType(const QByteArray &data);

  /**
   * @brief Get a human-readable name for a file type
   * @param type File type
   * @return File type name
   */
  static QString fileTypeName(FileType type);

  /**
   * @brief Search standard locations for the EDICT dictionary file
   * @return Path to EDICT file, or empty string if not found
   *
   * Search order:
   *   1. <app dir>/edict
   *   2. ~/.jwpqt/edict
   *   3. /usr/share/jwpqt/edict
   *   4. /usr/share/edict/edict
   */
  static QString findDictionaryPath();

  /**
   * @brief Search standard locations for the ENAMDICT names dictionary file
   * @return Path to ENAMDICT file, or empty string if not found
   *
   * Search order mirrors findDictionaryPath() but looks for enamdict.
   */
  static QString findNameDictionaryPath();

  /**
   * @brief Get the last error message
   * @return Last error message
   */
  QString lastError() const { return m_lastError; }

private:
  // Helper functions for different encodings
  bool loadASCII(const QByteArray &data, QString &content);
  bool loadUTF8(const QByteArray &data, QString &content);
  bool loadUTF16(const QByteArray &data, QString &content);
  bool loadShiftJIS(const QByteArray &data, QString &content);
  bool loadEUCJP(const QByteArray &data, QString &content);
  bool loadJWP(const QByteArray &data, QString &content);

  bool saveASCII(const QString &content, QByteArray &data);
  bool saveUTF8(const QString &content, QByteArray &data);
  bool saveUTF16(const QString &content, QByteArray &data);
  bool saveShiftJIS(const QString &content, QByteArray &data);
  bool saveEUCJP(const QString &content, QByteArray &data);
  bool saveJWP(const QString &content, QByteArray &data);

  QString m_lastError;
};

#endif // FILEMANAGER_H
