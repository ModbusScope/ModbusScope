#include "tst_datafileexporter.h"

#include "importexport/datafileexporter.h"
#include "importexport/datafileparser.h"
#include "models/communicationstatsmodel.h"
#include "models/dataparsermodel.h"
#include "models/graphdatamodel.h"
#include "models/notemodel.h"
#include "models/settingsmodel.h"
#include "util/util.h"

#include <QFile>
#include <QLocale>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QTest>
#include <QTextStream>

using DataQuality::Flag;
using DataQuality::Quality;
using DataQuality::State;

namespace {

const QList<double> cTimestamps{ 0, 1000, 2000 };
const QList<double> cValuesTemp{ 21.5, 21.25, 0 };
const QList<double> cValuesPress{ 1.5, 0, 3 };
const QList<Quality> cQualitiesTemp{ Quality{ State::Good, Flag::NoFlags },
                                     Quality{ State::Degraded, Flag::OldData | Flag::Substituted },
                                     Quality{ State::Invalid, Flag::NoFlags } };
const QList<Quality> cQualitiesPress{ Quality{ State::Degraded, Flag::Overflow },
                                      Quality{ State::NoValue, Flag::NoFlags }, Quality{ State::Good, Flag::NoFlags } };

//! Fills \a graphDataModel with two signals that carry mixed data quality
void fillGraphDataModel(GraphDataModel& graphDataModel)
{
    graphDataModel.add(QStringList() << "Temp" << "Press");
    graphDataModel.mutableDataSeries(GraphIdx(0))->setSamples(cTimestamps, cValuesTemp, cQualitiesTemp);
    graphDataModel.mutableDataSeries(GraphIdx(1))->setSamples(cTimestamps, cValuesPress, cQualitiesPress);
}

//! Exports \a graphDataModel to \a path and returns the lines of the written file
QStringList exportToLines(const QString& path, GraphDataModel& graphDataModel)
{
    SettingsModel settingsModel;
    CommunicationStatsModel communicationStatsModel;
    NoteModel noteModel;
    DataFileExporter exporter(&settingsModel, &graphDataModel, &communicationStatsModel, &noteModel);

    exporter.exportDataFile(path);

    QStringList lines;
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QTextStream stream(&file);
        while (!stream.atEnd())
        {
            lines.append(stream.readLine());
        }
    }
    return lines;
}

//! Content of a log file that must survive
const QByteArray cPreviousLog("previous log\n");

//! Replaces the content of the file at \a path with \a content
bool writeFile(const QString& path, const QByteArray& content)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

//! Returns the content of the file at \a path
QByteArray readFile(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
    {
        return QByteArray();
    }
    return file.readAll();
}

} // namespace

void TestDataFileExporter::exportContainsQualityColumns()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    GraphDataModel graphDataModel;
    fillGraphDataModel(graphDataModel);

    const QStringList lines = exportToLines(dir.filePath("data.csv"), graphDataModel);
    const QString sep = Util::separatorCharacter();

    QVERIFY(lines.contains(QString("//Quality") + sep + "1"));

    const qsizetype labelIdx =
      lines.indexOf(QStringList{ "Time (ms)", "Temp", "Temp (quality)", "Press", "Press (quality)" }.join(sep));
    QVERIFY(labelIdx >= 0);
    QCOMPARE(lines.size(), labelIdx + 1 + cTimestamps.size());

    /* Degraded (1) with Substituted (16) and OldData (128) */
    QCOMPARE(lines[labelIdx + 2].split(sep)[2], QString("145"));
}

void TestDataFileExporter::exportRoundTripKeepsQuality()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("data.csv");

    GraphDataModel graphDataModel;
    fillGraphDataModel(graphDataModel);

    const QStringList lines = exportToLines(path, graphDataModel);
    const qsizetype labelIdx = lines.indexOf(QRegularExpression("^Time \\(ms\\).*"));
    QVERIFY(labelIdx >= 0);

    DataParserModel dataParserModel;
    dataParserModel.setFieldSeparator(Util::separatorCharacter());
    dataParserModel.setGroupSeparator(QChar(' '));
    dataParserModel.setDecimalSeparator(QLocale().decimalPoint());
    dataParserModel.setCommentSequence(QString("//"));
    dataParserModel.setLabelRow(static_cast<quint32>(labelIdx));
    dataParserModel.setDataRow(static_cast<quint32>(labelIdx + 1));
    dataParserModel.setColumn(static_cast<quint32>(0));
    dataParserModel.setTimeInMilliSeconds(true);

    QFile file(path);
    QVERIFY(file.open(QIODevice::ReadOnly | QIODevice::Text));
    QTextStream stream(&file);

    DataFileParser parser(&dataParserModel);
    DataFileParser::FileData fileData;
    QVERIFY(parser.processDataFile(&stream, &fileData));

    QCOMPARE(fileData.dataLabel, QStringList() << "Temp" << "Press");
    QCOMPARE(fileData.timeRow, cTimestamps);
    QCOMPARE(fileData.dataRows, QList<QList<double> >() << cValuesTemp << cValuesPress);
    QVERIFY(fileData.qualityRows == (QList<QList<Quality> >() << cQualitiesTemp << cQualitiesPress));
}

