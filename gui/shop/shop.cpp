#include "shop.hpp"
#include <nexus_version.h>

#include <QSet>
#include <nexus/system/compression.hpp>
#include <nexus/system/process.hpp>
#include <nexus/system/transaction_log.hpp>
#include <nexus/system/update.hpp>
#include <nexus/system/json.hpp>

#include <QClipboard>
#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLocale>
#include <QMetaObject>
#include <QUrl>

#include <algorithm>
#include <map>

#include <malloc.h>

using nexus::system::CatalogueApp;
using nexus::system::ShopEntry;

namespace {

QString q(const std::string& text) {
    return QString::fromStdString(text);
}

QString env(const char* name, const QString& fallback) {
    const QByteArray value = qgetenv(name);
    return value.isEmpty() ? fallback : QString::fromLocal8Bit(value);
}

QString sourceName(const std::string& source) {
    return QString::fromStdString(nexus::system::sourceLabel(source));
}

// What each source is, for the Sources page. Plain facts, the same
// ones the comparison uses.
QString sourceAbout(const std::string& source) {
    if (source == "flathub") {
        return QStringLiteral(
            "Apps packaged as Flatpaks, by their developers (verified) or "
            "by volunteers. They run apart from the system and need no "
            "restart.");
    }
    if (source == "fedora") {
        return QStringLiteral(
            "Fedora's own packages, built and signed by Fedora. Added to "
            "the system image; they work after a restart.");
    }
    if (source == "rpmfusion-nonfree") {
        return QStringLiteral(
            "RPM Fusion's packages of software that is not open source "
            "(Steam, NVIDIA drivers...). Community-run, signed by RPM "
            "Fusion. Added to the system image.");
    }
    return QStringLiteral(
        "RPM Fusion: open-source software Fedora cannot ship, mostly "
        "for patent reasons (codecs, players). Community-run, signed by "
        "RPM Fusion. Added to the system image.");
}

// When a catalogue file was written, in words.
QString age(const QString& path) {
    const QFileInfo info(path);
    if (!info.exists()) {
        return {};
    }
    const QDateTime when = info.lastModified();
    const qint64 days = when.daysTo(QDateTime::currentDateTime());
    if (days == 0) {
        return QStringLiteral("today");
    }
    if (days == 1) {
        return QStringLiteral("yesterday");
    }
    return QLocale(QLocale::English).toString(when.date(), "d MMMM");
}

// The apps Home opens with. Chosen by the Nexus project, and said so
// on the page: there is no download count or rating behind them.
const std::vector<std::string>& pickKeys() {
    static const std::vector<std::string> keys = {
        "com.obsproject.studio", "org.videolan.vlc",
        "org.libreoffice.libreoffice", "org.geogebra.geogebra",
        "org.gimp.gimp", "org.kde.krita",
        "org.inkscape.inkscape", "org.kde.kdenlive",
        // 0.2.19 (David, 26 Nov): left out of the KDE image, offered
        // here -- backups, and Chinese, Japanese and Korean text.
        "org.gnome.dejadup", "org.fedoraproject.google-noto-sans-cjk-fonts",
    };
    return keys;
}

}

Shop::Shop(QObject* parent) : QObject(parent) {
    // Paths can be pointed elsewhere, for testing on another machine.
    // Every system catalogue installed: Fedora's (appstream-data) and
    // RPM Fusion's (rpmfusion-*-appstream-data), side by side in
    // xml/, with their icons in icons/<origin>/.
    swcatalog_ = env("NEXUS_SHOP_SWCATALOG", "/usr/share/swcatalog");
    flathubDir_ = env("NEXUS_SHOP_FLATHUB",
        "/var/lib/flatpak/appstream/flathub/x86_64/active");

    // Movement where the desktop is meant to show off (KDE), stillness
    // on minimal. NEXUS_SHOP_MOTION=1 or 0 decides it either way.
    const QByteArray forced = qgetenv("NEXUS_SHOP_MOTION");
    if (!forced.isEmpty()) {
        motion_ = forced == "1";
    } else {
        motion_ = qgetenv("XDG_CURRENT_DESKTOP").contains("KDE");
    }
}

