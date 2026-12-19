#include "tst_aboutdialog.h"

#include "../mocks/mockadapterhub.h"
#include "dialogs/aboutdialog.h"
#include "models/adapterdata.h"
#include "models/settingsmodel.h"
#include "util/updatenotify.h"
#include "util/versiondownloader.h"

#include <QApplication>
#include <QFile>
#include <QJsonObject>
#include <QPushButton>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>

namespace {

/*! \brief AdapterManager double that is always ready and records inspected license paths. */
class FakeLicenseManager : public AdapterManager
{
public:
    FakeLicenseManager(const QString& id, QObject* parent) : AdapterManager(id, QString(), nullptr, parent)
    {
    }

    bool isAdapterReady() const override
    {
        return true;
    }

    void inspectLicense(const QString& path) override
    {
        inspectedPaths << path;
    }

    QStringList inspectedPaths;
};

/*! \brief Registers an adapter whose describe result reports a license location in \a dir. */
void addLicensedAdapter(SettingsModel* pSettingsModel, const QString& id, const QTemporaryDir& dir)
{
    QJsonObject license;
    license["state"] = "notFound";
    license["path"] = dir.filePath(id + ".lic");

    QJsonObject describe;
    describe["license"] = license;
    pSettingsModel->updateAdapterFromDescribe(id, describe);
}

/*! \brief Closes the active modal dialog, if any, so a test cannot block on a message box.
 *  \return True when a modal dialog was open.
 */
bool closeActiveModal()
{
    QWidget* pModal = QApplication::activeModalWidget();
    if (pModal == nullptr)
    {
        return false;
    }
    pModal->close();
    return true;
}

} // namespace

void TestAboutDialog::requiresOverwriteConfirmationTrueForValid()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Valid;

    QVERIFY(AboutDialog::requiresOverwriteConfirmation(license));
}

void TestAboutDialog::requiresOverwriteConfirmationFalseForInvalid()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Invalid;

    QVERIFY(!AboutDialog::requiresOverwriteConfirmation(license));
}

void TestAboutDialog::requiresOverwriteConfirmationFalseForNotFound()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::NotFound;

    QVERIFY(!AboutDialog::requiresOverwriteConfirmation(license));
}

void TestAboutDialog::requiresOverwriteConfirmationFalseForUnknown()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Unknown;

    QVERIFY(!AboutDialog::requiresOverwriteConfirmation(license));
}

void TestAboutDialog::licensePreviewTextShowsAllFields()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Valid;
    license.customer = "Jane Doe";
    license.company = "ACME Corp";
    license.email = "customer@example.com";
    license.licenseId = "LIC-2026-001";
    license.expires = "2027-01-01";

    const QString text = AboutDialog::licensePreviewText(license, false);

    QVERIFY(text.contains("Jane Doe"));
    QVERIFY(text.contains("ACME Corp"));
    QVERIFY(text.contains("customer@example.com"));
    QVERIFY(text.contains("LIC-2026-001"));
    QVERIFY(text.contains("2027-01-01"));
    QVERIFY(text.contains("issued to you or your organisation"));
}

void TestAboutDialog::licensePreviewTextEscapesHtml()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Valid;
    license.customer = "<b>Evil</b> & Co";
    license.company = "<s>Shady</s>";
    license.email = "<x@y.z>";
    license.licenseId = "<i>1</i>";
    license.expires = "<u>never</u>";

    const QString text = AboutDialog::licensePreviewText(license, false);

    QVERIFY(!text.contains("<b>Evil</b>"));
    QVERIFY(!text.contains("<s>Shady</s>"));
    QVERIFY(text.contains("&lt;s&gt;Shady&lt;/s&gt;"));
    QVERIFY(!text.contains("<i>1</i>"));
    QVERIFY(!text.contains("<u>never</u>"));
    QVERIFY(text.contains("&lt;b&gt;Evil&lt;/b&gt; &amp; Co"));
}

void TestAboutDialog::licensePreviewTextOmitsOptionalFields()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Valid;
    license.customer = "ACME Corp";
    license.licenseId = "LIC-2026-001";

    const QString text = AboutDialog::licensePreviewText(license, false);

    QVERIFY(text.contains("ACME Corp"));
    QVERIFY(text.contains("LIC-2026-001"));
    QVERIFY(!text.contains("Company:"));
    QVERIFY(!text.contains("Email"));
    QVERIFY(!text.contains("Expires"));
}

void TestAboutDialog::licensePreviewTextMentionsReplacedLicense()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Valid;
    license.customer = "ACME Corp";
    license.licenseId = "LIC-2026-001";

    const QString withReplace = AboutDialog::licensePreviewText(license, true);
    const QString withoutReplace = AboutDialog::licensePreviewText(license, false);

    QVERIFY(withReplace.contains("replace"));
    QVERIFY(!withoutReplace.contains("replace"));
}

