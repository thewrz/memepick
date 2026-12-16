#include "fakekwin.h"
#include "fakeportal.h"
#include "kwinpaste.h"
#include "paster.h"

#include <QSignalSpy>
#include <QTest>

#include <memory>
#include <optional>

using namespace FakePortalNames;

class PasterTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void init()
    {
        // Whatever the machine running this has, only the stand-ins may ever be typed into.
        qunsetenv("WAYLAND_DISPLAY");
        qunsetenv("WAYLAND_SOCKET");
        qputenv("XDG_RUNTIME_DIR", m_emptyDirectory.path().toUtf8());
        m_portal = std::make_unique<FakePortal>();
        if (!m_portal->isRunning()) {
            QFAIL("run this through ctest, which gives it a private session bus");
        }
    }

    void cleanup()
    {
        m_portal.reset();
    }

    void methodNamesSurviveTheSettingsFile()
    {
        for (const PasteMethod method : {PasteMethod::KWin, PasteMethod::Portal, PasteMethod::Manual}) {
            QCOMPARE(pasteMethodFromName(pasteMethodName(method)), method);
        }
        QCOMPARE(pasteMethodFromName(QStringLiteral("telepathy")), PasteMethod::KWin);
    }

    void kwinIsOnlyAvailableWhereItOffersTyping()
    {
        QVERIFY(!KWinPaste::isAvailable());
        {
            const FakeKWin compositor(FakeKWin::Typing::NotOffered);
            QVERIFY(!KWinPaste::isAvailable());
        }
        const FakeKWin kwin;
        QVERIFY(KWinPaste::isAvailable());
        QVERIFY(kwin.keys().isEmpty());
    }

    void kwinTypesWithoutThePortal()
    {
        const FakeKWin kwin;
        Paster paster(PasteMethod::KWin, {});
        paster.prepare();
        paster.paste();
        QCOMPARE(kwin.keys(), ctrlV);
        paster.paste();
        QCOMPARE(kwin.keys(), ctrlV + ctrlV);
        QVERIFY(portalIsLeftAlone());
    }

    void thePortalTypesWhereKWinCannot()
    {
        const FakeKWin compositor(FakeKWin::Typing::NotOffered);
        Paster paster(PasteMethod::KWin, {});
        QSignalSpy tokens(&paster, &Paster::restoreTokenChanged);
        paster.prepare();
        QTRY_COMPARE(tokens.count(), 1);
        paster.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
    }

    void choosingThePortalUsesItEvenUnderKWin()
    {
        const FakeKWin kwin;
        Paster paster(PasteMethod::Portal, {});
        paster.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
        QVERIFY(kwin.keys().isEmpty());
    }

    void manualTypesNothing()
    {
        const FakeKWin kwin;
        Paster paster(PasteMethod::Manual, {});
        paster.prepare();
        paster.paste();
        QVERIFY(portalIsLeftAlone());
        QVERIFY(kwin.keys().isEmpty());
    }

    /** The session is what keeps the "Remote Control" icon in the tray. */
    void leavingThePortalClosesItsSession()
    {
        const FakeKWin kwin;
        Paster paster(PasteMethod::Portal, {});
        paster.prepare();
        QTRY_COMPARE(m_portal->sessionsStarted, 1);
        QTest::qWait(50);

        paster.setMethod(PasteMethod::KWin);
        QTRY_COMPARE(m_portal->sessionsClosed, 1);

        paster.setMethod(PasteMethod::Portal);
        QTRY_COMPARE(m_portal->sessionsStarted, 2);
        paster.paste();
        QTRY_COMPARE(m_portal->keys, ctrlV);
    }

    void leavingThePortalWithdrawsAPromptStillOpen()
    {
        const FakeKWin kwin;
        m_portal->holdStart = true;
        Paster paster(PasteMethod::Portal, {});
        QSignalSpy failures(&paster, &Paster::failed);
        paster.prepare();
        QTRY_COMPARE(m_portal->restoreTokens.count(), 1);
        QTest::qWait(50);

        paster.setMethod(PasteMethod::Manual);
        QTRY_COMPARE(m_portal->sessionsClosed, 1);
        QCOMPARE(failures.count(), 0);
    }

    void aPortalLeftBehindIsNotReopenedWhenItRestarts()
    {
        const FakeKWin kwin;
        Paster paster(PasteMethod::Portal, {});
        paster.prepare();
        QTRY_COMPARE(m_portal->sessionsStarted, 1);
        QTest::qWait(50);
        m_portal.reset();
        QTest::qWait(50);
        paster.setMethod(PasteMethod::KWin);

        m_portal = std::make_unique<FakePortal>();
        QVERIFY(portalIsLeftAlone());
    }

private:
    /** Gives a session that should not be opened the time to show up. */
    bool portalIsLeftAlone() const
    {
        QTest::qWait(100);
        return m_portal->sessionOwners.isEmpty();
    }

    const QTemporaryDir m_emptyDirectory;
    std::unique_ptr<FakePortal> m_portal;
};

QTEST_GUILESS_MAIN(PasterTest)
#include "test_paster.moc"