Shop::~Shop() {
    if (worker_.joinable()) {
        worker_.join();
    }
    if (checker_.joinable()) {
        checker_.join();
    }
    if (job_ != nullptr) {
        // A change in progress is left to finish on its own: killing
        // flatpak half-way is worse than letting it complete.
        job_->disconnect(this);
        job_->setParent(nullptr);
    }
}

void Shop::readInstalled(QSet<QString>& flatpaks,
                         QHash<QString, QString>& names,
                         QSet<QString>& packages) const {
    flatpaks.clear();
    names.clear();
    packages.clear();
    const auto listed = nexus::system::runCommand(
        "flatpak list --app --columns=application,name 2>/dev/null", false);
    for (const auto& line : listed.lines) {
        const QStringList fields = q(line).split('\t');
        const QString id = fields.value(0).trimmed();
        if (id.isEmpty()) {
            continue;
        }
        flatpaks.insert(id);
        names.insert(id, fields.value(1).trimmed());
    }
    const auto rpms = nexus::system::runCommand(
        "rpm -qa --qf '%{NAME}\\n' 2>/dev/null", false);
    for (const auto& line : rpms.lines) {
        packages.insert(q(line).trimmed());
    }
}

void Shop::start() {
    // Reading 77 MB of XML takes a second or two on the Asus; the
    // window shows while it happens.
    worker_ = std::thread([this] { load(); });
}

void Shop::refreshLists() {
    if (loading_) {
        return;
    }
    if (worker_.joinable()) {
        worker_.join();
    }
    loading_ = true;
    forceRefresh_ = true;
    emit changed();
    worker_ = std::thread([this] { load(); });
}

void Shop::load() {
    auto loaded = std::make_unique<Loaded>();
    const QString flathubFile = flathubDir_ + "/appstream.xml.gz";

    // Flathub's catalogue is only downloaded when asked. Once a day is
    // enough: it is the list of apps, not the apps. No password: it
    // goes through Flatpak's own helper, which allows it.
    const QFileInfo flathubInfo(flathubFile);
    QString flathubNote;
    if (qgetenv("NEXUS_SHOP_NO_REFRESH").isEmpty() &&
        (forceRefresh_.exchange(false) || !flathubInfo.exists() ||
         flathubInfo.lastModified().secsTo(QDateTime::currentDateTime()) >
             24 * 3600) &&
        nexus::system::commandExists("flatpak")) {
        const auto ran = nexus::system::runCommand(
            "flatpak update --appstream flathub --noninteractive", true,
            false);
        if (!ran.ran || ran.exitCode != 0) {
            flathubNote = QStringLiteral("could not refresh (offline?)");
        }
    }

    auto readOne = [&](const QString& path, std::string source,
                       bool fromFlathub) {
        QVariantMap state;
        std::string document;
        std::string reason;
        if (fromFlathub && !QFileInfo::exists(path)) {
            state["name"] = QStringLiteral("Flathub");
            state["source"] = QStringLiteral("flathub");
            state["about"] = sourceAbout("flathub");
            state["ready"] = false;
            state["count"] = 0;
            state["detail"] = QStringLiteral("list not downloaded yet") +
                (flathubNote.isEmpty() ? QString() : ", " + flathubNote);
            loaded->sources.push_back(state);
            return;
        }
        if (!nexus::system::readPossiblyCompressed(
                path.toStdString(), document, reason)) {
            state["name"] = QFileInfo(path).fileName();
            state["ready"] = false;
            state["detail"] = q(reason);
            loaded->sources.push_back(state);
            return;
        }
        // Which source a system catalogue is: its origin attribute.
        std::string origin;
        if (!fromFlathub) {
            const std::size_t at = document.find("origin=\"");
            if (at != std::string::npos && at < 2048) {
                const std::size_t end = document.find('"', at + 8);
                origin = document.substr(at + 8, end - at - 8);
            }
            source = nexus::system::catalogueSource(origin);
            if (source.empty() || source == "flathub") {
                return;  // not a source the Shop shows
            }
        }
        std::string error;
        auto apps = nexus::system::parseCatalogue(document, source, error);
        document.clear();
        document.shrink_to_fit();
        if (apps.empty() && error.empty()) {
            return;  // codecs or repository files only
        }

        state["name"] = sourceName(source);
        state["source"] = q(source);
        state["about"] = sourceAbout(source);
        state["ready"] = error.empty();
        state["count"] = static_cast<int>(apps.size());
        QString detail = QString::number(apps.size()) +
            QStringLiteral(" apps, list from ") + age(path);
        if (!error.empty()) {
            detail = QStringLiteral("list damaged: ") + q(error);
        } else if (fromFlathub && !flathubNote.isEmpty()) {
            detail += ", " + flathubNote;
        }
        state["detail"] = detail;
        loaded->sources.push_back(state);
        if (!fromFlathub && !origin.empty()) {
            loaded->iconDirs[source] =
                swcatalog_.toStdString() + "/icons/" + origin;
        }
        for (auto& app : apps) {
            loaded->apps.push_back(std::move(app));
        }
    };

    readOne(flathubFile, "flathub", true);
    QStringList files = QDir(swcatalog_ + "/xml").entryList(
        {"*.xml.gz", "*.xml"}, QDir::Files, QDir::Name);
    for (const QString& file : files) {
        readOne(swcatalog_ + "/xml/" + file, "", false);
    }

    // Grouped only after every app is in place: the entries point
    // into the vector, which must not grow afterwards.
    loaded->entries = nexus::system::groupCatalogue(loaded->apps);

    // What is already here, to say "Installed" instead of offering it.
    readInstalled(loaded->installedFlatpaks, loaded->flatpakNames,
                  loaded->installedPackages);

    Loaded* handed = loaded.release();
    QMetaObject::invokeMethod(this, [this, handed] { finish(handed); },
                              Qt::QueuedConnection);
}