void TestDataFileExporter::rewriteOutsideSessionKeepsLogFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("log.csv");
    QVERIFY(writeFile(path, cPreviousLog));

    SettingsModel settingsModel;
    settingsModel.setWriteDuringLog(true);
    settingsModel.setWriteDuringLogFile(path);
    CommunicationStatsModel communicationStatsModel;
    NoteModel noteModel;
    GraphDataModel graphDataModel;
    DataFileExporter exporter(&settingsModel, &graphDataModel, &communicationStatsModel, &noteModel);

    /* Opening a data file adds its signals before their samples */
    graphDataModel.add(QStringList() << "Temp" << "Press");
    exporter.rewriteDataFile();

    QCOMPARE(readFile(path), cPreviousLog);
}

void TestDataFileExporter::rewriteAfterSessionKeepsLogFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("log.csv");

    SettingsModel settingsModel;
    settingsModel.setWriteDuringLog(true);
    settingsModel.setWriteDuringLogFile(path);
    CommunicationStatsModel communicationStatsModel;
    NoteModel noteModel;
    GraphDataModel graphDataModel;
    fillGraphDataModel(graphDataModel);
    DataFileExporter exporter(&settingsModel, &graphDataModel, &communicationStatsModel, &noteModel);

    exporter.enableExporterDuringLog();
    const qsizetype headerLineCount = readFile(path).count('\n');
    exporter.exportDataLine(0, { 21.5, 1.5 }, { Quality{}, Quality{} });
    exporter.disableExporterDuringLog();

    const QByteArray sessionLog = readFile(path);
    QCOMPARE(sessionLog.count('\n'), headerLineCount + 1);

    graphDataModel.clear();
    graphDataModel.add(QStringList() << "Other");
    exporter.rewriteDataFile();

    QCOMPARE(readFile(path), sessionLog);
}

void TestDataFileExporter::rewriteWithLoggingDisabledKeepsLogFile()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("log.csv");

    SettingsModel settingsModel;
    settingsModel.setWriteDuringLog(true);
    settingsModel.setWriteDuringLogFile(path);
    CommunicationStatsModel communicationStatsModel;
    NoteModel noteModel;
    GraphDataModel graphDataModel;
    fillGraphDataModel(graphDataModel);
    DataFileExporter exporter(&settingsModel, &graphDataModel, &communicationStatsModel, &noteModel);

    /* A write error switches logging to file off in the middle of a session */
    exporter.enableExporterDuringLog();
    settingsModel.setWriteDuringLog(false);
    QVERIFY(writeFile(path, cPreviousLog));

    exporter.rewriteDataFile();
    exporter.disableExporterDuringLog();
    QCOMPARE(readFile(path), cPreviousLog);

    /* Enabling logging again after the session must not make the file writable */
    settingsModel.setWriteDuringLog(true);
    exporter.rewriteDataFile();
    QCOMPARE(readFile(path), cPreviousLog);
}

void TestDataFileExporter::rewriteDuringSessionWritesSamples()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString path = dir.filePath("log.csv");

    SettingsModel settingsModel;
    settingsModel.setWriteDuringLog(true);
    settingsModel.setWriteDuringLogFile(path);
    CommunicationStatsModel communicationStatsModel;
    NoteModel noteModel;
    GraphDataModel graphDataModel;
    fillGraphDataModel(graphDataModel);
    DataFileExporter exporter(&settingsModel, &graphDataModel, &communicationStatsModel, &noteModel);

    exporter.enableExporterDuringLog();
    const qsizetype headerLineCount = readFile(path).count('\n');
    exporter.rewriteDataFile();

    QCOMPARE(readFile(path).count('\n'), headerLineCount + cTimestamps.size());
}

QTEST_GUILESS_MAIN(TestDataFileExporter)
