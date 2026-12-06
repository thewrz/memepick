#include "previewgeometry.h"

#include <QImage>
#include <QQmlContext>
#include <QQmlEngine>
#include <QTemporaryDir>
#include <QtQuickTest>

namespace
{
/** Twice as high as it is wide, so its preview is taller than a tile and overlaps the neighbours. */
const QSize tallImageSize(300, 600);
}

/** Stands in for Picker where the QML under test asks where a preview goes; the answer is the real one. */
class PickerDouble : public QObject
{
    Q_OBJECT

public:
    Q_INVOKABLE QRectF previewRect(const QRectF &tile, const QSizeF &source, const QRectF &bounds) const
    {
        return PreviewGeometry::place(tile, source, bounds);
    }
};

/** Gives every test file in tests/qml the context the application gives its own QML. */
class QmlTestSetup : public QObject
{
    Q_OBJECT

public Q_SLOTS:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        engine->rootContext()->setContextProperty(QStringLiteral("picker"), &m_picker);
        engine->rootContext()->setContextProperty(QStringLiteral("tallImage"), writeTallImage());
    }

private:
    /** The path of an image for the tiles to show, written where the test run cleans up after itself. */
    QString writeTallImage() const
    {
        if (!m_fixtures.isValid()) {
            qFatal("no directory for the test images: %s", qPrintable(m_fixtures.errorString()));
        }
        const QString path = m_fixtures.filePath(QStringLiteral("tall.png"));
        QImage image(tallImageSize, QImage::Format_RGB32);
        image.fill(Qt::darkCyan);
        if (!image.save(path)) {
            qFatal("could not write the test image %s", qPrintable(path));
        }
        return path;
    }

    QTemporaryDir m_fixtures;
    PickerDouble m_picker;
};

QUICK_TEST_MAIN_WITH_SETUP(qml, QmlTestSetup)

#include "test_qml.moc"
