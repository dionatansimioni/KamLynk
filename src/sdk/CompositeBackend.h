#pragma once

#include "core/CameraBackend.h"

#include <QList>

namespace kl {

class GPhotoBackend;
class SonyBackend;

// Combines SonyBackend (Camera Remote SDK, prioritized for supported cameras like ZV-E10 II)
// and GPhotoBackend (libgphoto2 USB + PTP/IP Wi-Fi, for cameras like ZV-E10 Mark I).
class CompositeBackend : public CameraBackend
{
    Q_OBJECT
public:
    explicit CompositeBackend(QObject *parent = nullptr);
    ~CompositeBackend() override = default;

    void discover() override;
    void connectCamera(const QString &id, const Credentials &credentials) override;
    void connectByAddress(const QString &ip, int modelIndex, const Credentials &credentials) override;
    void disconnectCamera() override;
    void setProperty(quint32 code, qint64 value, quint32 dataType) override;
    void sendCommand(Command command, bool down) override;
    void setLiveViewEnabled(bool enabled) override;
    void setDownloadDirectory(const QString &path) override;

private:
    void wireBackend(CameraBackend *backend);
    void onSubDiscoverFinished(bool isSony, const QList<CameraDescriptor> &list, const QString &error);
    CameraBackend *activeBackend() const;

    SonyBackend *m_sony = nullptr;
    GPhotoBackend *m_gphoto = nullptr;
    bool m_usingGPhoto = false;

    bool m_discovering = false;
    bool m_sonyDone = false;
    bool m_gphotoDone = false;
    QList<CameraDescriptor> m_sonyList;
    QList<CameraDescriptor> m_gphotoList;
    QString m_sonyError;
    QString m_gphotoError;
};

} // namespace kl
