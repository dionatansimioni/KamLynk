#include "sdk/GPhotoBackend.h"

#include "CrDeviceProperty.h"
#include "sdk/GPhotoPropertyMap.h"

#include <gphoto2/gphoto2.h>

#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QProcess>
#include <QSet>

#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <fcntl.h>
#include <linux/usbdevice_fs.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>

namespace SDK = SCRSDK;

namespace kl {

namespace {

bool tcpPortOpen(const QString &ip, quint16 port, int timeoutMs)
{
    const int fd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return false;
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    bool open = false;
    if (::inet_pton(AF_INET, ip.toLatin1().constData(), &addr.sin_addr) == 1) {
        if (::connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) == 0) {
            open = true;
        } else if (errno == EINPROGRESS) {
            pollfd pfd{fd, POLLOUT, 0};
            if (::poll(&pfd, 1, timeoutMs) == 1) {
                int err = 0;
                socklen_t len = sizeof(err);
                open = ::getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0;
            }
        }
    }
    ::close(fd);
    return open;
}

// Discovers Wi-Fi cameras speaking PTP/IP (port 15740) via SSDP M-SEARCH.
QList<CameraDescriptor> discoverPtpIpCameras(int timeoutMs = 700)
{
    QList<CameraDescriptor> out;
    const int fd = ::socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (fd < 0)
        return out;

    int reuse = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(1900);
    ::inet_pton(AF_INET, "239.255.255.250", &dest.sin_addr);

    static const char kSearch[] =
        "M-SEARCH * HTTP/1.1\r\n"
        "HOST: 239.255.255.250:1900\r\n"
        "MAN: \"ssdp:discover\"\r\n"
        "MX: 1\r\n"
        "ST: upnp:rootdevice\r\n\r\n";

    ::sendto(fd, kSearch, sizeof(kSearch) - 1, 0, reinterpret_cast<sockaddr *>(&dest), sizeof(dest));

    QSet<QString> seenIps;
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < timeoutMs) {
        pollfd pfd{fd, POLLIN, 0};
        const int rem = qMax(10, timeoutMs - static_cast<int>(timer.elapsed()));
        if (::poll(&pfd, 1, rem) <= 0)
            break;
        char buf[2048];
        sockaddr_in src{};
        socklen_t srclen = sizeof(src);
        const ssize_t n = ::recvfrom(fd, buf, sizeof(buf) - 1, 0, reinterpret_cast<sockaddr *>(&src), &srclen);
        if (n <= 0)
            continue;
        buf[n] = '\0';
        char ipBuf[INET_ADDRSTRLEN]{};
        ::inet_ntop(AF_INET, &src.sin_addr, ipBuf, sizeof(ipBuf));
        const QString ip = QString::fromLatin1(ipBuf);
        if (seenIps.contains(ip))
            continue;
        const QByteArray payload(buf, n);
        if (!payload.contains("Sony") && !payload.contains("PTP") && !payload.contains("ScalarWebAPI"))
            continue;
        seenIps.insert(ip);
        if (!tcpPortOpen(ip, 15740, 250))
            continue;

        CameraDescriptor d;
        d.id = QStringLiteral("ptpip:") + ip;
        d.model = QStringLiteral("Sony PTP/IP");
        d.connection = QStringLiteral("Wi-Fi/LAN");
        d.address = ip;
        d.uid = ip;
        d.needsSsh = false;
        out.append(d);
    }
    ::close(fd);
    return out;
}

void unmountGvfsGphoto()
{
    QProcess proc;
    proc.start(QStringLiteral("gio"), {QStringLiteral("mount"), QStringLiteral("-s"), QStringLiteral("gphoto2")});
    proc.waitForFinished(1500);
}

bool resetUsbPort(const QString &portName)
{
    if (!portName.startsWith(QLatin1String("usb:")))
        return false;
    const QStringList parts = portName.mid(4).split(QLatin1Char(','));
    if (parts.size() != 2)
        return false;
    const QString devPath = QStringLiteral("/dev/bus/usb/%1/%2").arg(parts[0], parts[1]);
    const int fd = ::open(devPath.toLocal8Bit().constData(), O_WRONLY);
    if (fd < 0)
        return false;
    const int rc = ::ioctl(fd, USBDEVFS_RESET, 0);
    ::close(fd);
    return rc == 0;
}

