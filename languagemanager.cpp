//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Application Language / Translator Manager       //
//                                                                   //
//===================================================================//

#include "languagemanager.h"
#include <QDir>
#include <QLibraryInfo>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

namespace {
QTranslator *s_qtTranslator = nullptr;
QTranslator *s_appTranslator = nullptr;
} // namespace

namespace LanguageManager {

QString effectiveLanguage(const QString &preference) {
  QString pref = preference.trimmed();
  if (pref == "es_MX" || pref.startsWith("es")) {
    return "es_MX";
  }
  if (pref == "en" || pref.startsWith("en_")) {
    return "en";
  }
  // "system" or empty -> inspect OS locale
  QLocale sys = QLocale::system();
  if (sys.language() == QLocale::Spanish) {
    return "es_MX";
  }
  return "en";
}

void installTranslators(QCoreApplication &app, const QString &overridePref) {
  if (s_appTranslator) {
    app.removeTranslator(s_appTranslator);
    delete s_appTranslator;
    s_appTranslator = nullptr;
  }
  if (s_qtTranslator) {
    app.removeTranslator(s_qtTranslator);
    delete s_qtTranslator;
    s_qtTranslator = nullptr;
  }

  QString pref = overridePref;
  if (pref.isEmpty()) {
    QSettings settings("JWPce", "JWPQt");
    pref = settings.value("ui/language", "system").toString();
  }

  QString lang = effectiveLanguage(pref);
  if (lang == "en") {
    QLocale::setDefault(QLocale(QLocale::English, QLocale::UnitedStates));
    return;
  }

  if (lang == "es_MX") {
    QLocale::setDefault(QLocale(QLocale::Spanish, QLocale::Mexico));

    // 1. Qt base translation (standard dialog buttons: OK, Cancel, Save, etc.)
    s_qtTranslator = new QTranslator(&app);
    const QString appTransDir = QCoreApplication::applicationDirPath() + "/translations";
    const QString sysTransDir = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    if (s_qtTranslator->load("qtbase_es", appTransDir) ||
        s_qtTranslator->load("qtbase_es", sysTransDir) ||
        s_qtTranslator->load("qt_es", appTransDir) ||
        s_qtTranslator->load("qt_es", sysTransDir)) {
      app.installTranslator(s_qtTranslator);
    } else {
      delete s_qtTranslator;
      s_qtTranslator = nullptr;
    }

    // 2. Application translation (external translations/ dir or embedded :/i18n/)
    s_appTranslator = new QTranslator(&app);
    if (s_appTranslator->load("jwpqt_es_MX", appTransDir) ||
        s_appTranslator->load("jwpqt_es_MX", ":/i18n")) {
      app.installTranslator(s_appTranslator);
    } else {
      delete s_appTranslator;
      s_appTranslator = nullptr;
    }
  }
}

} // namespace LanguageManager