void TestAboutDialog::licenseRejectionTextInvalidShowsReason()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Invalid;
    license.reason = "license expired";

    const QString text = AboutDialog::licenseRejectionText(license);

    QVERIFY(text.contains("license expired"));
}

void TestAboutDialog::licenseRejectionTextNotFound()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::NotFound;

    const QString text = AboutDialog::licenseRejectionText(license);

    QVERIFY(!text.isEmpty());
    QVERIFY(text.contains("not found", Qt::CaseInsensitive));
}

void TestAboutDialog::licenseRejectionTextEscapesHtml()
{
    AdapterLicenseInfo license;
    license.state = AdapterLicenseInfo::State::Invalid;
    license.reason = "<b>bad</b>";

    const QString text = AboutDialog::licenseRejectionText(license);

    QVERIFY(!text.contains("<b>bad</b>"));
    QVERIFY(text.contains("&lt;b&gt;bad&lt;/b&gt;"));
}

void TestAboutDialog::licenseRejectionTextUnknownAndEmptyReason()
{
    AdapterLicenseInfo unknown;
    QVERIFY(AboutDialog::licenseRejectionText(unknown).contains("unrecognised"));

    AdapterLicenseInfo invalid;
    invalid.state = AdapterLicenseInfo::State::Invalid;
    QVERIFY(!AboutDialog::licenseRejectionText(invalid).endsWith(": "));
    QVERIFY(!AboutDialog::licenseRejectionText(invalid).endsWith(":"));
}

void TestAboutDialog::adapterBlockHtmlOmitsEmptyLicenseLine()
{
    AdapterLicenseInfo unknown;
    const QString text = AboutDialog::adapterBlockHtml("<b>dummy</b>", unknown);

    QVERIFY(text.contains("<b>dummy</b></p>"));
    QVERIFY(!text.contains("<br/>"));
}

void TestAboutDialog::adapterBlockHtmlAddsLicenseLine()
{
    AdapterLicenseInfo notFound;
    notFound.state = AdapterLicenseInfo::State::NotFound;
    notFound.path = "C:/licenses/adapter.lic";
    const QString text = AboutDialog::adapterBlockHtml("<b>modbus</b>", notFound);

    QVERIFY(text.contains("<b>modbus</b><br/>"));
    QVERIFY(text.contains("C:/licenses/adapter.lic"));
}

void TestAboutDialog::installLicenseFileCopiesToFreshDestination()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString sourcePath = tempDir.filePath("source.lic");
    QFile sourceFile(sourcePath);
    QVERIFY(sourceFile.open(QIODevice::WriteOnly));
    sourceFile.write("license-content");
    sourceFile.close();

    const QString destPath = tempDir.filePath("dest.lic");

    const QString error = AboutDialog::installLicenseFile(sourcePath, destPath);

    QVERIFY(error.isEmpty());
    QVERIFY(QFile::exists(destPath));
}

void TestAboutDialog::installLicenseFileCreatesMissingDirectories()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString sourcePath = tempDir.filePath("source.lic");
    QFile sourceFile(sourcePath);
    QVERIFY(sourceFile.open(QIODevice::WriteOnly));
    sourceFile.write("license-content");
    sourceFile.close();

    const QString destPath = tempDir.filePath("nested/licenses/dest.lic");

    const QString error = AboutDialog::installLicenseFile(sourcePath, destPath);

    QVERIFY(error.isEmpty());
    QVERIFY(QFile::exists(destPath));
}

void TestAboutDialog::installLicenseFileOverwritesExistingDestination()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString sourcePath = tempDir.filePath("source.lic");
    QFile sourceFile(sourcePath);
    QVERIFY(sourceFile.open(QIODevice::WriteOnly));
    sourceFile.write("new-content");
    sourceFile.close();

    const QString destPath = tempDir.filePath("dest.lic");
    QFile destFile(destPath);
    QVERIFY(destFile.open(QIODevice::WriteOnly));
    destFile.write("old-content");
    destFile.close();

    const QString error = AboutDialog::installLicenseFile(sourcePath, destPath);

    QVERIFY(error.isEmpty());
    QFile writtenFile(destPath);
    QVERIFY(writtenFile.open(QIODevice::ReadOnly));
    QCOMPARE(writtenFile.readAll(), QByteArray("new-content"));
}

void TestAboutDialog::installLicenseFileFailsWhenSourceMissing()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString sourcePath = tempDir.filePath("does-not-exist.lic");
    const QString destPath = tempDir.filePath("dest.lic");

    const QString error = AboutDialog::installLicenseFile(sourcePath, destPath);

    QVERIFY(!error.isEmpty());
    QVERIFY(!QFile::exists(destPath));
}