QString widgetValueString(CameraWidget *w)
{
    CameraWidgetType type{};
    if (gp_widget_get_type(w, &type) != GP_OK)
        return {};
    if (type == GP_WIDGET_TEXT || type == GP_WIDGET_RADIO || type == GP_WIDGET_MENU) {
        const char *val = nullptr;
        if (gp_widget_get_value(w, &val) == GP_OK && val)
            return QString::fromUtf8(val);
    } else if (type == GP_WIDGET_RANGE) {
        float val = 0.0f;
        if (gp_widget_get_value(w, &val) == GP_OK)
            return QString::number(val);
    } else if (type == GP_WIDGET_TOGGLE) {
        int val = 0;
        if (gp_widget_get_value(w, &val) == GP_OK)
            return QString::number(val);
    }
    return {};
}

QStringList widgetChoiceStrings(CameraWidget *w)
{
    QStringList out;
    const int count = gp_widget_count_choices(w);
    for (int i = 0; i < count; ++i) {
        const char *c = nullptr;
        if (gp_widget_get_choice(w, i, &c) == GP_OK && c)
            out.append(QString::fromUtf8(c));
    }
    return out;
}

void collectWidgets(CameraWidget *root,
                    QHash<quint32, PropertyInfo> &propsMap,
                    QStringList &names,
                    QHash<QString, QStringList> &choicesMap,
                    bool &recordingOut)
{
    if (!root)
        return;
    const int children = gp_widget_count_children(root);
    if (children > 0) {
        for (int i = 0; i < children; ++i) {
            CameraWidget *child = nullptr;
            if (gp_widget_get_child(root, i, &child) == GP_OK && child)
                collectWidgets(child, propsMap, names, choicesMap, recordingOut);
        }
        return;
    }

    const char *rawName = nullptr;
    if (gp_widget_get_name(root, &rawName) != GP_OK || !rawName)
        return;
    const QString name = QString::fromUtf8(rawName);
    const QString val = widgetValueString(root);
    const QStringList choices = widgetChoiceStrings(root);
    int ro = 0;
    gp_widget_get_readonly(root, &ro);

    if (!names.contains(name)) {
        // Prefer Sony's raw 0xd229 shutter widget over libgphoto2's "shutterspeed" wrapper,
        // which sends SetControlDeviceA(0xd229) twice and causes random jumps/overshoots on ZV-E10.
        if (name.compare(QLatin1String("d229"), Qt::CaseInsensitive) == 0)
            names.prepend(name);
        else
            names.append(name);
    }
    if (!choices.isEmpty())
        choicesMap.insert(name, choices);

    if (auto prop = gphoto::widgetToPropertyInfo(name, val, choices, ro != 0)) {
        if (prop->code == SDK::CrDeviceProperty_RecordingState)
            recordingOut = (prop->current == SDK::CrMovie_Recording_State_Recording);
        const bool preferOverwrite =
            (name.compare(QLatin1String("d229"), Qt::CaseInsensitive) == 0 && !prop->values.isEmpty());
        if (preferOverwrite || !propsMap.contains(prop->code) ||
            (!prop->values.isEmpty() && propsMap[prop->code].values.isEmpty()))
            propsMap.insert(prop->code, *prop);
    }
}

