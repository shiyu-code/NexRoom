#include "AudioVideoEngine.h"

#include <QCameraInfo>
#include <QAudioDeviceInfo>
#include <QVideoWidget>
#include <QDebug>
#include <QApplication>
#include <QScreen>
#include <QtMath>

AudioVideoEngine::AudioVideoEngine(QObject *parent)
    : QObject(parent)
    , m_camera(nullptr)
    , m_viewfinder(nullptr)
    , m_localVideoWidget(nullptr)
    , m_audioInput(nullptr)
    , m_audioOutput(nullptr)
    , m_localVideoEnabled(false)
    , m_localAudioEnabled(false)
    , m_localAudioMuted(false)
    , m_screenSharing(false)
    , m_initialized(false)
    , m_audioLevelTimer(nullptr)
    , m_localAudioLevel(0)
    , m_speakerTestSource(nullptr)
    , m_speakerTesting(false)
{
    // Initialize default settings
    m_settings.videoResolution = QSize(1280, 720);
    m_settings.videoFrameRate = 30;
    m_settings.videoBitrate = 2000;
    m_settings.audioSampleRate = 44100;
    m_settings.audioBitrate = 128;
    m_settings.enableHD = true;
    m_settings.enableAudioProcessing = true;
    m_settings.enableVideoProcessing = true;

    // Setup audio level monitoring
    m_audioLevelTimer = new QTimer(this);
    connect(m_audioLevelTimer, &QTimer::timeout, this, &AudioVideoEngine::onAudioLevelTimer);
}

AudioVideoEngine::~AudioVideoEngine()
{
    cleanup();
}

bool AudioVideoEngine::initialize()
{
    if (m_initialized) {
        return true;
    }

    // Get available devices
    m_videoDevices.clear();
    for (const QCameraInfo &cameraInfo : QCameraInfo::availableCameras()) {
        m_videoDevices.append(cameraInfo.deviceName());
    }

    m_audioInputDevices.clear();
    for (const QAudioDeviceInfo &deviceInfo : QAudioDeviceInfo::availableDevices(QAudio::AudioInput)) {
        m_audioInputDevices.append(deviceInfo.deviceName());
    }

    m_audioOutputDevices.clear();
    for (const QAudioDeviceInfo &deviceInfo : QAudioDeviceInfo::availableDevices(QAudio::AudioOutput)) {
        m_audioOutputDevices.append(deviceInfo.deviceName());
    }

    // Set default devices
    if (!m_videoDevices.isEmpty()) {
        m_settings.videoDevice = m_videoDevices.first();
    }
    if (!m_audioInputDevices.isEmpty()) {
        m_settings.audioInputDevice = m_audioInputDevices.first();
    }
    if (!m_audioOutputDevices.isEmpty()) {
        m_settings.audioOutputDevice = m_audioOutputDevices.first();
    }

    setupLocalVideo();

    m_initialized = true;
    return true;
}

void AudioVideoEngine::cleanup()
{
    if (!m_initialized) {
        return;
    }

    stopLocalVideo();
    stopLocalAudio();
    stopScreenShare();
    stopAudioLevelMonitoring();
    stopSpeakerTest();

    // Clean up participants
    for (auto it = m_participants.begin(); it != m_participants.end(); ++it) {
        if (it->videoWidget) {
            it->videoWidget->deleteLater();
        }
    }
    m_participants.clear();

    // Do not delete local video widget here; it is owned by its parent if attached to UI
    m_localVideoWidget = nullptr;

    // Release device objects and reset states to ensure full teardown
    if (m_camera) {
    // Detach viewfinder to avoid dangling pointer into UI-owned widget
    m_camera->setViewfinder(static_cast<QVideoWidget*>(nullptr));
        m_camera->stop();
        m_camera->deleteLater();
        m_camera = nullptr;
    }
    if (m_audioInput) {
        m_audioInput->stop();
        m_audioInput->deleteLater();
        m_audioInput = nullptr;
    }
    if (m_audioOutput) {
        m_audioOutput->stop();
        m_audioOutput->deleteLater();
        m_audioOutput = nullptr;
    }

    m_localVideoEnabled = false;
    m_localAudioEnabled = false;
    m_localAudioMuted = false;
    m_screenSharing = false;
    m_speakerTesting = false;

    m_initialized = false;
}

