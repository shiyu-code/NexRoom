#include "RecordingManager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QUuid>
#include <QDebug>
#include <QApplication>

RecordingManager::RecordingManager(QObject *parent)
    : QObject(parent)
    , m_ffmpegProcess(nullptr)
    , m_ffmpegAvailable(false)
    , m_recordingState(RecordingState::Stopped)
    , m_totalPausedDuration(0)
{
    // Setup default recording settings
    setupRecordingSettings();

    // Initialize progress timer
    m_progressTimer = new QTimer(this);
    connect(m_progressTimer, &QTimer::timeout, this, &RecordingManager::onProgressTimer);

    // Check FFmpeg availability
    m_ffmpegAvailable = checkFFmpegAvailability();

    // Setup history file path
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_historyFilePath = QDir(dataDir).filePath("recording_history.json");

    // Load recording history
    loadRecordingHistory();
}

RecordingManager::~RecordingManager()
{
    if (isRecording()) {
        stopRecording();
    }
}

bool RecordingManager::startRecording(const QString &meetingId)
{
    if (m_recordingState != RecordingState::Stopped || !m_ffmpegAvailable) {
        return false;
    }

    // Generate recording info
    m_currentRecording.recordingId = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_currentRecording.fileName = generateRecordingFileName(meetingId);
    m_currentRecording.filePath = QDir(m_settings.outputDirectory).filePath(m_currentRecording.fileName);
    m_currentRecording.startTime = QDateTime::currentDateTime();
    m_currentRecording.state = RecordingState::Starting;

    // Ensure output directory exists
    QDir outputDir(m_settings.outputDirectory);
    if (!outputDir.exists()) {
        outputDir.mkpath(".");
    }

    // Create FFmpeg process
    if (m_ffmpegProcess) {
        m_ffmpegProcess->deleteLater();
    }

    m_ffmpegProcess = new QProcess(this);
    connect(m_ffmpegProcess, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &RecordingManager::onFFmpegFinished);
    connect(m_ffmpegProcess, &QProcess::errorOccurred, this, &RecordingManager::onFFmpegError);

    // Build FFmpeg command
    QString command = buildFFmpegCommand();
    QStringList arguments = command.split(' ', Qt::SkipEmptyParts);
    QString program = arguments.takeFirst();

    qDebug() << "Starting FFmpeg recording:" << program << arguments;

    // Start FFmpeg process
    m_ffmpegProcess->start(program, arguments);

    if (!m_ffmpegProcess->waitForStarted(5000)) {
        m_recordingState = RecordingState::Error;
        emit recordingStateChanged(m_recordingState);
        emit recordingError(tr("Failed to start FFmpeg process"));
        return false;
    }

    // Update state
    m_recordingState = RecordingState::Recording;
    m_recordingStartTime = QDateTime::currentDateTime();
    m_totalPausedDuration = 0;

    // Start progress monitoring
    m_progressTimer->start(1000); // Update every second

    emit recordingStateChanged(m_recordingState);
    emit recordingStarted(m_currentRecording.recordingId, m_currentRecording.filePath);

    return true;
}

bool RecordingManager::stopRecording()
{
    if (m_recordingState != RecordingState::Recording && 
        m_recordingState != RecordingState::Paused) {
        return false;
    }

    m_recordingState = RecordingState::Stopping;
    emit recordingStateChanged(m_recordingState);

    // Stop progress monitoring
    m_progressTimer->stop();

    // Terminate FFmpeg process gracefully
    if (m_ffmpegProcess && m_ffmpegProcess->state() == QProcess::Running) {
        m_ffmpegProcess->terminate();
        
        if (!m_ffmpegProcess->waitForFinished(5000)) {
            m_ffmpegProcess->kill();
            m_ffmpegProcess->waitForFinished(2000);
        }
    }

    // Update recording info
    m_currentRecording.endTime = QDateTime::currentDateTime();
    m_currentRecording.duration = m_recordingStartTime.msecsTo(m_currentRecording.endTime) - m_totalPausedDuration;
    m_currentRecording.state = RecordingState::Stopped;

    // Get file size
    QFileInfo fileInfo(m_currentRecording.filePath);
    if (fileInfo.exists()) {
        m_currentRecording.fileSize = fileInfo.size();
    }

    // Save to history
    m_recordingHistory.append(m_currentRecording);
    saveRecordingInfo(m_currentRecording);

    m_recordingState = RecordingState::Stopped;
    emit recordingStateChanged(m_recordingState);
    emit recordingStopped(m_currentRecording.recordingId, m_currentRecording.duration);

    return true;
}