bool setWidgetByName(Camera *camera, GPContext *context, const QString &name, const QString &value)
{
    const QByteArray nameUtf8 = name.toUtf8();
    CameraWidget *single = nullptr;
    if (gp_camera_get_single_config(camera, nameUtf8.constData(), &single, context) == GP_OK && single) {
        CameraWidgetType type{};
        gp_widget_get_type(single, &type);
        bool setOk = false;
        if (type == GP_WIDGET_TEXT || type == GP_WIDGET_RADIO || type == GP_WIDGET_MENU) {
            const QByteArray utf8 = value.toUtf8();
            setOk = (gp_widget_set_value(single, utf8.constData()) == GP_OK);
        } else if (type == GP_WIDGET_RANGE) {
            float f = value.toFloat();
            setOk = (gp_widget_set_value(single, &f) == GP_OK);
        } else if (type == GP_WIDGET_TOGGLE) {
            int v = value.toInt();
            setOk = (gp_widget_set_value(single, &v) == GP_OK);
        }
        const bool ok = setOk && (gp_camera_set_single_config(camera, nameUtf8.constData(), single, context) == GP_OK);
        gp_widget_free(single);
        if (ok)
            return true;
    }

    CameraWidget *root = nullptr;
    if (gp_camera_get_config(camera, &root, context) != GP_OK || !root)
        return false;

    CameraWidget *target = nullptr;
    bool ok = false;
    if (gp_widget_get_child_by_name(root, nameUtf8.constData(), &target) == GP_OK && target) {
        CameraWidgetType type{};
        gp_widget_get_type(target, &type);
        if (type == GP_WIDGET_TEXT || type == GP_WIDGET_RADIO || type == GP_WIDGET_MENU) {
            const QByteArray utf8 = value.toUtf8();
            ok = (gp_widget_set_value(target, utf8.constData()) == GP_OK);
        } else if (type == GP_WIDGET_RANGE) {
            float f = value.toFloat();
            ok = (gp_widget_set_value(target, &f) == GP_OK);
        } else if (type == GP_WIDGET_TOGGLE) {
            int v = value.toInt();
            ok = (gp_widget_set_value(target, &v) == GP_OK);
        }
        if (ok)
            ok = (gp_camera_set_config(camera, root, context) == GP_OK);
    }
    gp_widget_free(root);
    return ok;
}

} // namespace

GPhotoBackend::GPhotoBackend(QObject *parent)
    : CameraBackend(parent)
    , m_worker(new QObject)
    , m_context(gp_context_new())
{
    m_worker->moveToThread(&m_thread);
    m_thread.start();
}

GPhotoBackend::~GPhotoBackend()
{
    stopLiveViewThread();
    QMetaObject::invokeMethod(m_worker, [this] { releaseCamera(); }, Qt::BlockingQueuedConnection);
    m_thread.quit();
    m_thread.wait();
    delete m_worker;
    if (m_context)
        gp_context_unref(m_context);
}

void GPhotoBackend::post(std::function<void()> fn)
{
    QMetaObject::invokeMethod(m_worker, std::move(fn), Qt::QueuedConnection);
}

void GPhotoBackend::discover()
{
    post([this] {
        QList<CameraDescriptor> list;

        CameraAbilitiesList *abilities = nullptr;
        GPPortInfoList *ports = nullptr;
        CameraList *camList = nullptr;
        if (gp_abilities_list_new(&abilities) == GP_OK &&
            gp_abilities_list_load(abilities, m_context) == GP_OK &&
            gp_port_info_list_new(&ports) == GP_OK &&
            gp_port_info_list_load(ports) == GP_OK &&
            gp_list_new(&camList) == GP_OK) {
            gp_abilities_list_detect(abilities, ports, camList, m_context);
            const int count = gp_list_count(camList);
            for (int i = 0; i < count; ++i) {
                const char *model = nullptr;
                const char *port = nullptr;
                gp_list_get_name(camList, i, &model);
                gp_list_get_value(camList, i, &port);
                if (!model || !port)
                    continue;
                CameraDescriptor d;
                d.id = QString::fromUtf8(port);
                d.model = QString::fromUtf8(model);
                d.connection = d.id.startsWith(QLatin1String("ptpip:")) ? QStringLiteral("Wi-Fi/LAN")
                                                                        : QStringLiteral("USB");
                d.address = d.id;
                d.uid = d.id;
                d.needsSsh = false;
                list.append(d);
            }
        }
        if (camList) gp_list_free(camList);
        if (ports) gp_port_info_list_free(ports);
        if (abilities) gp_abilities_list_free(abilities);

        // Also scan Wi-Fi via SSDP for PTP/IP cameras (port 15740).
        for (const CameraDescriptor &wifiCam : discoverPtpIpCameras()) {
            bool dup = false;
            for (const auto &existing : list) {
                if (existing.id == wifiCam.id) {
                    dup = true;
                    break;
                }
            }
            if (!dup)
                list.append(wifiCam);
        }

        emit discovered(list);
    });
}