QStringList AudioVideoEngine::getVideoDevices() const
{
    return m_videoDevices;
}

QStringList AudioVideoEngine::getAudioInputDevices() const
{
    return m_audioInputDevices;
}

QStringList AudioVideoEngine::getAudioOutputDevices() const
{
    return m_audioOutputDevices;
}

void AudioVideoEngine::setVideoDevice(const QString &deviceId)
{
    if (m_settings.videoDevice != deviceId) {
        m_settings.videoDevice = deviceId;
        
        if (m_localVideoEnabled) {
            stopLocalVideo();
            setupLocalVideo();
            startLocalVideo();
        } else {
            setupLocalVideo();
        }
    }
}

void AudioVideoEngine::setAudioInputDevice(const QString &deviceId)
{
    if (m_settings.audioInputDevice != deviceId) {
        m_settings.audioInputDevice = deviceId;
        // Defer actual device object creation until needed by real capture pipeline
    }
}

void AudioVideoEngine::setAudioOutputDevice(const QString &deviceId)
{
    m_settings.audioOutputDevice = deviceId;
    // Output device is created lazily in startSpeakerTest
}

bool AudioVideoEngine::startLocalVideo()
{
    if (!m_camera || m_localVideoEnabled) {
        return false;
    }

    m_camera->start();
    m_localVideoEnabled = true;
    emit localVideoStateChanged(true);
    return true;
}

void AudioVideoEngine::stopLocalVideo()
{
    if (!m_camera || !m_localVideoEnabled) {
        return;
    }

    // Detach viewfinder to avoid dangling pointer when UI deletes the widget
    m_camera->setViewfinder(static_cast<QVideoWidget*>(nullptr));
    m_camera->stop();
    m_localVideoEnabled = false;
    emit localVideoStateChanged(false);
}

bool AudioVideoEngine::startLocalAudio()
{
    if (m_localAudioEnabled) {
        return true;
    }

    // Start audio monitoring/state regardless of hardware init; preview uses simulated levels
    m_localAudioEnabled = true;
    startAudioLevelMonitoring();
    emit localAudioStateChanged(true);
    return true;
}

void AudioVideoEngine::stopLocalAudio()
{
    if (!m_localAudioEnabled) {
        return;
    }

    stopAudioLevelMonitoring();
    if (m_audioInput) {
        m_audioInput->stop();
    }
    m_localAudioEnabled = false;
    emit localAudioStateChanged(false);
}

bool AudioVideoEngine::isLocalVideoEnabled() const
{
    return m_localVideoEnabled;
}

bool AudioVideoEngine::isLocalAudioEnabled() const
{
    return m_localAudioEnabled;
}

bool AudioVideoEngine::isLocalAudioMuted() const
{
    return m_localAudioMuted;
}

void AudioVideoEngine::setAudioVideoSettings(const AudioVideoSettings &settings)
{
    m_settings = settings;
    
    // Apply settings if devices are active
    if (m_localVideoEnabled) {
        stopLocalVideo();
        setupLocalVideo();
        startLocalVideo();
    }
    
    if (m_localAudioEnabled) {
        stopLocalAudio();
        setupLocalAudio();
        startLocalAudio();
    }
}

AudioVideoSettings AudioVideoEngine::getAudioVideoSettings() const
{
    return m_settings;
}

void AudioVideoEngine::addParticipant(const QString &participantId, const QString &participantName)
{
    if (m_participants.contains(participantId)) {
        return;
    }

    ParticipantStream stream;
    stream.participantId = participantId;
    stream.participantName = participantName;
    stream.videoWidget = new QVideoWidget();
    stream.videoWidget->setObjectName(QString("participantVideo_%1").arg(participantId));
    stream.hasVideo = false;
    stream.hasAudio = false;
    stream.isMuted = false;
    stream.isVideoEnabled = false;
    stream.audioLevel = 0;

    m_participants[participantId] = stream;
}