void Shop::finish(Loaded* loaded) {
    data_.reset(loaded);
    sources_ = data_->sources;
    loading_ = false;
    // Reading the lists held 77 MB of XML for a second; hand the freed
    // memory back to the system rather than keep it for nothing.
    ::malloc_trim(0);
    emit changed();
    checkUpdates();
}

QStringList Shop::categories() const {
    QStringList names;
    for (const auto& name : nexus::system::shopCategories()) {
        names << q(name);
    }
    return names;
}

QString Shop::iconFor(const CatalogueApp& app) const {
    if (app.icon.empty() || app.iconSize == 0) {
        return {};
    }
    const QString size = QString::number(app.iconSize) + "x" +
                         QString::number(app.iconSize);
    QString base = flathubDir_ + "/icons";
    if (app.source != "flathub") {
        if (!data_) {
            return {};
        }
        const auto found = data_->iconDirs.find(app.source);
        if (found == data_->iconDirs.end()) {
            return {};
        }
        base = q(found->second);
    }
    const QString path = base + "/" + size + "/" + q(app.icon);
    return QFileInfo::exists(path)
        ? QUrl::fromLocalFile(path).toString() : QString();
}

bool Shop::installed(const CatalogueApp& app) const {
    if (!data_) {
        return false;
    }
    return app.source == "flathub"
        ? data_->installedFlatpaks.contains(q(app.package))
        : data_->installedPackages.contains(q(app.package));
}

QVariantMap Shop::summary(const ShopEntry& entry) const {
    QVariantMap item;
    const CatalogueApp& first = entry.first();
    QStringList sources;
    bool verified = false;
    bool isInstalled = false;
    QString icon;

    for (const CatalogueApp* offer : entry.offers) {
        sources << sourceName(offer->source);
        verified = verified || offer->verified;
        isInstalled = isInstalled || installed(*offer);
        if (icon.isEmpty()) {
            icon = iconFor(*offer);
        }
    }

    item["key"] = q(entry.key);
    item["name"] = q(first.name);
    item["summary"] = q(first.summary);
    item["icon"] = icon;
    item["sources"] = sources.join(QStringLiteral(" · "));
    item["sourceCount"] = static_cast<int>(entry.offers.size());
    item["verified"] = verified;
    item["installed"] = isInstalled;
    return item;
}

const ShopEntry* Shop::find(const QString& key) const {
    if (!data_) {
        return nullptr;
    }
    const std::string wanted = key.toStdString();
    for (const ShopEntry& entry : data_->entries) {
        if (entry.key == wanted) {
            return &entry;
        }
    }
    return nullptr;
}

