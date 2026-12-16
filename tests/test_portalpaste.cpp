#include "fakeportal.h"
#include "portalpaste.h"

#include <QGuiApplication>
#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace FakePortalNames;

class PortalPasteTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase()
    {
        QGuiApplication::setDesktopFileName(appId);
    }

    void init()
    {
        m_portal = std::make_unique<FakePortal>();
        // On a desktop's own bus the name is taken, and the keys would go to the focused window.
        if (!m_portal->isRunning()) {
            QFAIL("run this through ctest, which gives it a private session bus");
        }
    }

    void cleanup()
    {
        m_portal.reset();
    }

    void aPasteSendsCtrlV()
    {
        PortalPaste paste(QStringLiteral("saved"));
        paste.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
        QCOMPARE(m_portal->restoreTokens, QStringList{QStringLiteral("saved")});
    }

    void everySessionBelongsToTheSameApp()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy tokens(&paste, &PortalPaste::restoreTokenChanged);
        paste.prepare();
        QTRY_COMPARE(tokens.count(), 1);
        QCOMPARE(m_portal->sessionOwners, QStringList{appId});

        restartPortal();
        QTRY_COMPARE(tokens.count(), 2);
        QCOMPARE(m_portal->sessionOwners, QStringList{appId});
    }

    void aPortalWithoutARegistryStillPastes()
    {
        m_portal.reset();
        m_portal = std::make_unique<FakePortal>(false);
        PortalPaste paste(QStringLiteral("saved"));
        paste.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
    }

    void aRestartedPortalGetsANewSessionBeforeTheNextPaste()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy tokens(&paste, &PortalPaste::restoreTokenChanged);
        QSignalSpy failures(&paste, &PortalPaste::failed);
        paste.prepare();
        QTRY_COMPARE(tokens.count(), 1);
        const QString renewed = tokens.first().first().toString();

        restartPortal();
        QTRY_COMPARE(tokens.count(), 2);
        QCOMPARE(m_portal->restoreTokens, QStringList{renewed});

        paste.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
        QCOMPARE(m_portal->sessionsStarted, 1);
        QCOMPARE(failures.count(), 0);
    }

    void aPortalRestartedWhileOpeningTheSessionIsAskedAgain()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy tokens(&paste, &PortalPaste::restoreTokenChanged);
        m_portal->holdStart = true;
        paste.prepare();
        QTRY_COMPARE(m_portal->restoreTokens.count(), 1);
        QTest::qWait(50);

        restartPortal();
        QTRY_COMPARE(tokens.count(), 1);
    }

    void aPasteLostToARestartIsReportedAndNotSentLater()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy tokens(&paste, &PortalPaste::restoreTokenChanged);
        QSignalSpy failures(&paste, &PortalPaste::failed);
        m_portal->holdStart = true;
        paste.paste();
        QTRY_COMPARE(m_portal->restoreTokens.count(), 1);
        QTest::qWait(50);

        restartPortal();
        QTRY_COMPARE(tokens.count(), 1);
        QCOMPARE(failures.count(), 1);
        QTest::qWait(50);
        QVERIFY(m_portal->keys.isEmpty());
    }

    void aPasteLostToAClosedSessionIsReported()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy failures(&paste, &PortalPaste::failed);
        m_portal->holdStart = true;
        paste.paste();
        QTRY_COMPARE(m_portal->restoreTokens.count(), 1);
        QTest::qWait(50);

        m_portal->closeSession();
        QTRY_COMPARE(failures.count(), 1);
    }

    void aPortalThatWasNeverAskedIsLeftAloneWhenItRestarts()
    {
        PortalPaste paste(QStringLiteral("saved"));
        restartPortal();
        QTest::qWait(50);
        QVERIFY(m_portal->restoreTokens.isEmpty());
    }

    void aRefusedPasteIsReportedAndTheNextOneOpensANewSession()
    {
        PortalPaste paste(QStringLiteral("saved"));
        QSignalSpy tokens(&paste, &PortalPaste::restoreTokenChanged);
        QSignalSpy failures(&paste, &PortalPaste::failed);
        paste.prepare();
        QTRY_COMPARE(tokens.count(), 1);

        m_portal->forgetSession();
        paste.paste();
        QTRY_COMPARE(failures.count(), 1);
        QVERIFY(m_portal->keys.isEmpty());

        paste.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
        QCOMPARE(failures.count(), 1);
    }

private:
    void restartPortal()
    {
        m_portal.reset();
        m_portal = std::make_unique<FakePortal>();
        QVERIFY(m_portal->isRunning());
    }

    std::unique_ptr<FakePortal> m_portal;
};

QTEST_GUILESS_MAIN(PortalPasteTest)
#include "test_portalpaste.moc"