void AudioVideoEngine::removeParticipant(const QString &participantId)
{
    if (!m_participants.contains(participantId)) {
        return;
    }

    ParticipantStream stream = m_participants[participantId];
    if (stream.videoWidget) {
        stream.videoWidget->deleteLater();
    }

    m_participants.remove(participantId);
}

void AudioVideoEngine::updateParticipantVideo(const QString &participantId, bool hasVideo)
{
    if (!m_participants.contains(participantId)) {
        return;
    }

    m_participants[participantId].hasVideo = hasVideo;
    m_participants[participantId].isVideoEnabled = hasVideo;
    emit participantVideoStateChanged(participantId, hasVideo);
}

void AudioVideoEngine::updateParticipantAudio(const QString &participantId, bool hasAudio, bool isMuted)
{
    if (!m_participants.contains(participantId)) {
        return;
    }

    m_participants[participantId].hasAudio = hasAudio;
    m_participants[participantId].isMuted = isMuted;
    emit participantAudioStateChanged(participantId, hasAudio, isMuted);
}

void AudioVideoEngine::updateParticipantAudioLevel(const QString &participantId, int level)
{
    if (!m_participants.contains(participantId)) {
        return;
    }

    m_participants[participantId].audioLevel = level;
    emit participantAudioLevelChanged(participantId, level);
}

QVideoWidget* AudioVideoEngine::getLocalVideoWidget()
{
    // Recreate the video widget if it was deleted externally or not yet created
    if (!m_localVideoWidget) {
        m_localVideoWidget = new QVideoWidget();
        m_localVideoWidget->setObjectName("localVideoWidget");
        if (m_camera) {
            m_camera->setViewfinder(m_localVideoWidget);
        }
    }
    return m_localVideoWidget;
}

QVideoWidget* AudioVideoEngine::getParticipantVideoWidget(const QString &participantId)
{
    if (m_participants.contains(participantId)) {
        return m_participants[participantId].videoWidget;
    }
    return nullptr;
}

QList<ParticipantStream> AudioVideoEngine::getAllParticipantStreams() const
{
    return m_participants.values();
}

bool AudioVideoEngine::startScreenShare()
{
    if (m_screenSharing) {
        return false;
    }

    // Stop local video when screen sharing
    if (m_localVideoEnabled) {
        stopLocalVideo();
    }

    m_screenSharing = true;
    emit screenShareStateChanged(true);
    return true;
}

void AudioVideoEngine::stopScreenShare()
{
    if (!m_screenSharing) {
        return;
    }

    m_screenSharing = false;
    emit screenShareStateChanged(false);
}

bool AudioVideoEngine::isScreenSharing() const
{
    return m_screenSharing;
}

void AudioVideoEngine::startAudioLevelMonitoring()
{
    if (!m_audioLevelTimer->isActive()) {
        m_audioLevelTimer->start(100); // Update every 100ms
    }
}

void AudioVideoEngine::stopAudioLevelMonitoring()
{
    if (m_audioLevelTimer->isActive()) {
        m_audioLevelTimer->stop();
    }
    m_localAudioLevel = 0;
}

int AudioVideoEngine::getLocalAudioLevel() const
{
    return m_localAudioLevel;
}

void AudioVideoEngine::initializeAudioHardware()
{
    // Prepare audio input/output device objects without starting capture
    setupLocalAudio();
}

namespace {
class SineWaveGenerator : public QIODevice {
public:
    SineWaveGenerator(int sampleRate, int frequencyHz, QObject *parent = nullptr)
        : QIODevice(parent), m_sampleRate(sampleRate), m_frequency(frequencyHz), m_phase(0.0) { open(QIODevice::ReadOnly); }

    qint64 readData(char *data, qint64 maxlen) override {
        const int bytesPerSample = 2; // int16
        const int channels = 2; // stereo
        const int samples = (int)(maxlen / (bytesPerSample * channels));
        const double twoPiF = 2.0 * M_PI * m_frequency;
        const double amplitude = 0.3; // 30% of full scale
        for (int i = 0; i < samples; ++i) {
            double value = amplitude * qSin(m_phase);
            m_phase += twoPiF / m_sampleRate;
            if (m_phase > 2.0 * M_PI) m_phase -= 2.0 * M_PI;
            const qint16 sampleVal = static_cast<qint16>(value * 32767);
            // little-endian write to two channels
            const int base = i * bytesPerSample * channels;
            data[base + 0] = static_cast<char>(sampleVal & 0xFF);
            data[base + 1] = static_cast<char>((sampleVal >> 8) & 0xFF);
            data[base + 2] = static_cast<char>(sampleVal & 0xFF);
            data[base + 3] = static_cast<char>((sampleVal >> 8) & 0xFF);
        }
        return samples * bytesPerSample * channels;
    }

