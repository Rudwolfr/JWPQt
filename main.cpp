#include "languagemanager.h"
#include "mainwindow.h"
#include <QApplication>
#include <QCommandLineParser>

/**
 * @brief Main entry point for Qt6 application
 *
 * This replaces the WinMain function from the original jwpce.cpp.
 * Instead of creating a window class, registering it, and running
 * a message loop, Qt handles all of that through QApplication.
 */
int main(int argc, char *argv[]) {
  // Create Qt application (replaces WinMain initialization)
  QApplication app(argc, argv);
  app.setApplicationName("JWPce");
  app.setApplicationVersion("1.67");
  app.setOrganizationName("JWPce");
  app.setOrganizationDomain("jwpce.org");

  // Install UI translations (Mexican Spanish / System / English) before creating widgets
  LanguageManager::installTranslators(app);

  // Parse command line arguments (replaces command line processing in
  // open_files)
  QCommandLineParser parser;
  parser.setApplicationDescription("Japanese Word Processor");
  parser.addHelpOption();
  parser.addVersionOption();
  parser.addPositionalArgument("files", "Files to open", "[files...]");
  parser.process(app);

  // Create and show main window (replaces CreateWindowEx and ShowWindow)
  MainWindow mainWindow;
  mainWindow.show();

  // Process command line file arguments
  const QStringList args = parser.positionalArguments();
  if (!args.isEmpty()) {
    mainWindow.openFile(args.first());
  }

  // Start Qt event loop (replaces GetMessage/DispatchMessage loop)
  return app.exec();
}
