#ifndef RECORDINGMANAGER_H
#define RECORDINGMANAGER_H

#include <QObject>
#include <QSize>
#include <QProcess>
#include <QTimer>
#include <QDateTime>
#include <QDir>

enum class RecordingState {
    Stopped,
    Starting,
    Recording,
    Paused,
    Stopping,
    Error
};

struct RecordingSettings {
    QString outputDirectory;
    QString videoCodec;
    QString audioCodec;
    QSize videoResolution;
    int videoFrameRate;
    int videoBitrate;
    int audioBitrate;
    int audioSampleRate;
    QString containerFormat;
    bool recordAudio;
    bool recordVideo;
    bool recordScreenShare;
};

struct RecordingInfo {
    QString recordingId;
    QString filePath;
    QString fileName;
    QDateTime startTime;
    QDateTime endTime;
    qint64 duration; // in milliseconds
    qint64 fileSize; // in bytes
    RecordingState state;
};

class RecordingManager : public QObject
{
    Q_OBJECT

public:
    explicit RecordingManager(QObject *parent = nullptr);
    ~RecordingManager();

    // Recording control
    bool startRecording(const QString &meetingId);
    bool stopRecording();
    bool pauseRecording();
    bool resumeRecording();
    bool isRecording() const;
    RecordingState getRecordingState() const;

    // Settings
    void setRecordingSettings(const RecordingSettings &settings);
    RecordingSettings getRecordingSettings() const;

    // Recording info
    RecordingInfo getCurrentRecordingInfo() const;
    QList<RecordingInfo> getRecordingHistory() const;
    QString getRecordingDirectory() const;

    // File operations
    bool deleteRecording(const QString &recordingId);
    QString getRecordingFilePath(const QString &recordingId) const;
    qint64 getRecordingFileSize(const QString &recordingId) const;

    // FFmpeg availability
    bool isFFmpegAvailable() const;
    QString getFFmpegVersion() const;

signals:
    void recordingStateChanged(RecordingState state);
    void recordingStarted(const QString &recordingId, const QString &filePath);
    void recordingStopped(const QString &recordingId, qint64 duration);
    void recordingPaused(const QString &recordingId);
    void recordingResumed(const QString &recordingId);
    void recordingProgress(qint64 duration, qint64 fileSize);
    void recordingError(const QString &error);

public slots:
    void setOutputDirectory(const QString &directory);
    void setVideoQuality(const QString &quality); // "low", "medium", "high", "ultra"
    void setAudioQuality(const QString &quality); // "low", "medium", "high"

private slots:
    void onFFmpegFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onFFmpegError(QProcess::ProcessError error);
    void onProgressTimer();

private:
    void setupRecordingSettings();
    QString generateRecordingFileName(const QString &meetingId) const;
    QString buildFFmpegCommand() const;
    void updateRecordingProgress();
    void saveRecordingInfo(const RecordingInfo &info);
    void loadRecordingHistory();
    bool checkFFmpegAvailability();

    // FFmpeg process
    QProcess *m_ffmpegProcess;
    QString m_ffmpegPath;
    bool m_ffmpegAvailable;

    // Recording state
    RecordingState m_recordingState;
    RecordingInfo m_currentRecording;
    RecordingSettings m_settings;

    // Progress monitoring
    QTimer *m_progressTimer;
    QDateTime m_recordingStartTime;
    QDateTime m_pauseStartTime;
    qint64 m_totalPausedDuration;

    // Recording history
    QList<RecordingInfo> m_recordingHistory;
    QString m_historyFilePath;
};

#endif // RECORDINGMANAGER_H