    qint64 writeData(const char *, qint64) override { return 0; }
    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 4096 + QIODevice::bytesAvailable(); }

private:
    int m_sampleRate;
    int m_frequency;
    double m_phase;
};
}

bool AudioVideoEngine::startSpeakerTest(int frequencyHz)
{
    if (m_speakerTesting) return true;
    if (!m_audioOutput) {
        QAudioDeviceInfo outputDevice;
        for (const QAudioDeviceInfo &deviceInfo : QAudioDeviceInfo::availableDevices(QAudio::AudioOutput)) {
            if (deviceInfo.deviceName() == m_settings.audioOutputDevice) {
                outputDevice = deviceInfo;
                break;
            }
        }
        if (outputDevice.isNull()) {
            return false;
        }

        QAudioFormat outputFormat;
        outputFormat.setSampleRate(m_settings.audioSampleRate);
        outputFormat.setChannelCount(2);
        outputFormat.setSampleSize(16);
        outputFormat.setCodec("audio/pcm");
        outputFormat.setByteOrder(QAudioFormat::LittleEndian);
        outputFormat.setSampleType(QAudioFormat::SignedInt);

        if (!outputDevice.isFormatSupported(outputFormat)) {
            outputFormat = outputDevice.nearestFormat(outputFormat);
        }

        m_audioOutput = new QAudioOutput(outputDevice, outputFormat, this);
    }
    stopSpeakerTest();
    m_speakerTestSource = new SineWaveGenerator(m_settings.audioSampleRate, frequencyHz, this);
    m_audioOutput->start(m_speakerTestSource);
    m_speakerTesting = true;
    return true;
}

void AudioVideoEngine::stopSpeakerTest()
{
    if (!m_speakerTesting) return;
    if (m_audioOutput) {
        m_audioOutput->stop();
    }
    if (m_speakerTestSource) {
        m_speakerTestSource->deleteLater();
        m_speakerTestSource = nullptr;
    }
    m_speakerTesting = false;
}

bool AudioVideoEngine::isSpeakerTesting() const
{
    return m_speakerTesting;
}

void AudioVideoEngine::toggleLocalVideo()
{
    if (m_localVideoEnabled) {
        stopLocalVideo();
    } else {
        startLocalVideo();
    }
}

void AudioVideoEngine::toggleLocalAudio()
{
    if (m_localAudioEnabled) {
        stopLocalAudio();
    } else {
        startLocalAudio();
    }
}

void AudioVideoEngine::muteLocalAudio(bool mute)
{
    if (m_localAudioMuted != mute) {
        m_localAudioMuted = mute;
        emit localAudioMuteStateChanged(mute);
    }
}

void AudioVideoEngine::setLocalVideoEnabled(bool enabled)
{
    if (enabled) {
        startLocalVideo();
    } else {
        stopLocalVideo();
    }
}

void AudioVideoEngine::setLocalAudioEnabled(bool enabled)
{
    if (enabled) {
        startLocalAudio();
    } else {
        stopLocalAudio();
    }
}

void AudioVideoEngine::onCameraStateChanged(QCamera::State state)
{
    qDebug() << "Camera state changed:" << state;
}

void AudioVideoEngine::onCameraError(QCamera::Error error)
{
    QString errorString;
    switch (error) {
    case QCamera::NoError:
        return;
    case QCamera::CameraError:
        errorString = tr("Camera error");
        break;
    case QCamera::InvalidRequestError:
        errorString = tr("Invalid camera request");
        break;
    case QCamera::ServiceMissingError:
        errorString = tr("Camera service missing");
        break;
    case QCamera::NotSupportedFeatureError:
        errorString = tr("Camera feature not supported");
        break;
    }
    
    emit deviceError(errorString);
}

