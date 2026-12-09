
#include "tst_util.h"

#include "util/util.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

#define ADD_TEST(value, result)      QTest::newRow(QLocale().toString(value).toLocal8Bit()) << static_cast<double>(value) << result

void TestUtil::init()
{
    QLocale::setDefault(QLocale(QLocale::Dutch, QLocale::Belgium));
}

void TestUtil::cleanup()
{

}

void TestUtil::formatDouble_data()
{
    QTest::addColumn<double>("value");
    QTest::addColumn<QString>("result");

    ADD_TEST(3,             "3");
    ADD_TEST(4.00,          "4");
    ADD_TEST(3.500,         "3,5");
    ADD_TEST(31234,         "31234");

    ADD_TEST(11123456789,   "11123456789");
    ADD_TEST(3.123456789,   "3,123456789");

    ADD_TEST(0.0001,        "0,0001");
    ADD_TEST(0.00001,       "1E-05");
    ADD_TEST(0.000001,      "1E-06");

    ADD_TEST(0.00021,       "0,00021");
    ADD_TEST(0.000099,      "9,9E-05");

    ADD_TEST(0xFFFFFFFF,   "4294967295");
}

void TestUtil::formatDouble()
{
    QFETCH(double, value);
    QFETCH(QString, result);

    QString act = Util::formatDoubleForExport(value);

    QCOMPARE(act, result);
}

void TestUtil::decimalsFromRange()
{
    QCOMPARE(Util::decimalsFromRange(0, 100), 0);
    QCOMPARE(Util::decimalsFromRange(0, 0), 0);
    QCOMPARE(Util::decimalsFromRange(0.02, 0.0399), 2);
    QCOMPARE(Util::decimalsFromRange(0.0002, 0.000399), 4);
    QCOMPARE(Util::decimalsFromRange(2000, 3999), 0);
    QCOMPARE(Util::decimalsFromRange(200, 399), 0);
    QCOMPARE(Util::decimalsFromRange(0.02, 100), 0);
}

void TestUtil::roundToDecimals()
{
    QCOMPARE(Util::roundToDecimals(100, 0), 100);
    QCOMPARE(Util::roundToDecimals(100.02, 0), 100);
    QCOMPARE(Util::roundToDecimals(100.5, 0), 101);

    QCOMPARE(Util::roundToDecimals(100.05, 2), 100.05);
    QCOMPARE(Util::roundToDecimals(100.005, 2), 100.01);
    QCOMPARE(Util::roundToDecimals(100.004, 2), 100);
}

void TestUtil::findDemoFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString appDir = dir.path() + "/bin";
    QVERIFY(QDir().mkpath(appDir));

    QVERIFY(Util::findDemoFile(appDir).isEmpty());

    const QString shareDir = dir.path() + "/share/modbusscope";
    QVERIFY(QDir().mkpath(shareDir));
    QFile shareFile(shareDir + "/demo.csv");
    QVERIFY(shareFile.open(QIODevice::WriteOnly));
    shareFile.close();
    QCOMPARE(Util::findDemoFile(appDir), QFileInfo(shareFile).canonicalFilePath());

    QFile appFile(appDir + "/demo.csv");
    QVERIFY(appFile.open(QIODevice::WriteOnly));
    appFile.close();
    QCOMPARE(Util::findDemoFile(appDir), QFileInfo(appFile).canonicalFilePath());
}

static bool writeFile(const QString& path, const QByteArray& content)
{
    if (!QDir().mkpath(QFileInfo(path).absolutePath()))
    {
        return false;
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
    {
        return false;
    }
    return file.write(content) == content.size();
}

void TestUtil::findAdapterLicenseFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString appDir = dir.path() + "/bin";
    QVERIFY(QDir().mkpath(appDir));

    QVERIFY(Util::findAdapterLicenseFile(appDir, "modbus").isEmpty());

    const QString sharePath = dir.path() + "/share/doc/modbusscope/licenses/modbusadapter/LICENSE.md";
    QVERIFY(writeFile(sharePath, "license"));
    QCOMPARE(Util::findAdapterLicenseFile(appDir, "modbus"), QFileInfo(sharePath).canonicalFilePath());

    const QString appMdPath = appDir + "/licenses/modbusadapter/LICENSE.md";
    QVERIFY(writeFile(appMdPath, "license"));
    QCOMPARE(Util::findAdapterLicenseFile(appDir, "modbus"), QFileInfo(appMdPath).canonicalFilePath());

    const QString appPath = appDir + "/licenses/modbusadapter/LICENSE";
    QVERIFY(writeFile(appPath, "license"));
    QCOMPARE(Util::findAdapterLicenseFile(appDir, "modbus"), QFileInfo(appPath).canonicalFilePath());

    QVERIFY(Util::findAdapterLicenseFile(appDir, "iec104").isEmpty());
    QVERIFY(Util::findAdapterLicenseFile(appDir, "").isEmpty());

    QVERIFY(writeFile(dir.path() + "/licenses/xadapter/LICENSE", "license"));
    QVERIFY(Util::findAdapterLicenseFile(appDir, "../licenses/x").isEmpty());
}

void TestUtil::spdxLicenseId()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString plainPath = dir.path() + "/plain";
    QVERIFY(writeFile(plainPath, "SPDX-License-Identifier: GPL-3.0-only\n\nGNU GENERAL PUBLIC LICENSE\n"));
    QCOMPARE(Util::spdxLicenseId(plainPath), QString("GPL-3.0-only"));

    const QString commentPath = dir.path() + "/comment.md";
    QVERIFY(writeFile(commentPath, "<!-- SPDX-License-Identifier: LicenseRef-Proprietary -->\n# License\n"));
    QCOMPARE(Util::spdxLicenseId(commentPath), QString("LicenseRef-Proprietary"));

    const QString compactCommentPath = dir.path() + "/compact.md";
    QVERIFY(writeFile(compactCommentPath, "<!--SPDX-License-Identifier:MIT-->\n"));
    QCOMPARE(Util::spdxLicenseId(compactCommentPath), QString("MIT"));

    const QString compoundPath = dir.path() + "/compound";
    QVERIFY(writeFile(compoundPath, "SPDX-License-Identifier: MIT OR Apache-2.0\r\n"));
    QCOMPARE(Util::spdxLicenseId(compoundPath), QString("MIT OR Apache-2.0"));

    const QString compoundCommentPath = dir.path() + "/compound.md";
    QVERIFY(writeFile(compoundCommentPath,
                      "<!-- SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0 -->\n"));
    QCOMPARE(Util::spdxLicenseId(compoundCommentPath), QString("GPL-2.0-only WITH Classpath-exception-2.0"));

    const QString latePath = dir.path() + "/late";
    QVERIFY(writeFile(latePath, QByteArray("\n").repeated(20) + "SPDX-License-Identifier: MIT\n"));
    QVERIFY(Util::spdxLicenseId(latePath).isEmpty());

    const QString nonePath = dir.path() + "/none";
    QVERIFY(writeFile(nonePath, "GNU GENERAL PUBLIC LICENSE\n"));
    QVERIFY(Util::spdxLicenseId(nonePath).isEmpty());

    QVERIFY(Util::spdxLicenseId(dir.path() + "/missing").isEmpty());
    QVERIFY(Util::spdxLicenseId(QString()).isEmpty());
}

QTEST_GUILESS_MAIN(TestUtil)