void GPhotoBackend::connectCamera(const QString &id, const Credentials &)
{
    post([this, id] { doConnect(id, QString()); });
}

void GPhotoBackend::connectByAddress(const QString &ip, int, const Credentials &)
{
    post([this, ip] { doConnect(QStringLiteral("ptpip:") + ip, QStringLiteral("ZV-E10")); });
}

void GPhotoBackend::doConnect(const QString &portName, const QString &modelHint)
{
    releaseCamera();

    if (portName.startsWith(QLatin1String("usb:")))
        unmountGvfsGphoto();

    std::lock_guard lock(m_camMutex);
    if (gp_camera_new(&m_camera) != GP_OK || !m_camera) {
        emit connectionFailed(tr("Falha ao inicializar libgphoto2"));
        return;
    }

    GPPortInfoList *ports = nullptr;
    if (gp_port_info_list_new(&ports) == GP_OK && gp_port_info_list_load(ports) == GP_OK) {
        const int idx = gp_port_info_list_lookup_path(ports, portName.toUtf8().constData());
        if (idx >= 0) {
            GPPortInfo info{};
            if (gp_port_info_list_get_info(ports, idx, &info) == GP_OK)
                gp_camera_set_port_info(m_camera, info);
        }
    }
    if (ports)
        gp_port_info_list_free(ports);

    int rc = gp_camera_init(m_camera, m_context);
    if ((rc == GP_ERROR_TIMEOUT || rc == GP_ERROR_IO) && resetUsbPort(portName)) {
        gp_camera_unref(m_camera);
        m_camera = nullptr;
        std::this_thread::sleep_for(std::chrono::milliseconds(800));
        unmountGvfsGphoto();
        if (gp_camera_new(&m_camera) == GP_OK && m_camera) {
            GPPortInfoList *retryPorts = nullptr;
            if (gp_port_info_list_new(&retryPorts) == GP_OK && gp_port_info_list_load(retryPorts) == GP_OK) {
                const int idx = gp_port_info_list_lookup_path(retryPorts, portName.toUtf8().constData());
                if (idx >= 0) {
                    GPPortInfo info{};
                    if (gp_port_info_list_get_info(retryPorts, idx, &info) == GP_OK)
                        gp_camera_set_port_info(m_camera, info);
                }
            }
            if (retryPorts)
                gp_port_info_list_free(retryPorts);
            rc = gp_camera_init(m_camera, m_context);
        }
    }
    if (rc != GP_OK) {
        gp_camera_unref(m_camera);
        m_camera = nullptr;
        if (rc == GP_ERROR_IO_USB_CLAIM) {
            emit connectionFailed(
                tr("Dispositivo USB ocupado (provavelmente montado pelo gerenciador de arquivos). "
                   "Desmonte a câmera no gerenciador de arquivos e tente novamente."));
        } else {
            emit connectionFailed(QString::fromUtf8(gp_result_as_string(rc)));
        }
        return;
    }

    CameraAbilities abilities{};
    QString model = modelHint.isEmpty() ? QStringLiteral("Sony PTP") : modelHint;
    if (gp_camera_get_abilities(m_camera, &abilities) == GP_OK && abilities.model[0] != '\0')
        model = QString::fromUtf8(abilities.model);

    m_connected = true;
    emit connected(model);
    loadProperties();
    if (m_liveViewWanted)
        startLiveViewThread();
}

void GPhotoBackend::disconnectCamera()
{
    stopLiveViewThread();
    post([this] {
        const bool wasConnected = m_connected.exchange(false);
        releaseCamera();
        if (wasConnected)
            emit disconnected(QString());
    });
}

void GPhotoBackend::releaseCamera()
{
    stopLiveViewThread();
    std::lock_guard lock(m_camMutex);
    m_connected = false;
    if (m_camera) {
        gp_camera_exit(m_camera, m_context);
        gp_camera_unref(m_camera);
        m_camera = nullptr;
    }
    m_widgetNames.clear();
    m_widgetChoices.clear();
}

