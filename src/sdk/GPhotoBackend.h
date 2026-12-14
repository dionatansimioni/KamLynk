#pragma once

#include "core/CameraBackend.h"
#include "core/PropertyInfo.h"

#include <QElapsedTimer>
#include <QHash>
#include <QImage>
#include <QMutex>
#include <QStringList>
#include <QThread>
#include <QTimer>
#include <atomic>
#include <functional>
#include <mutex>
#include <thread>

typedef struct _Camera Camera;
typedef struct _GPContext GPContext;

namespace kl {

// Real cameras through libgphoto2 (USB PTP and Wi-Fi PTP/IP), e.g. Sony ZV-E10 Mark I.
// All libgphoto2 calls on m_camera are serialized with m_camMutex.
class GPhotoBackend : public CameraBackend
{
    Q_OBJECT
public:
    explicit GPhotoBackend(QObject *parent = nullptr);
    ~GPhotoBackend() override;

    void discover() override;
    void connectCamera(const QString &id, const Credentials &credentials) override;
    void connectByAddress(const QString &ip, int modelIndex, const Credentials &credentials) override;
    void disconnectCamera() override;
    void setProperty(quint32 code, qint64 value, quint32 dataType) override;
    void sendCommand(Command command, bool down) override;
    void setLiveViewEnabled(bool enabled) override;
    void setDownloadDirectory(const QString &path) override;

private:
    void post(std::function<void()> fn);
    void doConnect(const QString &portName, const QString &modelHint);
    void loadProperties();
    void startLiveViewThread();
    void stopLiveViewThread();
    void liveViewLoop();
    void publishFrame(QImage frame);
    void releaseCamera();

    QThread m_thread;
    QObject *m_worker = nullptr;
    QString m_downloadDir;

    std::mutex m_camMutex;
    Camera *m_camera = nullptr;
    GPContext *m_context = nullptr;

    QStringList m_widgetNames;
    QHash<QString, QStringList> m_widgetChoices;
    QHash<quint32, PropertyInfo> m_cachedProps;
    bool m_recording = false;

    std::atomic<bool> m_connected{false};
    std::atomic<bool> m_liveViewWanted{false};
    std::atomic<bool> m_liveViewRunning{false};
    std::thread m_liveViewThread;
    std::mutex m_frameMutex;
    QImage m_pendingFrame;
    std::atomic<bool> m_frameQueued{false};
};

} // namespace kl
