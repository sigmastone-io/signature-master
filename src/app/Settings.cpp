// SPDX-FileCopyrightText: 2026 Sigmastone OÜ
// SPDX-License-Identifier: Apache-2.0

#include "Settings.h"

#include "DisplayPath.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>

namespace {

Settings* g_instance = nullptr;

constexpr auto kAutoSign = "signing/autoSign";
constexpr auto kRememberPin = "signing/rememberPin";
constexpr auto kCertificateThumbprint = "certificate/thumbprint";
constexpr auto kTimestampUrl = "certificate/timestampUrl";
constexpr auto kSigntoolPath = "certificate/signtoolPath";
constexpr auto kBindAddress = "listening/bindAddress";
constexpr auto kPort = "listening/port";
constexpr auto kPauseListening = "listening/paused";
constexpr auto kWorkDirectory = "listening/workDirectory";
constexpr auto kAllowedOwner = "callers/owner";
constexpr auto kAllowedRepositories = "callers/repositories";
constexpr auto kAllowedRefs = "callers/refs";
constexpr auto kRefuseAutomatically = "callers/refuseAutomatically";
constexpr auto kDismissedNotices = "notices/dismissed";

constexpr auto kRunKey = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr auto kRunValue = "SignatureMaster";

QString defaultWorkDirectory() {
    return QDir::toNativeSeparators(
        QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) +
        QStringLiteral("/work"));
}

} // namespace

Settings::Settings(QObject* parent)
    : QObject(parent), m_store(QSettings::IniFormat,
                               QSettings::UserScope,
                               QStringLiteral("Sigmastone"),
                               QStringLiteral("SignatureMaster")) {
    load();
}

Settings::Settings(const QString& iniPath, QObject* parent)
    : QObject(parent), m_store(iniPath, QSettings::IniFormat) {
    load();
}

void Settings::load() {
    Q_ASSERT(g_instance == nullptr);
    g_instance = this;
    read();
    watch();
}

void Settings::read() {
    m_autoSign = m_store.value(QLatin1String(kAutoSign), false).toBool();
    m_rememberPin = m_store.value(QLatin1String(kRememberPin), false).toBool();
    m_certificateThumbprint = m_store.value(QLatin1String(kCertificateThumbprint)).toString();
    m_timestampUrl =
        m_store.value(QLatin1String(kTimestampUrl), QStringLiteral("http://time.certum.pl"))
            .toString();
    m_signtoolPath = m_store.value(QLatin1String(kSigntoolPath)).toString();
    if (m_signtoolPath.isEmpty()) {
        m_signtoolPath = locateSigntool();
    }
    m_bindAddress =
        m_store.value(QLatin1String(kBindAddress), QStringLiteral("0.0.0.0")).toString();
    m_port = m_store.value(QLatin1String(kPort), 7443).toInt();
    m_pauseListening = m_store.value(QLatin1String(kPauseListening), false).toBool();
    m_workDirectory =
        m_store.value(QLatin1String(kWorkDirectory), defaultWorkDirectory()).toString();
    // No owner and no repositories by default: the desk is not anybody's in particular. Until they
    // are set, those checks are unverified, so a person can approve and nothing signs on its own.
    m_allowedOwner = m_store.value(QLatin1String(kAllowedOwner)).toString();
    m_allowedRepositories = m_store.value(QLatin1String(kAllowedRepositories)).toStringList();
    m_allowedRefs =
        m_store.value(QLatin1String(kAllowedRefs), QStringLiteral("refs/tags/v*")).toString();
    m_refuseAutomatically = m_store.value(QLatin1String(kRefuseAutomatically), false).toBool();
    m_dismissedNotices = m_store.value(QLatin1String(kDismissedNotices)).toStringList();
}

void Settings::watch() {
    // Editors and QSettings itself save by writing a new file and renaming it over the old one,
    // which ends a watch on the file. The directory is watched too, and the file is watched again
    // after each change. Several events for one save arrive close together; they are read once.
    m_reloadDelay.setSingleShot(true);
    m_reloadDelay.setInterval(250);
    connect(&m_reloadDelay, &QTimer::timeout, this, [this] {
        reload();
        const QString file = QFileInfo(m_store.fileName()).absoluteFilePath();
        if (QFileInfo::exists(file) && !m_watcher.files().contains(file)) {
            m_watcher.addPath(file);
        }
    });
    connect(&m_watcher, &QFileSystemWatcher::fileChanged, &m_reloadDelay, [this] {
        m_reloadDelay.start();
    });
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, &m_reloadDelay, [this] {
        m_reloadDelay.start();
    });

    const QFileInfo file(m_store.fileName());
    if (QDir(file.absolutePath()).exists()) {
        m_watcher.addPath(file.absolutePath());
    }
    if (file.exists()) {
        m_watcher.addPath(file.absoluteFilePath());
    }
}

