#ifndef DATAFILEEXPORTER_H
#define DATAFILEEXPORTER_H

#include "util/result.h"

#include <QObject>
#include <QStringList>

/* Forward declaration */
class SettingsModel;
class GraphDataModel;
class CommunicationStatsModel;
class NoteModel;

class DataFileExporter : public QObject
{
    Q_OBJECT
public:
    explicit DataFileExporter(SettingsModel* pSettingsModel,
                              GraphDataModel* pGraphDataModel,
                              CommunicationStatsModel* pCommunicationStatsModel,
                              NoteModel* pNoteModel,
                              QObject* parent = nullptr);
    ~DataFileExporter();

    void enableExporterDuringLog();
    void disableExporterDuringLog();

    void exportDataFile(QString dataFile);
    bool updateNoteLines(QString dataFile);

signals:

public slots:
    void exportDataLine(double timeData, QList<double> dataValues, QList<DataQuality::Quality> qualities);
    void rewriteDataFile(void);

private:
    typedef enum
    {
        E_LABEL = 0u,
        E_PROPERTY,
        E_COLOR,
        E_EXPRESSION,
        E_VALUE_AXIS,

    } registerProperty;

    bool isLogFileInUse() const;
    void flushExportBuffer();
    void exportDataHeader();
    QStringList constructDataHeader(bool bDuringLog);
    void createNoteRows(QStringList& noteRows);
    QString createPropertyRow(registerProperty prop);
    QString formatData(double timeData, QList<double> dataValues, QList<DataQuality::Quality> qualities);
    bool writeToFile(QString filePath, QStringList logData);
    void clearFile(QString filePath);

    SettingsModel* _pSettingsModel;
    GraphDataModel* _pGraphDataModel;
    CommunicationStatsModel* _pCommunicationStatsModel;
    NoteModel* _pNoteModel;

    QStringList _dataExportBuffer;
    quint64 lastLogTime;
    bool _bSessionActive = false;

    static const quint64 _cLogBufferTimeout = 1000; /* in milliseconds */
    static const quint32 _cLogChunkLineCount = 1000;
};

#endif // DATAFILEEXPORTER_H