QVariantList Shop::search(const QString& query) const {
    QVariantList list;
    if (!data_) {
        return list;
    }
    for (std::size_t index : nexus::system::searchCatalogue(
             data_->entries, query.toStdString(), 80)) {
        list << summary(data_->entries[index]);
    }
    return list;
}

QVariantList Shop::inCategory(const QString& category) const {
    QVariantList list;
    if (!data_) {
        return list;
    }
    const std::string wanted = category.toStdString();
    std::vector<const ShopEntry*> found;
    for (const ShopEntry& entry : data_->entries) {
        if (nexus::system::shopCategory(entry.first().categories) == wanted) {
            found.push_back(&entry);
        }
    }
    // Alphabetical: there is no download count or rating to rank by,
    // and inventing one would be the first untrue thing in the Shop.
    std::sort(found.begin(), found.end(),
        [](const ShopEntry* a, const ShopEntry* b) {
            return QString::compare(q(a->first().name), q(b->first().name),
                                    Qt::CaseInsensitive) < 0;
        });
    for (const ShopEntry* entry : found) {
        list << summary(*entry);
    }
    return list;
}

QVariantList Shop::picks() const {
    QVariantList list;
    for (const std::string& key : pickKeys()) {
        if (const ShopEntry* entry = find(q(key))) {
            list << summary(*entry);
        }
    }
    return list;
}

QVariantMap Shop::details(const QString& key) const {
    QVariantMap map;
    const ShopEntry* entry = find(key);
    if (entry == nullptr) {
        return map;
    }

    map = summary(*entry);

    // Text comes from whichever source has the most of it.
    const CatalogueApp* richest = &entry->first();
    for (const CatalogueApp* offer : entry->offers) {
        if (offer->description.size() > richest->description.size()) {
            richest = offer;
        }
    }
    map["description"] = q(richest->description);

    QString developer;
    QString homepage;
    QString license;
    QStringList screenshots;
    for (const CatalogueApp* offer : entry->offers) {
        if (developer.isEmpty()) developer = q(offer->developer);
        if (homepage.isEmpty()) homepage = q(offer->homepage);
        if (license.isEmpty()) license = q(offer->license);
        if (screenshots.isEmpty()) {
            for (const auto& shot : offer->screenshots) {
                // https only: a plain http:// address tells whoever is on
                // the network which app you are looking at, and lets them
                // swap the picture (0.1.84, outside review).
                // Only Flathub's and Fedora's own servers (0.2.9, outside
                // audit S-4): any other host would learn who looked.
                const std::string url = nexus::system::screenshotUrl(shot);
                if (url.empty()) continue;
                screenshots << q(url);
            }
        }
    }
    map["developer"] = developer;
    map["homepage"] = homepage;
    map["license"] = license;
    map["screenshots"] = screenshots;

    const auto suggestion = nexus::system::suggestSource(*entry);
    QStringList reasons;
    for (const auto& reason : suggestion.reasons) {
        reasons << q(reason);
    }
    map["suggested"] = sourceName(suggestion.source);
    map["reasons"] = reasons;
    map["otherNote"] = q(suggestion.otherNote);

    QVariantList offers;
    for (const CatalogueApp* offer : entry->offers) {
        QVariantMap row;
        const bool flathub = offer->source == "flathub";
        row["source"] = sourceName(offer->source);
        row["suggested"] = offer->source == suggestion.source;
        row["kind"] = q(nexus::system::sourceKind(*offer));
        row["restart"] = q(nexus::system::sourceRestart(*offer));
        row["verified"] = offer->verified;
        row["who"] = q(nexus::system::sourcePackager(*offer));
        row["installed"] = installed(*offer);
        row["appId"] = flathub ? q(offer->package) : QString();
        row["flathub"] = flathub;
        // What to type until the Shop installs by itself (step 2).
        // Fedora packages go through nexus, which shows its plan and
        // changes nothing without --apply.
        // The name is someone else's text, pasted into a root shell:
        // shown only when it is shaped like a name (0.2.9, outside audit
        // S-3); otherwise no command, and no Copy button.
        const bool nameOk = flathub ? nexus::system::isFlatpakId(offer->package)
                                    : nexus::system::isPackageName(offer->package);
        row["command"] = !nameOk ? QString()
            : flathub
            ? QStringLiteral("nexus app install ") + q(offer->package) +
                  QStringLiteral(" --apply")
            : QStringLiteral("sudo nexus install ") + q(offer->package) +
                  QStringLiteral(" --apply");
        offers << row;
    }
    map["offers"] = offers;
    return map;
}

