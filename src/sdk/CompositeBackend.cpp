#include "sdk/CompositeBackend.h"

#include "core/CameraController.h"
#include "sdk/GPhotoBackend.h"
#include "sdk/SonyBackend.h"

namespace kl {

namespace {
const QLatin1String kSonyPrefix("sony:");
const QLatin1String kGPhotoPrefix("gphoto:");
} // namespace

CompositeBackend::CompositeBackend(QObject *parent)
    : CameraBackend(parent)
    , m_sony(new SonyBackend(this))
    , m_gphoto(new GPhotoBackend(this))
{
    wireBackend(m_sony);
    wireBackend(m_gphoto);

    connect(m_sony, &CameraBackend::discovered, this,
            [this](const QList<CameraDescriptor> &list) { onSubDiscoverFinished(true, list, QString()); });
    connect(m_sony, &CameraBackend::discoveryFailed, this,
            [this](const QString &err) { onSubDiscoverFinished(true, {}, err); });
    connect(m_gphoto, &CameraBackend::discovered, this,
            [this](const QList<CameraDescriptor> &list) { onSubDiscoverFinished(false, list, QString()); });
    connect(m_gphoto, &CameraBackend::discoveryFailed, this,
            [this](const QString &err) { onSubDiscoverFinished(false, {}, err); });
}

void CompositeBackend::wireBackend(CameraBackend *backend)
{
    connect(backend, &CameraBackend::credentialsRequired, this,
            [this, backend](const QString &id, const QString &fp) {
                if (backend == activeBackend())
                    emit credentialsRequired(id, fp);
            });
    connect(backend, &CameraBackend::connected, this, [this, backend](const QString &model) {
        if (backend == activeBackend())
            emit connected(model);
    });
    connect(backend, &CameraBackend::connectionFailed, this, [this, backend](const QString &reason) {
        if (backend == activeBackend())
            emit connectionFailed(reason);
    });
    connect(backend, &CameraBackend::authenticationFailed, this, [this, backend](const QString &reason) {
        if (backend == activeBackend())
            emit authenticationFailed(reason);
    });
    connect(backend, &CameraBackend::disconnected, this, [this, backend](const QString &reason) {
        if (backend == activeBackend())
            emit disconnected(reason);
    });
    connect(backend, &CameraBackend::reconnecting, this, [this, backend] {
        if (backend == activeBackend())
            emit reconnecting();
    });
    connect(backend, &CameraBackend::reconnected, this, [this, backend] {
        if (backend == activeBackend())
            emit reconnected();
    });
    connect(backend, &CameraBackend::propertiesUpdated, this, [this, backend](const PropertyList &props) {
        if (backend == activeBackend())
            emit propertiesUpdated(props);
    });
    connect(backend, &CameraBackend::liveViewFrame, this, [this, backend](const QImage &frame) {
        if (backend == activeBackend())
            emit liveViewFrame(frame);
    });
    connect(backend, &CameraBackend::captured, this, [this, backend] {
        if (backend == activeBackend())
            emit captured();
    });
    connect(backend, &CameraBackend::downloadCompleted, this, [this, backend](const QString &path) {
        if (backend == activeBackend())
            emit downloadCompleted(path);
    });
    connect(backend, &CameraBackend::warning, this, [this, backend](const QString &msg) {
        if (backend == activeBackend())
            emit warning(msg);
    });
}

CameraBackend *CompositeBackend::activeBackend() const
{
    return m_usingGPhoto ? static_cast<CameraBackend *>(m_gphoto) : static_cast<CameraBackend *>(m_sony);
}

void CompositeBackend::discover()
{
    m_discovering = true;
    m_sonyDone = false;
    m_gphotoDone = false;
    m_sonyList.clear();
    m_gphotoList.clear();
    m_sonyError.clear();
    m_gphotoError.clear();

    m_sony->discover();
    m_gphoto->discover();
}

void CompositeBackend::onSubDiscoverFinished(bool isSony, const QList<CameraDescriptor> &list, const QString &error)
{
    if (!m_discovering)
        return;
    if (isSony) {
        m_sonyDone = true;
        m_sonyList = list;
        m_sonyError = error;
    } else {
        m_gphotoDone = true;
        m_gphotoList = list;
        m_gphotoError = error;
    }
    if (!m_sonyDone || !m_gphotoDone)
        return;
    m_discovering = false;

    if (m_sonyList.isEmpty() && m_gphotoList.isEmpty() && !m_sonyError.isEmpty()) {
        emit discoveryFailed(m_sonyError);
        return;
    }

    QList<CameraDescriptor> merged;
    const QStringList crModels = CameraController::supportedModels();
    for (CameraDescriptor d : m_sonyList) {
        d.id = kSonyPrefix + d.id;
        merged.append(d);
    }
    for (CameraDescriptor d : m_gphotoList) {
        // Avoid duplicate USB/Wi-Fi entries if SonyBackend already found the same camera.
        bool duplicate = false;
        for (const CameraDescriptor &s : m_sonyList) {
            if (s.connection == d.connection &&
                ((!s.address.isEmpty() && s.address == d.address) ||
                 (!s.uid.isEmpty() && s.uid == d.uid))) {
                duplicate = true;
                break;
            }
            if (d.connection == QLatin1String("USB") && s.connection == QLatin1String("USB") &&
                crModels.contains(d.model)) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            d.id = kGPhotoPrefix + d.id;
            merged.append(d);
        }
    }
    emit discovered(merged);
}

void CompositeBackend::connectCamera(const QString &id, const Credentials &credentials)
{
    if (id.startsWith(kGPhotoPrefix)) {
        m_usingGPhoto = true;
        m_gphoto->connectCamera(id.mid(kGPhotoPrefix.size()), credentials);
    } else {
        m_usingGPhoto = false;
        const QString rawId = id.startsWith(kSonyPrefix) ? id.mid(kSonyPrefix.size()) : id;
        m_sony->connectCamera(rawId, credentials);
    }
}

void CompositeBackend::connectByAddress(const QString &ip, int modelIndex, const Credentials &credentials)
{
    const QString model = CameraController::supportedModels().value(modelIndex);
    if (model == QLatin1String("ZV-E10")) {
        m_usingGPhoto = true;
        m_gphoto->connectByAddress(ip, modelIndex, credentials);
    } else {
        m_usingGPhoto = false;
        m_sony->connectByAddress(ip, modelIndex, credentials);
    }
}

void CompositeBackend::disconnectCamera()
{
    activeBackend()->disconnectCamera();
}

void CompositeBackend::setProperty(quint32 code, qint64 value, quint32 dataType)
{
    activeBackend()->setProperty(code, value, dataType);
}

void CompositeBackend::sendCommand(Command command, bool down)
{
    activeBackend()->sendCommand(command, down);
}

void CompositeBackend::setLiveViewEnabled(bool enabled)
{
    activeBackend()->setLiveViewEnabled(enabled);
}

void CompositeBackend::setDownloadDirectory(const QString &path)
{
    m_sony->setDownloadDirectory(path);
    m_gphoto->setDownloadDirectory(path);
}

} // namespace kl
