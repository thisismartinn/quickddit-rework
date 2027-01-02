// Use Harmattan's native Qt 4 service framework outside the Qt 5 process.
#include <QCoreApplication>
#include <QTimer>
#include <MDataUri/MDataUri>
#include <maemo-meegotouch-interfaces/shareuiinterface.h>
#include <QRegExp>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (argc != 2) return 1;
    const QString link = QString::fromLatin1(argv[1]);
    if (!QRegExp("https://www[.]reddit[.]com/r/[A-Za-z0-9_]+/comments/[A-Za-z0-9]+/").exactMatch(link))
        return 1;
    MDataUri uri;
    uri.setMimeType("text/x-url");
    uri.setTextData(link);
    ShareUiInterface service("com.nokia.ShareUi");
    if (!uri.isValid() || !service.isValid()) return 2;
    service.share(QStringList() << uri.toString());
    QTimer::singleShot(500, &app, SLOT(quit()));
    return app.exec();
}