void Settings::reload() {
    // sync() takes in what another program wrote; the desk's own saves read back unchanged, so
    // they announce nothing.
    m_store.sync();

    const bool autoSign = m_autoSign;
    const bool rememberPin = m_rememberPin;
    const QString certificateThumbprint = m_certificateThumbprint;
    const QString timestampUrl = m_timestampUrl;
    const QString signtoolPath = m_signtoolPath;
    const QString bindAddress = m_bindAddress;
    const int port = m_port;
    const bool pauseListening = m_pauseListening;
    const QString workDirectory = m_workDirectory;
    const QString allowedOwner = m_allowedOwner;
    const QStringList allowedRepositories = m_allowedRepositories;
    const QString allowedRefs = m_allowedRefs;
    const bool refuseAutomatically = m_refuseAutomatically;
    const QStringList dismissedNotices = m_dismissedNotices;

    read();

    if (autoSign != m_autoSign) {
        Q_EMIT autoSignChanged();
    }
    if (rememberPin != m_rememberPin) {
        Q_EMIT rememberPinChanged();
    }
    if (certificateThumbprint != m_certificateThumbprint) {
        Q_EMIT certificateThumbprintChanged();
    }
    if (timestampUrl != m_timestampUrl) {
        Q_EMIT timestampUrlChanged();
    }
    if (signtoolPath != m_signtoolPath) {
        Q_EMIT signtoolPathChanged();
    }
    if (bindAddress != m_bindAddress) {
        Q_EMIT bindAddressChanged();
    }
    if (port != m_port) {
        Q_EMIT portChanged();
    }
    if (pauseListening != m_pauseListening) {
        Q_EMIT pauseListeningChanged();
    }
    if (workDirectory != m_workDirectory) {
        Q_EMIT workDirectoryChanged();
    }
    if (allowedOwner != m_allowedOwner) {
        Q_EMIT allowedOwnerChanged();
    }
    if (allowedRepositories != m_allowedRepositories) {
        Q_EMIT allowedRepositoriesChanged();
    }
    if (allowedRefs != m_allowedRefs) {
        Q_EMIT allowedRefsChanged();
    }
    if (refuseAutomatically != m_refuseAutomatically) {
        Q_EMIT refuseAutomaticallyChanged();
    }
    if (dismissedNotices != m_dismissedNotices) {
        Q_EMIT dismissedNoticesChanged();
    }
}

bool Settings::isDismissed(const QString& key) const {
    return m_dismissedNotices.contains(key);
}

void Settings::dismissNotice(const QString& key) {
    if (key.isEmpty() || m_dismissedNotices.contains(key)) {
        return;
    }
    QStringList list = m_dismissedNotices;
    list.append(key);
    if (update(kDismissedNotices, m_dismissedNotices, list)) {
        Q_EMIT dismissedNoticesChanged();
    }
}

void Settings::forgetNotices(const QString& prefix) {
    QStringList list;
    for (const QString& key : m_dismissedNotices) {
        if (!key.startsWith(prefix)) {
            list.append(key);
        }
    }
    if (update(kDismissedNotices, m_dismissedNotices, list)) {
        Q_EMIT dismissedNoticesChanged();
    }
}

Settings::~Settings() {
    g_instance = nullptr;
}

Settings* Settings::instance() {
    Q_ASSERT(g_instance != nullptr);
    return g_instance;
}

Settings* Settings::create(QQmlEngine* qmlEngine, QJSEngine* jsEngine) {
    Q_UNUSED(qmlEngine);
    Settings* settings = instance();
    // The application owns the instance; QML must never delete it.
    QJSEngine::setObjectOwnership(settings, QJSEngine::CppOwnership);
    Q_UNUSED(jsEngine);
    return settings;
}

QString Settings::filePath() const {
    return DisplayPath::of(m_store.fileName());
}

template <typename T>
bool Settings::update(const char* key, T& field, const T& value) {
    if (field == value) {
        return false;
    }
    field = value;
    m_store.setValue(QLatin1String(key), QVariant::fromValue(value));
    m_store.sync();
    return true;
}

void Settings::setAutoSign(bool on) {
    if (update(kAutoSign, m_autoSign, on)) {
        if (!on) {
            // Switching it on again is news again.
            forgetNotices(QStringLiteral("auto-sign"));
        }
        Q_EMIT autoSignChanged();
    }
}

