//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - JIS / EUC-JP / Shift-JIS Encoding Helper        //
//                                                                   //
//  Provides portable EUC-JP, Shift-JIS, and JIS X 0208 / 0212       //
//  encoding and decoding that works even on Qt6 builds without      //
//  ICU (such as standard Windows MinGW/MSVC Qt6 distributions).     //
//                                                                   //
//===================================================================//

#ifndef JISENCODING_H
#define JISENCODING_H

#include <QByteArray>
#include <QChar>
#include <QHash>
#include <QString>

namespace JisEncoding {

/**
 * @brief Decode raw EUC-JP bytes to a QString.
 *
 * Uses Qt's QStringDecoder("EUC-JP") when available (ICU-enabled builds),
 * and falls back to the built-in JIS X 0208 / JIS X 0212 / JIS X 0201
 * decoder on non-ICU builds (e.g. standard Windows Qt6 binaries).
 */
QString decodeEucJp(const QByteArray &data);

/**
 * @brief Decode raw Shift-JIS bytes to a QString.
 *
 * Uses Qt's QStringDecoder("Shift_JIS") when available, and falls back
 * to the built-in Shift-JIS / JIS X 0208 / JIS X 0201 decoder otherwise.
 */
QString decodeShiftJis(const QByteArray &data);

/**
 * @brief Encode a QString into EUC-JP bytes.
 */
QByteArray encodeEucJp(const QString &text);

/**
 * @brief Encode a QString into Shift-JIS bytes.
 */
QByteArray encodeShiftJis(const QString &text);

/**
 * @brief Decode a single 2-byte EUC-JP sequence (JIS | 0x80) to Unicode.
 */
QChar decodeEucJpPair(quint8 hi, quint8 lo);

/**
 * @brief Convert a 16-bit JIS X 0208 code (row 0x21..0x74, cell 0x21..0x7E)
 *        to a Unicode character, or QChar() if unmapped.
 */
QChar jis0208ToUnicode(quint16 jis);

/**
 * @brief Populate a Unicode -> JIS X 0208 lookup map (for KanjiInfoData).
 */
void populateUnicodeToJisMap(QHash<ushort, quint16> &map);

} // namespace JisEncoding

#endif // JISENCODING_H