bool RecordingManager::pauseRecording()
{
    if (m_recordingState != RecordingState::Recording) {
        return false;
    }

    // Send pause signal to FFmpeg (SIGSTOP on Unix, suspend on Windows)
    if (m_ffmpegProcess && m_ffmpegProcess->state() == QProcess::Running) {
        // Note: Pausing FFmpeg is platform-specific and complex
        // For simplicity, we'll just track the pause state
        m_pauseStartTime = QDateTime::currentDateTime();
        m_recordingState = RecordingState::Paused;
        
        emit recordingStateChanged(m_recordingState);
        emit recordingPaused(m_currentRecording.recordingId);
        
        return true;
    }

    return false;
}

bool RecordingManager::resumeRecording()
{
    if (m_recordingState != RecordingState::Paused) {
        return false;
    }

    // Resume FFmpeg process
    if (m_ffmpegProcess && m_ffmpegProcess->state() == QProcess::Running) {
        // Add paused duration to total
        m_totalPausedDuration += m_pauseStartTime.msecsTo(QDateTime::currentDateTime());
        
        m_recordingState = RecordingState::Recording;
        
        emit recordingStateChanged(m_recordingState);
        emit recordingResumed(m_currentRecording.recordingId);
        
        return true;
    }

    return false;
}

bool RecordingManager::isRecording() const
{
    return m_recordingState == RecordingState::Recording || 
           m_recordingState == RecordingState::Paused;
}

RecordingState RecordingManager::getRecordingState() const
{
    return m_recordingState;
}

void RecordingManager::setRecordingSettings(const RecordingSettings &settings)
{
    m_settings = settings;
}

RecordingSettings RecordingManager::getRecordingSettings() const
{
    return m_settings;
}

RecordingInfo RecordingManager::getCurrentRecordingInfo() const
{
    return m_currentRecording;
}

QList<RecordingInfo> RecordingManager::getRecordingHistory() const
{
    return m_recordingHistory;
}

QString RecordingManager::getRecordingDirectory() const
{
    return m_settings.outputDirectory;
}

bool RecordingManager::deleteRecording(const QString &recordingId)
{
    // Find recording in history
    for (int i = 0; i < m_recordingHistory.size(); ++i) {
        if (m_recordingHistory[i].recordingId == recordingId) {
            QString filePath = m_recordingHistory[i].filePath;
            
            // Delete file
            QFile file(filePath);
            if (file.exists() && file.remove()) {
                // Remove from history
                m_recordingHistory.removeAt(i);
                
                // Save updated history
                QJsonArray historyArray;
                for (const RecordingInfo &info : m_recordingHistory) {
                    QJsonObject obj;
                    obj["recordingId"] = info.recordingId;
                    obj["filePath"] = info.filePath;
                    obj["fileName"] = info.fileName;
                    obj["startTime"] = info.startTime.toString(Qt::ISODate);
                    obj["endTime"] = info.endTime.toString(Qt::ISODate);
                    obj["duration"] = info.duration;
                    obj["fileSize"] = info.fileSize;
                    historyArray.append(obj);
                }
                
                QJsonDocument doc(historyArray);
                QFile historyFile(m_historyFilePath);
                if (historyFile.open(QIODevice::WriteOnly)) {
                    historyFile.write(doc.toJson());
                }
                
                return true;
            }
        }
    }
    
    return false;
}

QString RecordingManager::getRecordingFilePath(const QString &recordingId) const
{
    for (const RecordingInfo &info : m_recordingHistory) {
        if (info.recordingId == recordingId) {
            return info.filePath;
        }
    }
    return QString();
}

qint64 RecordingManager::getRecordingFileSize(const QString &recordingId) const
{
    QString filePath = getRecordingFilePath(recordingId);
    if (!filePath.isEmpty()) {
        QFileInfo fileInfo(filePath);
        if (fileInfo.exists()) {
            return fileInfo.size();
        }
    }
    return 0;
}

bool RecordingManager::isFFmpegAvailable() const
{
    return m_ffmpegAvailable;
}

QString RecordingManager::getFFmpegVersion() const
{
    if (!m_ffmpegAvailable) {
        return QString();
    }

    QProcess process;
    process.start(m_ffmpegPath, QStringList() << "-version");
    process.waitForFinished(3000);

    QString output = process.readAllStandardOutput();
    QStringList lines = output.split('\n');
    if (!lines.isEmpty()) {
        return lines.first();
    }

    return QString();
}

void RecordingManager::setOutputDirectory(const QString &directory)
{
    m_settings.outputDirectory = directory;
    
    // Create directory if it doesn't exist
    QDir dir(directory);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
}

