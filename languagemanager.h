//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Application Language / Translator Manager       //
//                                                                   //
//  Loads Qt base and application QTranslator catalogs (.qm) based   //
//  on the user's ui/language preference (system, en, es_MX).        //
//                                                                   //
//===================================================================//

#ifndef LANGUAGEMANAGER_H
#define LANGUAGEMANAGER_H

#include <QCoreApplication>
#include <QString>

namespace LanguageManager {

/**
 * @brief Return the effective language code ("en" or "es_MX")
 *        for a stored preference ("system", "en", "es_MX").
 */
QString effectiveLanguage(const QString &preference);

/**
 * @brief Install (or replace) Qt base and JWPQt translators on app.
 *        Reads ui/language from QSettings("JWPce", "JWPQt") if
 *        overridePref is empty.
 */
void installTranslators(QCoreApplication &app,
                        const QString &overridePref = QString());

} // namespace LanguageManager

#endif // LANGUAGEMANAGER_H