void GPhotoBackend::loadProperties()
{
    if (!m_camera)
        return;
    // Drain pending PTP property-change events so libgphoto2 refreshes dependent values.
    for (int i = 0; i < 5; ++i) {
        CameraEventType evType = GP_EVENT_UNKNOWN;
        void *evData = nullptr;
        if (gp_camera_wait_for_event(m_camera, 15, &evType, &evData, m_context) != GP_OK)
            break;
        if (evData)
            std::free(evData);
        if (evType == GP_EVENT_TIMEOUT)
            break;
    }

    CameraWidget *root = nullptr;
    if (gp_camera_get_config(m_camera, &root, m_context) != GP_OK || !root)
        return;

    QHash<quint32, PropertyInfo> propsMap;
    m_widgetNames.clear();
    m_widgetChoices.clear();
    bool rec = false;
    collectWidgets(root, propsMap, m_widgetNames, m_widgetChoices, rec);
    m_recording = rec;
    gp_widget_free(root);

    for (auto it = propsMap.begin(); it != propsMap.end(); ++it) {
        if (m_cachedProps.contains(it.key())) {
            // Never let stale CrFnumber_Nothing clobber a known valid F-number.
            if (it.key() == SDK::CrDeviceProperty_FNumber && it->current == SDK::CrFnumber_Nothing &&
                m_cachedProps[it.key()].current != SDK::CrFnumber_Nothing) {
                it->current = m_cachedProps[it.key()].current;
            }
        }
    }

    auto isManualExposureMode = [](qint64 mode) {
        return mode == SDK::CrExposure_M_Manual || mode == SDK::CrExposure_Movie_M ||
               mode == SDK::CrExposure_Movie_SQMotion_M || mode == SDK::CrExposure_HiFrameRate_M ||
               mode == SDK::CrExposure_SQMotion_M;
    };
    if (propsMap.contains(SDK::CrDeviceProperty_ExposureBiasCompensation) &&
        propsMap.contains(SDK::CrDeviceProperty_ExposureProgramMode) &&
        propsMap.contains(SDK::CrDeviceProperty_IsoSensitivity)) {
        const bool manual = isManualExposureMode(propsMap[SDK::CrDeviceProperty_ExposureProgramMode].current);
        const bool fixedIso = (propsMap[SDK::CrDeviceProperty_IsoSensitivity].current != SDK::CrISO_AUTO);
        if (manual && fixedIso)
            propsMap[SDK::CrDeviceProperty_ExposureBiasCompensation].writable = false;
    }

    m_cachedProps = propsMap;
    const PropertyList props = m_cachedProps.values();
    if (!props.isEmpty())
        emit propertiesUpdated(props);
}

