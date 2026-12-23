#ifndef TST_DATAFILEEXPORTER_H
#define TST_DATAFILEEXPORTER_H

#include <QObject>

class TestDataFileExporter : public QObject
{
    Q_OBJECT

private slots:
    void exportContainsQualityColumns();
    void exportRoundTripKeepsQuality();
    void rewriteOutsideSessionKeepsLogFile();
    void rewriteAfterSessionKeepsLogFile();
    void rewriteWithLoggingDisabledKeepsLogFile();
    void rewriteDuringSessionWritesSamples();
};

#endif // TST_DATAFILEEXPORTER_H