void TestAboutDialog::installLicenseFileHandlesSourceEqualsDestination()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    const QString path = tempDir.filePath("license.lic");
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("existing-content");
    file.close();

    const QString error = AboutDialog::installLicenseFile(path, path);

    QVERIFY(error.isEmpty());
    QFile writtenFile(path);
    QVERIFY(writtenFile.open(QIODevice::ReadOnly));
    QCOMPARE(writtenFile.readAll(), QByteArray("existing-content"));
}

void TestAboutDialog::inspectionIsSentToSelectedAdapter()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    SettingsModel settingsModel;
    addLicensedAdapter(&settingsModel, "modbus", tempDir);
    addLicensedAdapter(&settingsModel, "sim", tempDir);

    MockAdapterHub hub;
    auto* pModbus = new FakeLicenseManager("modbus", &hub);
    auto* pSim = new FakeLicenseManager("sim", &hub);
    hub.addManager("modbus", pModbus);
    hub.addManager("sim", pSim);

    VersionDownloader versionDownloader;
    UpdateNotify updateNotify(&versionDownloader, "1.0.0");
    AboutDialog dialog(&updateNotify, &settingsModel, &hub);

    const QString sourcePath = tempDir.filePath("new.lic");
    dialog.startLicenseInspection("sim", sourcePath);

    QCOMPARE(pSim->inspectedPaths, QStringList{ sourcePath });
    QVERIFY(pModbus->inspectedPaths.isEmpty());
    QCOMPARE(dialog._pInspectManager, pSim);
}

void TestAboutDialog::inspectionIgnoresRepliesFromOtherAdapter()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    SettingsModel settingsModel;
    addLicensedAdapter(&settingsModel, "modbus", tempDir);
    addLicensedAdapter(&settingsModel, "sim", tempDir);

    MockAdapterHub hub;
    auto* pModbus = new FakeLicenseManager("modbus", &hub);
    auto* pSim = new FakeLicenseManager("sim", &hub);
    hub.addManager("modbus", pModbus);
    hub.addManager("sim", pSim);

    VersionDownloader versionDownloader;
    UpdateNotify updateNotify(&versionDownloader, "1.0.0");
    AboutDialog dialog(&updateNotify, &settingsModel, &hub);
    auto* pLoadButton = dialog.findChild<QPushButton*>("btnLoadLicense");
    QVERIFY(pLoadButton != nullptr);

    /* Inspection of modbus times out, then the user inspects a license for sim. */
    dialog.startLicenseInspection("modbus", tempDir.filePath("first.lic"));
    dialog.finishLicenseInspection();
    QVERIFY(dialog._pInspectManager == nullptr);
    dialog.startLicenseInspection("sim", tempDir.filePath("second.lic"));

    /* The late modbus replies must not be taken as the verdict on the sim license. */
    bool bModalShown = false;
    QTimer::singleShot(0, &dialog, [&bModalShown]() { bModalShown = closeActiveModal(); });
    emit pModbus->inspectLicenseResult(QJsonObject{ { "state", "invalid" }, { "reason", "expired" } });
    emit pModbus->inspectLicenseFailed("Request cancelled");
    QCoreApplication::processEvents();

    QVERIFY(!bModalShown);
    QVERIFY(dialog._inspecting);
    QVERIFY(!pLoadButton->isEnabled());
}

void TestAboutDialog::inspectionAcceptsReplyFromSelectedAdapter()
{
    QTemporaryDir tempDir;
    QVERIFY(tempDir.isValid());

    SettingsModel settingsModel;
    addLicensedAdapter(&settingsModel, "sim", tempDir);

    MockAdapterHub hub;
    auto* pSim = new FakeLicenseManager("sim", &hub);
    hub.addManager("sim", pSim);

    VersionDownloader versionDownloader;
    UpdateNotify updateNotify(&versionDownloader, "1.0.0");
    AboutDialog dialog(&updateNotify, &settingsModel, &hub);
    auto* pLoadButton = dialog.findChild<QPushButton*>("btnLoadLicense");
    QVERIFY(pLoadButton != nullptr);

    dialog.startLicenseInspection("sim", tempDir.filePath("new.lic"));

    bool bModalShown = false;
    QTimer::singleShot(0, &dialog, [&bModalShown]() { bModalShown = closeActiveModal(); });
    emit pSim->inspectLicenseResult(QJsonObject{ { "state", "invalid" }, { "reason", "expired" } });

    QVERIFY(bModalShown);
    QVERIFY(!dialog._inspecting);
    QVERIFY(dialog._pInspectManager == nullptr);
    QVERIFY(pLoadButton->isEnabled());
}

QTEST_MAIN(TestAboutDialog)