void Settings::setRememberPin(bool on) {
    if (update(kRememberPin, m_rememberPin, on)) {
        Q_EMIT rememberPinChanged();
    }
}

bool Settings::startWithWindows() const {
#ifdef Q_OS_WIN
    QSettings run(QLatin1String(kRunKey), QSettings::NativeFormat);
    return run.contains(QLatin1String(kRunValue));
#else
    return false;
#endif
}

void Settings::setStartWithWindows(bool on) {
#ifdef Q_OS_WIN
    if (on == startWithWindows()) {
        return;
    }
    QSettings run(QLatin1String(kRunKey), QSettings::NativeFormat);
    if (on) {
        const QString exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        run.setValue(QLatin1String(kRunValue), QStringLiteral("\"%1\" --hidden").arg(exe));
    } else {
        run.remove(QLatin1String(kRunValue));
    }
    run.sync();
    Q_EMIT startWithWindowsChanged();
#else
    Q_UNUSED(on);
#endif
}

void Settings::setCertificateThumbprint(const QString& thumbprint) {
    QString normalized = thumbprint;
    normalized.remove(QLatin1Char(' ')).remove(QLatin1Char(':'));
    normalized = normalized.toLower();
    if (update(kCertificateThumbprint, m_certificateThumbprint, normalized)) {
        Q_EMIT certificateThumbprintChanged();
    }
}

void Settings::setTimestampUrl(const QString& url) {
    if (update(kTimestampUrl, m_timestampUrl, url.trimmed())) {
        Q_EMIT timestampUrlChanged();
    }
}

void Settings::setSigntoolPath(const QString& path) {
    if (update(kSigntoolPath, m_signtoolPath, QDir::toNativeSeparators(path.trimmed()))) {
        Q_EMIT signtoolPathChanged();
    }
}

void Settings::setBindAddress(const QString& address) {
    if (update(kBindAddress, m_bindAddress, address.trimmed())) {
        Q_EMIT bindAddressChanged();
    }
}

void Settings::setPort(int port) {
    if (port < 1 || port > 65535) {
        // Leave the stored value alone; the field rebinds to it.
        Q_EMIT portChanged();
        return;
    }
    if (update(kPort, m_port, port)) {
        Q_EMIT portChanged();
    }
}

void Settings::setPauseListening(bool paused) {
    if (update(kPauseListening, m_pauseListening, paused)) {
        Q_EMIT pauseListeningChanged();
    }
}

void Settings::setWorkDirectory(const QString& directory) {
    if (update(kWorkDirectory, m_workDirectory, QDir::toNativeSeparators(directory.trimmed()))) {
        Q_EMIT workDirectoryChanged();
    }
}

void Settings::setAllowedOwner(const QString& owner) {
    if (update(kAllowedOwner, m_allowedOwner, owner.trimmed())) {
        Q_EMIT allowedOwnerChanged();
    }
}

void Settings::setAllowedRepositories(const QStringList& repositories) {
    if (update(kAllowedRepositories, m_allowedRepositories, repositories)) {
        Q_EMIT allowedRepositoriesChanged();
    }
}

void Settings::addAllowedRepository(const QString& repository) {
    const QString name = repository.trimmed();
    if (name.isEmpty() || m_allowedRepositories.contains(name)) {
        return;
    }
    QStringList list = m_allowedRepositories;
    list.append(name);
    setAllowedRepositories(list);
}

void Settings::removeAllowedRepository(const QString& repository) {
    QStringList list = m_allowedRepositories;
    if (list.removeAll(repository) > 0) {
        setAllowedRepositories(list);
    }
}

void Settings::setAllowedRefs(const QString& pattern) {
    if (update(kAllowedRefs, m_allowedRefs, pattern.trimmed())) {
        Q_EMIT allowedRefsChanged();
    }
}

void Settings::setRefuseAutomatically(bool on) {
    if (update(kRefuseAutomatically, m_refuseAutomatically, on)) {
        Q_EMIT refuseAutomaticallyChanged();
    }
}

QString Settings::locateSigntool() {
    const QString kits = QStringLiteral("C:/Program Files (x86)/Windows Kits/10/bin");
    QString best;
    const QDir dir(kits);
    // Version directories sort ascending by name; the last existing x64 signtool wins.
    const QStringList versions = dir.entryList({QStringLiteral("10.*")}, QDir::Dirs, QDir::Name);
    for (const QString& version : versions) {
        const QString candidate =
            kits + QLatin1Char('/') + version + QStringLiteral("/x64/signtool.exe");
        if (QFileInfo::exists(candidate)) {
            best = candidate;
        }
    }
    return QDir::toNativeSeparators(best);
}
