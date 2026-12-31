/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  Ishara Lakshan <ishara@tuta.io>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If
 * you modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include <QObject>
#include <QTest>

#include "base/global.h"
#include "gui/programupdater.h"

using namespace Qt::Literals::StringLiterals;

namespace
{
    QByteArray sampleReleasesPayload()
    {
        return QByteArrayLiteral(
            "["
            "  {"
            "    \"tag_name\": \"v0.3.0-draft.1\","
            "    \"name\": \"Draft Release\","
            "    \"draft\": true,"
            "    \"prerelease\": true,"
            "    \"html_url\": \"https://github.com/ish4ra/qVanta/releases/tag/v0.3.0-draft.1\","
            "    \"assets\": []"
            "  },"
            "  {"
            "    \"tag_name\": \"v0.2.1-beta.1\","
            "    \"name\": \"qVanta v0.2.1-beta.1\","
            "    \"draft\": false,"
            "    \"prerelease\": true,"
            "    \"body\": \"Beta fixes\","
            "    \"html_url\": \"https://github.com/ish4ra/qVanta/releases/tag/v0.2.1-beta.1\","
            "    \"assets\": ["
            "      {"
            "        \"name\": \"qVanta-0.2.1-beta.1-macos-arm64.dmg\","
            "        \"size\": 42000000,"
            "        \"browser_download_url\": \"https://github.com/ish4ra/qVanta/releases/download/v0.2.1-beta.1/qVanta-0.2.1-beta.1-macos-arm64.dmg\""
            "      },"
            "      {"
            "        \"name\": \"qVanta-0.2.1-beta.1-macos-arm64.dmg.sha256\","
            "        \"size\": 100,"
            "        \"browser_download_url\": \"https://github.com/ish4ra/qVanta/releases/download/v0.2.1-beta.1/qVanta-0.2.1-beta.1-macos-arm64.dmg.sha256\""
            "      }"
            "    ]"
            "  },"
            "  {"
            "    \"tag_name\": \"v0.2.0\","
            "    \"name\": \"qVanta v0.2.0\","
            "    \"draft\": false,"
            "    \"prerelease\": false,"
            "    \"body\": \"Stable release\","
            "    \"html_url\": \"https://github.com/ish4ra/qVanta/releases/tag/v0.2.0\","
            "    \"assets\": ["
            "      {"
            "        \"name\": \"qVanta-0.2.0-windows-x64-setup.exe\","
            "        \"size\": 22000000,"
            "        \"browser_download_url\": \"https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-windows-x64-setup.exe\""
            "      },"
            "      {"
            "        \"name\": \"qVanta-0.2.0-windows-x64-setup.exe.sha256\","
            "        \"size\": 100,"
            "        \"browser_download_url\": \"https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-windows-x64-setup.exe.sha256\""
            "      },"
            "      {"
            "        \"name\": \"qVanta-0.2.0-linux-x86_64.AppImage\","
            "        \"size\": 168000000,"
            "        \"browser_download_url\": \"https://github.com/ish4ra/qVanta/releases/download/v0.2.0/qVanta-0.2.0-linux-x86_64.AppImage\""
            "      }"
            "    ]"
            "  }"
            "]");
    }
}

class TestProgramUpdater final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestProgramUpdater)

public:
    TestProgramUpdater() = default;

private slots:
    void testCompareVersions() const
    {
        QCOMPARE(ProgramUpdater::compareVersions(u"0.2.0"_s, u"0.2.0"_s), 0);
        QCOMPARE(ProgramUpdater::compareVersions(u"v0.2.0"_s, u"0.2.0"_s), 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.2.0"_s, u"0.2.0-beta.1"_s) > 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.2.0-beta.2"_s, u"0.2.0-beta.1"_s) > 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.2.0-beta.10"_s, u"0.2.0-beta.2"_s) > 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.2.0-rc.1"_s, u"0.2.0-beta.9"_s) > 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.2.1"_s, u"0.2.0"_s) > 0);
        QVERIFY(ProgramUpdater::compareVersions(u"0.1.0-beta.2"_s, u"0.2.0-beta.1"_s) < 0);
        QVERIFY(ProgramUpdater::isVersionMoreRecent(u"v0.2.0"_s, u"0.2.0-beta.1"_s));
        QVERIFY(!ProgramUpdater::isVersionMoreRecent(u"v0.2.0-beta.1"_s, u"0.2.0"_s));
        QVERIFY(ProgramUpdater::isPrereleaseVersion(u"0.2.0-beta.1"_s));
        QVERIFY(!ProgramUpdater::isPrereleaseVersion(u"0.2.0"_s));
    }

    void testParseReleasesJsonChannelsAndAssets() const
    {
        const QByteArray payload = sampleReleasesPayload();

        // Stable channel on 0.2.0-beta.1 picks 0.2.0 (skips 0.2.1-beta.1 and draft)
        const auto stableWin = ProgramUpdater::parseReleasesJson(payload, u"0.2.0-beta.1"_s, false, u"windows-x64"_s);
        QVERIFY(stableWin.has_value());
        QCOMPARE(stableWin->version, u"0.2.0"_s);
        QVERIFY(!stableWin->isPrerelease);
        QCOMPARE(stableWin->asset.name, u"qVanta-0.2.0-windows-x64-setup.exe"_s);
        QVERIFY(stableWin->asset.sha256Url.isValid());

        // Stable channel already on 0.2.0 sees no update
        const auto alreadyLatest = ProgramUpdater::parseReleasesJson(payload, u"0.2.0"_s, false, u"windows-x64"_s);
        QVERIFY(!alreadyLatest.has_value());

        // Beta channel on 0.2.0 picks 0.2.1-beta.1 and matches macOS DMG + sha256
        const auto betaMac = ProgramUpdater::parseReleasesJson(payload, u"0.2.0"_s, true, u"macos-arm64"_s);
        QVERIFY(betaMac.has_value());
        QCOMPARE(betaMac->version, u"0.2.1-beta.1"_s);
        QVERIFY(betaMac->isPrerelease);
        QCOMPARE(betaMac->asset.name, u"qVanta-0.2.1-beta.1-macos-arm64.dmg"_s);
        QVERIFY(betaMac->asset.sha256Url.isValid());

        // Linux AppImage match
        const auto stableLinux = ProgramUpdater::parseReleasesJson(payload, u"0.1.0"_s, false, u"linux-x86_64"_s);
        QVERIFY(stableLinux.has_value());
        QCOMPARE(stableLinux->asset.name, u"qVanta-0.2.0-linux-x86_64.AppImage"_s);
    }

    void testExtractSha256Hex() const
    {
        const QByteArray sample = QByteArrayLiteral("8C1568A71E2C8624CF518E804309B0EB299C760C9CB17DC4F61AEBB5DF83504E  qVanta-0.2.0-macos-arm64.dmg\n");
        QCOMPARE(ProgramUpdater::extractSha256Hex(sample),
            u"8c1568a71e2c8624cf518e804309b0eb299c760c9cb17dc4f61aebb5df83504e"_s);
        QVERIFY(ProgramUpdater::extractSha256Hex(QByteArrayLiteral("not-a-checksum")).isEmpty());
    }
};

QTEST_MAIN(TestProgramUpdater)
#include "testprogramupdater.moc"