void RecordingManager::setVideoQuality(const QString &quality)
{
    if (quality == "low") {
        m_settings.videoResolution = QSize(640, 480);
        m_settings.videoFrameRate = 15;
        m_settings.videoBitrate = 500;
    } else if (quality == "medium") {
        m_settings.videoResolution = QSize(1280, 720);
        m_settings.videoFrameRate = 24;
        m_settings.videoBitrate = 1500;
    } else if (quality == "high") {
        m_settings.videoResolution = QSize(1920, 1080);
        m_settings.videoFrameRate = 30;
        m_settings.videoBitrate = 3000;
    } else if (quality == "ultra") {
        m_settings.videoResolution = QSize(3840, 2160);
        m_settings.videoFrameRate = 30;
        m_settings.videoBitrate = 8000;
    }
}

void RecordingManager::setAudioQuality(const QString &quality)
{
    if (quality == "low") {
        m_settings.audioBitrate = 64;
        m_settings.audioSampleRate = 22050;
    } else if (quality == "medium") {
        m_settings.audioBitrate = 128;
        m_settings.audioSampleRate = 44100;
    } else if (quality == "high") {
        m_settings.audioBitrate = 256;
        m_settings.audioSampleRate = 48000;
    }
}

void RecordingManager::onFFmpegFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    qDebug() << "FFmpeg finished with exit code:" << exitCode << "status:" << exitStatus;

    m_progressTimer->stop();

    if (exitStatus == QProcess::CrashExit || exitCode != 0) {
        m_recordingState = RecordingState::Error;
        emit recordingStateChanged(m_recordingState);
        emit recordingError(tr("FFmpeg process crashed or failed"));
    } else if (m_recordingState == RecordingState::Stopping) {
        // Normal stop
        m_recordingState = RecordingState::Stopped;
        emit recordingStateChanged(m_recordingState);
    }
}

void RecordingManager::onFFmpegError(QProcess::ProcessError error)
{
    QString errorString;
    switch (error) {
    case QProcess::FailedToStart:
        errorString = tr("Failed to start FFmpeg");
        break;
    case QProcess::Crashed:
        errorString = tr("FFmpeg crashed");
        break;
    case QProcess::Timedout:
        errorString = tr("FFmpeg timed out");
        break;
    case QProcess::WriteError:
        errorString = tr("FFmpeg write error");
        break;
    case QProcess::ReadError:
        errorString = tr("FFmpeg read error");
        break;
    default:
        errorString = tr("Unknown FFmpeg error");
        break;
    }

    qDebug() << "FFmpeg error:" << errorString;

    m_recordingState = RecordingState::Error;
    emit recordingStateChanged(m_recordingState);
    emit recordingError(errorString);
}

void RecordingManager::onProgressTimer()
{
    updateRecordingProgress();
}

void RecordingManager::setupRecordingSettings()
{
    // Default output directory
    QString documentsPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    m_settings.outputDirectory = QDir(documentsPath).filePath("NexRoom Recordings");

    // Default video settings
    m_settings.videoCodec = "libx264";
    m_settings.videoResolution = QSize(1920, 1080);
    m_settings.videoFrameRate = 30;
    m_settings.videoBitrate = 3000;

    // Default audio settings
    m_settings.audioCodec = "aac";
    m_settings.audioBitrate = 128;
    m_settings.audioSampleRate = 44100;

    // Default container
    m_settings.containerFormat = "mp4";

    // Default recording options
    m_settings.recordAudio = true;
    m_settings.recordVideo = true;
    m_settings.recordScreenShare = true;
}

QString RecordingManager::generateRecordingFileName(const QString &meetingId) const
{
    QDateTime now = QDateTime::currentDateTime();
    QString timestamp = now.toString("yyyyMMdd_hhmmss");
    
    QString fileName = QString("NexRoom_%1_%2.%3")
                      .arg(meetingId.left(8))
                      .arg(timestamp)
                      .arg(m_settings.containerFormat);
    
    return fileName;
}