void AudioVideoEngine::onAudioLevelTimer()
{
    updateAudioLevel();
}

void AudioVideoEngine::setupLocalVideo()
{
    // Clean up existing camera
    if (m_camera) {
        // Ensure the camera no longer holds a pointer to a UI-owned viewfinder
        m_camera->setViewfinder(static_cast<QVideoWidget*>(nullptr));
        m_camera->stop();
        m_camera->deleteLater();
        m_camera = nullptr;
    }

    // Do not delete m_localVideoWidget here: it may be owned by UI via layout.
    // QPointer will auto-null if the widget gets deleted externally.

    // Find camera by device name
    QCameraInfo selectedCamera;
    for (const QCameraInfo &cameraInfo : QCameraInfo::availableCameras()) {
        if (cameraInfo.deviceName() == m_settings.videoDevice) {
            selectedCamera = cameraInfo;
            break;
        }
    }

    if (selectedCamera.isNull() && !QCameraInfo::availableCameras().isEmpty()) {
        selectedCamera = QCameraInfo::defaultCamera();
    }

    if (!selectedCamera.isNull()) {
        m_camera = new QCamera(selectedCamera, this);
        // Delay creating/assigning the viewfinder until getLocalVideoWidget() is called
        connect(m_camera, QOverload<QCamera::State>::of(&QCamera::stateChanged),
                this, &AudioVideoEngine::onCameraStateChanged);
        connect(m_camera, QOverload<QCamera::Error>::of(&QCamera::error),
                this, &AudioVideoEngine::onCameraError);

        // If a preview widget already exists (e.g., device switched while preview open),
        // immediately bind it as the camera's viewfinder to keep UI consistent
        if (m_localVideoWidget) {
            m_camera->setViewfinder(m_localVideoWidget);
        }
    }
}

void AudioVideoEngine::setupLocalAudio()
{
    // Clean up existing audio
    if (m_audioInput) {
        m_audioInput->deleteLater();
        m_audioInput = nullptr;
    }

    if (m_audioOutput) {
        m_audioOutput->deleteLater();
        m_audioOutput = nullptr;
    }

    // Find audio devices
    QAudioDeviceInfo inputDevice;
    for (const QAudioDeviceInfo &deviceInfo : QAudioDeviceInfo::availableDevices(QAudio::AudioInput)) {
        if (deviceInfo.deviceName() == m_settings.audioInputDevice) {
            inputDevice = deviceInfo;
            break;
        }
    }

    QAudioDeviceInfo outputDevice;
    for (const QAudioDeviceInfo &deviceInfo : QAudioDeviceInfo::availableDevices(QAudio::AudioOutput)) {
        if (deviceInfo.deviceName() == m_settings.audioOutputDevice) {
            outputDevice = deviceInfo;
            break;
        }
    }

    // Setup audio input format (prefer mono; fallback to nearest supported)
    QAudioFormat inputFormat;
    inputFormat.setSampleRate(m_settings.audioSampleRate);
    inputFormat.setChannelCount(1);
    inputFormat.setSampleSize(16);
    inputFormat.setCodec("audio/pcm");
    inputFormat.setByteOrder(QAudioFormat::LittleEndian);
    inputFormat.setSampleType(QAudioFormat::SignedInt);

    // Create audio input only; defer output creation until needed
    if (!inputDevice.isNull()) {
        if (!inputDevice.isFormatSupported(inputFormat)) {
            inputFormat = inputDevice.nearestFormat(inputFormat);
        }
        m_audioInput = new QAudioInput(inputDevice, inputFormat, this);
    }
}

void AudioVideoEngine::updateAudioLevel()
{
    if (m_localAudioEnabled && !m_localAudioMuted) {
        // Simulate audio level (in real implementation, this would read from audio input)
        static int counter = 0;
        m_localAudioLevel = (counter % 100) / 2; // 0-50 range
        counter++;
        
        emit localAudioLevelChanged(m_localAudioLevel);
    } else {
        m_localAudioLevel = 0;
        emit localAudioLevelChanged(0);
    }
}