// ---------------------------------------------------------------- updates

int Shop::updateCount() const {
    int count = updates_.value("apps").toList().size();
    if (updates_.value("system").toString() == "new") {
        count += 1;
    }
    return count;
}

void Shop::checkUpdates() {
    if (checking_.exchange(true)) {
        return;
    }
    if (checker_.joinable()) {
        checker_.join();
    }
    QVariantMap state = updates_;
    state["state"] = QStringLiteral("checking");
    updates_ = state;
    emit updatesChanged();

    // The same check as `nexus update`, so the Shop and the terminal
    // can never disagree. A few seconds: it asks the registry.
    checker_ = std::thread([this] {
        const auto ran = nexus::system::runCommand(
            "nexus update --lines 2>/dev/null", false, false);
        auto* lines = new nexus::system::UpdateLines(
            nexus::system::parseUpdateLines(ran.text));
        const bool ok = ran.ran && ran.exitCode == 0;
        QMetaObject::invokeMethod(this, [this, lines, ok] {
            std::unique_ptr<nexus::system::UpdateLines> owned(lines);
            QVariantMap state;
            state["state"] = ok ? QStringLiteral("ready")
                                : QStringLiteral("error");
            state["running"] = q(owned->running);
            state["runningDay"] = q(owned->runningDay);
            state["staged"] = q(owned->staged);
            state["system"] = q(owned->system);
            state["version"] = q(owned->version);
            state["day"] = q(owned->day);
            state["diff"] = q(owned->diff);
            QVariantList apps;
            for (const auto& app : owned->apps) {
                QVariantMap row;
                const QString id = q(app.id);
                row["id"] = id;
                row["version"] = q(app.version);
                // Waits for a yes in a terminal (0.2.6, NX-02): the
                // Shop's update leaves it as it is.
                row["held"] = q(app.held);
                row["name"] = id;
                row["icon"] = QString();
                if (const ShopEntry* entry = find(id.toLower())) {
                    const QVariantMap brief = summary(*entry);
                    row["name"] = brief.value("name");
                    row["icon"] = brief.value("icon");
                } else if (data_ && data_->flatpakNames.contains(id)) {
                    row["name"] = data_->flatpakNames.value(id);
                }
                apps << row;
            }
            state["apps"] = apps;
            updates_ = state;
            checking_ = false;
            emit updatesChanged();
        }, Qt::QueuedConnection);
    });
}

// ------------------------------------------------------------------ jobs

void Shop::runJob(const QString& title, const QString& program,
                  const QStringList& arguments) {
    if (job_ != nullptr) {
        return;  // one change at a time
    }
    jobTitle_ = title;
    jobLog_.clear();
    jobResult_.clear();

    job_ = new QProcess(this);
    job_->setProcessChannelMode(QProcess::MergedChannels);
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("LC_ALL", "C.UTF-8");
    job_->setProcessEnvironment(environment);

    connect(job_, &QProcess::readyRead, this, [this] {
        // Flatpak redraws its progress line with \r; each redraw is
        // shown as the newest line.
        QString text = QString::fromLocal8Bit(job_->readAll());
        text.replace('\r', '\n');
        jobLog_ += text;
        QStringList lines = jobLog_.split('\n');
        lines.removeAll(QString());
        if (lines.size() > 200) {
            lines = lines.mid(lines.size() - 200);
        }
        jobLog_ = lines.join('\n');
        emit jobChanged();
    });
    connect(job_, &QProcess::finished, this,
            [this](int code, QProcess::ExitStatus status) {
        const bool ok = status == QProcess::NormalExit && code == 0;
        // pkexec answers 126 when the password window was closed.
        if (code == 126 || code == 127) {
            jobResult_ = QStringLiteral("cancelled");
        } else {
            jobResult_ = ok ? QStringLiteral("done")
                            : QStringLiteral("failed");
        }
        job_->deleteLater();
        job_ = nullptr;
        if (data_) {
            readInstalled(data_->installedFlatpaks, data_->flatpakNames,
                          data_->installedPackages);
        }
        emit jobChanged();
        emit changed();
        checkUpdates();
    });
    connect(job_, &QProcess::errorOccurred, this,
            [this](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart || job_ == nullptr) {
            return;
        }
        jobLog_ += QStringLiteral("\nCould not start: ") + job_->program();
        jobResult_ = QStringLiteral("failed");
        job_->deleteLater();
        job_ = nullptr;
        emit jobChanged();
    });

    emit jobChanged();
    job_->start(program, arguments);
}