void GPhotoBackend::setProperty(quint32 code, qint64 value, quint32)
{
    post([this, code, value] {
        std::lock_guard lock(m_camMutex);
        if (!m_camera || !m_connected)
            return;

        if (code == SDK::CrDeviceProperty_S1) {
            setWidgetByName(m_camera, m_context, QStringLiteral("autofocus"),
                            value == SDK::CrLockIndicator_Locked ? QStringLiteral("1") : QStringLiteral("0"));
            return;
        }
        if (code == SDK::CrDeviceProperty_NearFar) {
            if (value != 0)
                setWidgetByName(m_camera, m_context, QStringLiteral("manualfocus"),
                                QString::number(qBound(qint64(-7), value, qint64(7))));
            return;
        }
        if (code == SDK::CrDeviceProperty_Zoom_Operation) {
            if (value != 0)
                setWidgetByName(m_camera, m_context, QStringLiteral("zoom"),
                                value > 0 ? QStringLiteral("1") : QStringLiteral("-1"));
            return;
        }

        // Standard property mapping
        for (const QString &w : std::as_const(m_widgetNames)) {
            if (auto mapped = gphoto::propertyToWidgetValue(code, value, {w}, m_widgetChoices.value(w))) {
                const bool ok = setWidgetByName(m_camera, m_context, mapped->first, mapped->second);
                qInfo() << "gphoto set" << mapped->first << "=" << mapped->second << "ok=" << ok;
                if (ok) {
                    const qint64 oldValue = m_cachedProps.contains(code) ? m_cachedProps[code].current : value;
                    // For non-shutter properties, update UI immediately; for shutter, wait for camera confirmation.
                    if (code != SDK::CrDeviceProperty_ShutterSpeed && m_cachedProps.contains(code)) {
                        m_cachedProps[code].current = value;
                        emit propertiesUpdated({m_cachedProps[code]});
                    }
                    qint64 appliedValue = value;
                    auto drainEvents = [&]() {
                        for (int i = 0; i < 10; ++i) {
                            CameraEventType evType = GP_EVENT_UNKNOWN;
                            void *evData = nullptr;
                            if (gp_camera_wait_for_event(m_camera, 5, &evType, &evData, m_context) != GP_OK)
                                break;
                            if (evData)
                                std::free(evData);
                            if (evType == GP_EVENT_TIMEOUT)
                                break;
                        }
                    };
                    auto readCurrent = [&]() -> qint64 {
                        qint64 res = appliedValue;
                        CameraWidget *single = nullptr;
                        if (gp_camera_get_single_config(m_camera, mapped->first.toUtf8().constData(), &single,
                                                        m_context) == GP_OK &&
                            single) {
                            const QString readStr = widgetValueString(single);
                            if (auto readProp = gphoto::widgetToPropertyInfo(
                                    mapped->first, readStr, m_widgetChoices.value(mapped->first), false)) {
                                if (!(code == SDK::CrDeviceProperty_FNumber &&
                                      readProp->current == SDK::CrFnumber_Nothing)) {
                                    res = readProp->current;
                                }
                            }
                            gp_widget_free(single);
                        }
                        return res;
                    };

                    qint64 readVal = oldValue;
                    if (code == SDK::CrDeviceProperty_ShutterSpeed) {
                        // Sony PTP takes ~330-750ms to confirm a shutter change via 0xd229.
                        // Poll until the camera reports the requested value or timeout (~1.2s).
                        for (int attempt = 0; attempt < 30; ++attempt) {
                            std::this_thread::sleep_for(std::chrono::milliseconds(40));
                            drainEvents();
                            readVal = readCurrent();
                            if (readVal == value)
                                break;
                        }
                    } else {
                        std::this_thread::sleep_for(std::chrono::milliseconds(180));
                        drainEvents();
                        readVal = readCurrent();
                    }
                    if (readVal != oldValue || code == SDK::CrDeviceProperty_ShutterSpeed)
                        appliedValue = readVal;
                    if (m_cachedProps.contains(code)) {
                        m_cachedProps[code].current = appliedValue;
                        PropertyList changed{m_cachedProps[code]};
                        if ((code == SDK::CrDeviceProperty_ExposureProgramMode ||
                             code == SDK::CrDeviceProperty_IsoSensitivity) &&
                            m_cachedProps.contains(SDK::CrDeviceProperty_ExposureBiasCompensation) &&
                            m_cachedProps.contains(SDK::CrDeviceProperty_ExposureProgramMode) &&
                            m_cachedProps.contains(SDK::CrDeviceProperty_IsoSensitivity)) {
                            const qint64 mode = m_cachedProps[SDK::CrDeviceProperty_ExposureProgramMode].current;
                            const bool manual =
                                (mode == SDK::CrExposure_M_Manual || mode == SDK::CrExposure_Movie_M ||
                                 mode == SDK::CrExposure_Movie_SQMotion_M || mode == SDK::CrExposure_HiFrameRate_M ||
                                 mode == SDK::CrExposure_SQMotion_M);
                            const bool fixedIso =
                                (m_cachedProps[SDK::CrDeviceProperty_IsoSensitivity].current != SDK::CrISO_AUTO);
                            m_cachedProps[SDK::CrDeviceProperty_ExposureBiasCompensation].writable =
                                !(manual && fixedIso);
                            changed.append(m_cachedProps[SDK::CrDeviceProperty_ExposureBiasCompensation]);
                        }
                        emit propertiesUpdated(changed);
                    }
                } else {
                    emit warning(tr("Falha ao aplicar %1").arg(mapped->first));
                }
                break;
            }
        }
    });
}