QString RecordingManager::buildFFmpegCommand() const
{
    QStringList args;
    
    // Input sources (this is a simplified example)
    // In a real implementation, you would capture from actual video/audio sources
    args << m_ffmpegPath;
    
    // Video input (screen capture on Windows)
    if (m_settings.recordVideo) {
        args << "-f" << "gdigrab";
        args << "-i" << "desktop";
    }
    
    // Audio input
    if (m_settings.recordAudio) {
        args << "-f" << "dshow";
        args << "-i" << "audio=virtual-audio-capturer";
    }
    
    // Video codec and settings
    if (m_settings.recordVideo) {
        args << "-c:v" << m_settings.videoCodec;
        args << "-b:v" << QString("%1k").arg(m_settings.videoBitrate);
        args << "-r" << QString::number(m_settings.videoFrameRate);
        args << "-s" << QString("%1x%2").arg(m_settings.videoResolution.width())
                                       .arg(m_settings.videoResolution.height());
    }
    
    // Audio codec and settings
    if (m_settings.recordAudio) {
        args << "-c:a" << m_settings.audioCodec;
        args << "-b:a" << QString("%1k").arg(m_settings.audioBitrate);
        args << "-ar" << QString::number(m_settings.audioSampleRate);
    }
    
    // Output file
    args << "-y"; // Overwrite output file
    args << m_currentRecording.filePath;
    
    return args.join(" ");
}

void RecordingManager::updateRecordingProgress()
{
    if (m_recordingState != RecordingState::Recording) {
        return;
    }

    // Calculate current duration
    qint64 currentTime = QDateTime::currentMSecsSinceEpoch();
    qint64 startTime = m_recordingStartTime.toMSecsSinceEpoch();
    qint64 duration = currentTime - startTime - m_totalPausedDuration;

    // Get current file size
    qint64 fileSize = 0;
    QFileInfo fileInfo(m_currentRecording.filePath);
    if (fileInfo.exists()) {
        fileSize = fileInfo.size();
    }

    emit recordingProgress(duration, fileSize);
}

void RecordingManager::saveRecordingInfo(const RecordingInfo &info)
{
    // Load existing history
    QJsonArray historyArray;
    QFile historyFile(m_historyFilePath);
    if (historyFile.open(QIODevice::ReadOnly)) {
        QJsonDocument doc = QJsonDocument::fromJson(historyFile.readAll());
        historyArray = doc.array();
    }

    // Add new recording
    QJsonObject obj;
    obj["recordingId"] = info.recordingId;
    obj["filePath"] = info.filePath;
    obj["fileName"] = info.fileName;
    obj["startTime"] = info.startTime.toString(Qt::ISODate);
    obj["endTime"] = info.endTime.toString(Qt::ISODate);
    obj["duration"] = info.duration;
    obj["fileSize"] = info.fileSize;
    
    historyArray.append(obj);

    // Save updated history
    QJsonDocument doc(historyArray);
    if (historyFile.open(QIODevice::WriteOnly)) {
        historyFile.write(doc.toJson());
    }
}

void RecordingManager::loadRecordingHistory()
{
    m_recordingHistory.clear();

    QFile historyFile(m_historyFilePath);
    if (!historyFile.open(QIODevice::ReadOnly)) {
        return;
    }

    QJsonDocument doc = QJsonDocument::fromJson(historyFile.readAll());
    QJsonArray historyArray = doc.array();

    for (const QJsonValue &value : historyArray) {
        QJsonObject obj = value.toObject();
        
        RecordingInfo info;
        info.recordingId = obj["recordingId"].toString();
        info.filePath = obj["filePath"].toString();
        info.fileName = obj["fileName"].toString();
        info.startTime = QDateTime::fromString(obj["startTime"].toString(), Qt::ISODate);
        info.endTime = QDateTime::fromString(obj["endTime"].toString(), Qt::ISODate);
        info.duration = obj["duration"].toVariant().toLongLong();
        info.fileSize = obj["fileSize"].toVariant().toLongLong();
        info.state = RecordingState::Stopped;
        
        // Verify file still exists
        if (QFileInfo::exists(info.filePath)) {
            m_recordingHistory.append(info);
        }
    }
}

bool RecordingManager::checkFFmpegAvailability()
{
    // Try to find FFmpeg in common locations
    QStringList possiblePaths;
    
#ifdef Q_OS_WIN
    possiblePaths << "ffmpeg.exe"
                  << "C:/ffmpeg/bin/ffmpeg.exe"
                  << QApplication::applicationDirPath() + "/ffmpeg.exe";
#else
    possiblePaths << "ffmpeg"
                  << "/usr/bin/ffmpeg"
                  << "/usr/local/bin/ffmpeg"
                  << QApplication::applicationDirPath() + "/ffmpeg";
#endif

    for (const QString &path : possiblePaths) {
        QProcess process;
        process.start(path, QStringList() << "-version");
        
        if (process.waitForFinished(3000) && process.exitCode() == 0) {
            m_ffmpegPath = path;
            return true;
        }
    }

    return false;
}