// Programs by full path, never through PATH (0.1.82, outside review):
// Fedora's ~/.bashrc puts ~/.local/bin first, `nexus dev` exports
// commands there, and pkexec finds its program through the caller's
// PATH -- so a "nexus" planted in ~/.local/bin would be the one run as
// root after the password. A source build (no /usr/bin/nexus) uses the
// nexus built next to the Shop, still by full path.
namespace {
QString nexusProgram() {
    if (QFileInfo::exists(QStringLiteral("/usr/bin/nexus"))) {
        return QStringLiteral("/usr/bin/nexus");
    }
    const QString built = QDir(QCoreApplication::applicationDirPath())
                              .absoluteFilePath(QStringLiteral("../../cli/nexus"));
    return QFileInfo::exists(built) ? QDir::cleanPath(built) : QStringLiteral("/usr/bin/nexus");
}
}  // namespace

void Shop::install(const QString& appId) {
    if (!nexus::system::isFlatpakId(appId.toStdString())) {
        return;
    }
    // --yes: the dialog showed what the app asks to reach, read from
    // Flathub by readPermissions, and its Install button stays off until
    // it has (0.1.97, round-4 audit L4). nexus reads it again itself and
    // installs nothing if it cannot.
    runJob(QStringLiteral("Installing ") + appId, nexusProgram(),
           {"app", "install", appId, "--apply", "--yes"});
}

void Shop::readPermissions(const QString& appId) {
    if (!nexus::system::isFlatpakId(appId.toStdString())) {
        emit permissionsRead(appId, {}, false);
        return;
    }
    auto* reader = new QProcess(this);
    reader->setProcessChannelMode(QProcess::SeparateChannels);
    connect(reader, &QProcess::finished, this,
            [this, reader, appId](int, QProcess::ExitStatus) {
        QVariantList items;
        bool read = false;
        const QStringList lines =
            QString::fromUtf8(reader->readAllStandardOutput()).split(QLatin1Char('\n'));
        for (const QString& line : lines) {
            const QStringList fields = line.split(QLatin1Char('\t'));
            if (fields.size() == 2 && fields[0] == QLatin1String("state")) {
                read = fields[1] == QLatin1String("read");
            } else if (fields.size() == 3 && fields[0] == QLatin1String("perm")) {
                QVariantMap item;
                item["text"] = fields[2];
                item["broad"] = fields[1] == QLatin1String("broad");
                items << item;
            }
        }
        reader->deleteLater();
        emit permissionsRead(appId, items, read);
    });
    connect(reader, &QProcess::errorOccurred, this,
            [this, reader, appId](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            reader->deleteLater();
            emit permissionsRead(appId, {}, false);
        }
    });
    reader->start(nexusProgram(), {QStringLiteral("app"), QStringLiteral("permissions"), appId});
}

void Shop::remove(const QString& appId) {
    if (!nexus::system::isFlatpakId(appId.toStdString())) {
        return;
    }
    runJob(QStringLiteral("Removing ") + appId, nexusProgram(),
           {"app", "remove", appId, "--apply"});
}

void Shop::updateEverything() {
    // The system half needs root; pkexec asks for the password in a
    // window, the same as sudo asks in a terminal.
    runJob(QStringLiteral("Updating"), QStringLiteral("/usr/bin/pkexec"),
           {nexusProgram(), "update", "--apply", "--yes"});
}

void Shop::clearJob() {
    if (job_ != nullptr) {
        return;
    }
    jobTitle_.clear();
    jobLog_.clear();
    jobResult_.clear();
    emit jobChanged();
}

void Shop::launch(const QString& appId) const {
    if (nexus::system::isFlatpakId(appId.toStdString())) {
        QProcess::startDetached(QStringLiteral("/usr/bin/flatpak"),
                                {"run", appId});
    }
}