void GPhotoBackend::sendCommand(Command command, bool down)
{
    if (!down)
        return;

    post([this, command] {
        std::lock_guard lock(m_camMutex);
        if (!m_camera || !m_connected)
            return;

        if (command == Command::Release) {
            CameraFilePath camPath{};
            const int rc = gp_camera_capture(m_camera, GP_CAPTURE_IMAGE, &camPath, m_context);
            if (rc != GP_OK) {
                emit warning(tr("Erro ao capturar foto: %1").arg(QString::fromUtf8(gp_result_as_string(rc))));
                return;
            }
            emit captured();

            if (!m_downloadDir.isEmpty()) {
                QDir().mkpath(m_downloadDir);
                const QString localPath = QDir(m_downloadDir).filePath(QString::fromUtf8(camPath.name));
                CameraFile *file = nullptr;
                const int fd = ::open(localPath.toLocal8Bit().constData(), O_CREAT | O_WRONLY | O_TRUNC, 0644);
                if (fd >= 0 && gp_file_new_from_fd(&file, fd) == GP_OK) {
                    if (gp_camera_file_get(m_camera, camPath.folder, camPath.name, GP_FILE_TYPE_NORMAL, file,
                                           m_context) == GP_OK) {
                        emit downloadCompleted(localPath);
                    }
                    gp_file_unref(file);
                } else if (fd >= 0) {
                    ::close(fd);
                }
            }
            loadProperties();
        } else if (command == Command::MovieRecord) {
            const bool next = !m_recording;
            const bool ok = setWidgetByName(m_camera, m_context, QStringLiteral("movie"),
                                            next ? QStringLiteral("1") : QStringLiteral("0"));
            qInfo() << "gphoto movie rec=" << next << "ok=" << ok;
            if (ok) {
                m_recording = next;
                if (m_cachedProps.contains(SDK::CrDeviceProperty_RecordingState)) {
                    m_cachedProps[SDK::CrDeviceProperty_RecordingState].current =
                        next ? SDK::CrMovie_Recording_State_Recording : SDK::CrMovie_Recording_State_Not_Recording;
                    emit propertiesUpdated({m_cachedProps[SDK::CrDeviceProperty_RecordingState]});
                }
            } else {
                emit warning(tr("A câmera não respondeu ao comando de gravação"));
            }
        }
    });
}

void GPhotoBackend::setLiveViewEnabled(bool enabled)
{
    m_liveViewWanted = enabled;
    if (enabled && m_connected)
        startLiveViewThread();
    else
        stopLiveViewThread();
}

void GPhotoBackend::setDownloadDirectory(const QString &path)
{
    post([this, path] { m_downloadDir = path; });
}

void GPhotoBackend::startLiveViewThread()
{
    if (m_liveViewRunning.exchange(true))
        return;
    if (m_liveViewThread.joinable())
        m_liveViewThread.join();
    m_liveViewThread = std::thread(&GPhotoBackend::liveViewLoop, this);
}

void GPhotoBackend::stopLiveViewThread()
{
    m_liveViewRunning = false;
    if (m_liveViewThread.joinable())
        m_liveViewThread.join();
}

void GPhotoBackend::liveViewLoop()
{
    while (m_liveViewRunning && m_connected) {
        CameraFile *file = nullptr;
        const char *data = nullptr;
        unsigned long size = 0;
        QByteArray jpeg;

        {
            std::lock_guard lock(m_camMutex);
            if (m_camera && m_connected && gp_file_new(&file) == GP_OK) {
                if (gp_camera_capture_preview(m_camera, file, m_context) == GP_OK &&
                    gp_file_get_data_and_size(file, &data, &size) == GP_OK && data && size > 0) {
                    jpeg = QByteArray(data, static_cast<qsizetype>(size));
                }
                gp_file_unref(file);
            }
        }

        if (!jpeg.isEmpty()) {
            QImage img = QImage::fromData(jpeg, "JPEG");
            if (!img.isNull())
                publishFrame(std::move(img));
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(30));
    }
}

void GPhotoBackend::publishFrame(QImage frame)
{
    {
        std::lock_guard lock(m_frameMutex);
        m_pendingFrame = std::move(frame);
    }
    if (m_frameQueued.exchange(true))
        return;
    QMetaObject::invokeMethod(
        this,
        [this] {
            m_frameQueued = false;
            QImage out;
            {
                std::lock_guard lock(m_frameMutex);
                out = std::move(m_pendingFrame);
            }
            if (!out.isNull())
                emit liveViewFrame(out);
        },
        Qt::QueuedConnection);
}

} // namespace kl