// ------------------------------------------------------- installed, history

QVariantList Shop::installedApps() const {
    QVariantList list;
    if (!data_) {
        return list;
    }
    QStringList ids = data_->installedFlatpaks.values();
    std::sort(ids.begin(), ids.end(), [this](const QString& a, const QString& b) {
        return QString::compare(data_->flatpakNames.value(a, a),
                                data_->flatpakNames.value(b, b),
                                Qt::CaseInsensitive) < 0;
    });
    for (const QString& id : ids) {
        QVariantMap item;
        if (const ShopEntry* entry = find(id.toLower())) {
            item = summary(*entry);
        } else {
            item["key"] = QString();
            item["name"] = data_->flatpakNames.value(id, id);
            item["summary"] = QString();
            item["icon"] = QString();
        }
        item["appId"] = id;
        list << item;
    }
    return list;
}

// Packages added to the running system version: rpm-ostree's
// "requested" list for the booted deployment. A package installed with
// `nexus install` is "staged" in the log until the restart that brings
// it in; once it is in the running version, it is "applied" -- as
// `nexus history` says. The Shop said "staged" for all of them, days
// later (Asus, 13 October).
static QSet<QString> packagesInRunningSystem() {
    QSet<QString> found;
    if (!nexus::system::commandExists("rpm-ostree")) {
        return found;
    }
    const auto status = nexus::system::runCommand(
        "rpm-ostree status --booted --json 2>/dev/null", false);
    if (!status.ok) {
        return found;
    }
    const auto parsed = nexus::system::parseJson(status.text);
    for (const auto& deployment : parsed.value["deployments"].items) {
        if (deployment["booted"].kind != nexus::system::JsonValue::Kind::Bool ||
            !deployment["booted"].boolean) {
            continue;
        }
        for (const char* key : {"requested-packages", "packages"}) {
            for (const auto& name : deployment[key].items) {
                found.insert(QString::fromStdString(name.asString()));
            }
        }
    }
    return found;
}

QVariantList Shop::history() const {
    QVariantList list;
    auto records = nexus::system::readAllTransactions();
    const QSet<QString> running = packagesInRunningSystem();
    const std::string booted = nexus::system::bootTimestamp();
    // Newest first; at the same second the machine's row stays ahead
    // of one from the person's own log, as readAllTransactions left it.
    std::stable_sort(records.begin(), records.end(),
                     [](const auto& a, const auto& b) { return a.when > b.when; });
    for (const auto& record : records) {
        QVariantMap row;
        const QDateTime when =
            QDateTime::fromString(q(record.when), Qt::ISODate).toLocalTime();
        row["when"] = when.isValid()
            ? QLocale(QLocale::English).toString(when, "d MMMM, HH:mm")
            : q(record.when);
        row["what"] = q(record.request);
        row["resolved"] = q(record.resolved);
        // Root's log alone is this machine's history (0.2.0, ledger
        // I3). A row from the person's own log -- a file they, and any
        // program they ran, can write anything into -- is shown with
        // what it says and marked as theirs. It is never turned into
        // "applied" by what the machine runs now, and never gets the
        // green chip: both would be the Shop vouching for a line Nexus
        // may not have written.
        const bool machines = nexus::system::isMachineRecord(record);
        const bool applied = machines &&
            ((record.outcome == "staged" &&
              (running.contains(q(record.request)) ||
               running.contains(q(record.resolved)))) ||
             nexus::system::updateTookEffect(record, NEXUS_VERSION, booted));
        row["outcome"] = record.unfinished ? QStringLiteral("never finished")
                         : applied         ? QStringLiteral("applied")
                                           : q(record.outcome);
        row["ok"] = machines && (record.succeeded || applied) && !record.unfinished;
        row["own"] = !machines;
        list << row;
    }
    return list;
}

void Shop::copyText(const QString& text) const {
    QGuiApplication::clipboard()->setText(text);
}

void Shop::openLink(const QString& url) const {
    const QUrl target(url);
    // Only web pages: a catalogue is someone else's text.
    if (target.scheme() == "https" || target.scheme() == "http") {
        QDesktopServices::openUrl(target);
    }
}
