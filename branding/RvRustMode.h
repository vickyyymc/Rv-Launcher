// RV Launcher: satu klik untuk Mesin Rust (Horizon) di Windows x64.
// File game diambil dari server Mojang, hanya untuk akun Microsoft yang memiliki Minecraft Java.
#pragma once

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QDirIterator>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QList>
#include <QMessageBox>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QProgressBar>
#include <QPushButton>
#include <QSaveFile>
#include <QVBoxLayout>
#include <functional>

#include "Application.h"
#include "MMCZip.h"
#include "minecraft/auth/AccountList.h"
#include "minecraft/auth/AuthFlow.h"
#include "minecraft/auth/MinecraftAccount.h"

namespace rv {

struct Item {
    QString url;
    QString path;
    QByteArray hash;  // hex SHA-1 atau SHA-256, boleh kosong
};

inline bool matches(const QByteArray& data, const QByteArray& hash)
{
    if (hash.isEmpty())
        return true;
    auto kind = hash.size() == 40 ? QCryptographicHash::Sha1 : QCryptographicHash::Sha256;
    return QCryptographicHash::hash(data, kind).toHex() == hash.toLower();
}

inline QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

struct Window {
    QDialog dialog;
    QLabel* label;
    QProgressBar* bar;
    bool canceled = false;

    explicit Window(QWidget* parent) : dialog(parent)
    {
        dialog.setObjectName(QStringLiteral("ProgressDialog"));
        dialog.setWindowTitle(QStringLiteral("Mesin Rust"));
        dialog.setModal(true);
        dialog.setMinimumSize(520, 220);
        auto* layout = new QVBoxLayout(&dialog);
        label = new QLabel(&dialog);
        label->setWordWrap(true);
        bar = new QProgressBar(&dialog);
        auto* cancel = new QPushButton(QStringLiteral("Batal"), &dialog);
        layout->addStretch();
        layout->addWidget(label);
        layout->addWidget(bar);
        layout->addWidget(cancel, 0, Qt::AlignRight);
        QObject::connect(cancel, &QPushButton::clicked, &dialog, &QDialog::reject);
        QObject::connect(&dialog, &QDialog::rejected, &dialog, [this] { canceled = true; });
        dialog.show();
    }

    void step(const QString& text)
    {
        label->setText(text);
        bar->setRange(0, 1000);
        bar->setValue(0);
    }
};

// Mengunduh banyak file sekaligus; file yang sudah benar dilewati.
inline bool download(QNetworkAccessManager* net, Window& window, const QList<Item>& items, QString& error)
{
    QEventLoop loop;
    int next = 0, active = 0, done = 0;
    bool failed = false;
    QList<QNetworkReply*> replies;
    std::function<void(int, int)> fetch;
    std::function<void()> fill;

    fetch = [&](int index, int tries) {
        const Item item = items[index];
        QNetworkRequest request{ QUrl(item.url) };
        request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("RVLauncher"));
        request.setTransferTimeout(60000);
        QNetworkReply* reply = net->get(request);
        replies.append(reply);
        ++active;
        if (items.size() == 1) {
            QObject::connect(reply, &QNetworkReply::downloadProgress, &window.dialog, [&window](qint64 got, qint64 total) {
                if (total > 0)
                    window.bar->setValue(static_cast<int>(got * 1000 / total));
            });
        }
        QObject::connect(reply, &QNetworkReply::finished, &loop, [&, reply, item, index, tries] {
            replies.removeOne(reply);
            --active;
            reply->deleteLater();
            const bool ok = reply->error() == QNetworkReply::NoError;
            const QByteArray data = ok ? reply->readAll() : QByteArray();
            if (!failed && !window.canceled) {
                if (ok && matches(data, item.hash)) {
                    QDir().mkpath(QFileInfo(item.path).absolutePath());
                    QSaveFile file(item.path);
                    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() || !file.commit()) {
                        failed = true;
                        error = QStringLiteral("Gagal menyimpan file: ") + item.path;
                    }
                    ++done;
                    if (items.size() > 1)
                        window.bar->setValue(done * 1000 / items.size());
                } else if (tries < 3) {
                    fetch(index, tries + 1);
                } else {
                    failed = true;
                    error = QStringLiteral("Unduhan gagal: ") + item.url;
                }
            }
            fill();
        });
    };

    fill = [&] {
        while (!failed && !window.canceled && active < 12 && next < items.size()) {
            const Item& item = items[next];
            if (!item.hash.isEmpty() && QFile::exists(item.path) && matches(readFile(item.path), item.hash)) {
                ++next;
                ++done;
                continue;
            }
            fetch(next++, 1);
        }
        if (active == 0)
            loop.quit();
    };

    auto stop = QObject::connect(&window.dialog, &QDialog::rejected, &loop, [&] {
        const auto copy = replies;
        for (auto* reply : copy)
            reply->abort();
    });
    fill();
    if (active > 0)
        loop.exec();
    QObject::disconnect(stop);
    return !failed && !window.canceled;
}

inline bool getJson(QNetworkAccessManager* net, Window& window, const Item& item, QJsonDocument& out, QString& error)
{
    if (!download(net, window, { item }, error))
        return false;
    out = QJsonDocument::fromJson(readFile(item.path));
    if (out.isNull())
        error = QStringLiteral("Data tidak terbaca: ") + item.url;
    return !out.isNull();
}

inline QString findFile(const QString& dir, const QString& name)
{
    QDirIterator it(dir, { name }, QDir::Files, QDirIterator::Subdirectories);
    return it.hasNext() ? it.next() : QString();
}

// Aturan library Mojang untuk Windows.
inline bool allowed(const QJsonObject& library)
{
    const QJsonArray rules = library[QStringLiteral("rules")].toArray();
    bool result = rules.isEmpty();
    for (const auto& value : rules) {
        const QJsonObject rule = value.toObject();
        const QString os = rule[QStringLiteral("os")].toObject()[QStringLiteral("name")].toString();
        if (os.isEmpty() || os == QStringLiteral("windows"))
            result = rule[QStringLiteral("action")].toString() == QStringLiteral("allow");
    }
    return result;
}

inline bool prepare(QNetworkAccessManager* net, Window& window, const QString& base, QString& client, QString& resources, QString& error)
{
    const QString engine = base + QStringLiteral("/engine");
    const QString game = base + QStringLiteral("/game");
    const QString cache = base + QStringLiteral("/cache");

    // 1. Mesin Horizon
    client = findFile(engine, QStringLiteral("horizon-client.exe"));
    if (client.isEmpty() || findFile(engine, QStringLiteral("horizon-prepare.exe")).isEmpty()) {
        const QString release = QStringLiteral("https://github.com/horizon-rust/horizon/releases/download/nightly/");
        const QString zipName = QStringLiteral("horizon-windows-x64.zip");
        window.step(QStringLiteral("1/4 Mengunduh Mesin Rust..."));
        QFile::remove(cache + QStringLiteral("/SHA256SUMS"));
        if (!download(net, window, { { release + QStringLiteral("SHA256SUMS"), cache + QStringLiteral("/SHA256SUMS"), {} } }, error))
            return false;
        QByteArray sum;
        for (const QByteArray& line : readFile(cache + QStringLiteral("/SHA256SUMS")).split('\n')) {
            if (line.trimmed().endsWith(zipName.toUtf8()))
                sum = line.left(64);
        }
        if (sum.size() != 64) {
            error = QStringLiteral("Checksum Mesin Rust tidak ditemukan.");
            return false;
        }
        const QString zip = cache + QStringLiteral("/") + zipName;
        if (!download(net, window, { { release + zipName, zip, sum } }, error))
            return false;
        window.label->setText(QStringLiteral("1/4 Mengekstrak Mesin Rust, tunggu sebentar..."));
        QCoreApplication::processEvents();
        static_cast<void>(MMCZip::extractDir(zip, engine));
        client = findFile(engine, QStringLiteral("horizon-client.exe"));
    }
    const QString preparer = findFile(engine, QStringLiteral("horizon-prepare.exe"));
    if (client.isEmpty() || preparer.isEmpty()) {
        error = QStringLiteral("Mesin Rust gagal diekstrak.");
        return false;
    }
    const QString lockPath = QFileInfo(preparer).absolutePath() + QStringLiteral("/research-lock.json");
    const QString version = QJsonDocument::fromJson(readFile(lockPath))
                                .object()[QStringLiteral("minecraft")]
                                .toObject()[QStringLiteral("version")]
                                .toString();
    if (version.isEmpty()) {
        error = QStringLiteral("Versi Minecraft untuk mesin ini tidak diketahui.");
        return false;
    }
    resources = base + QStringLiteral("/prepared/") + version;
    if (QProcess::execute(preparer, { QStringLiteral("--check"), QStringLiteral("--output"), resources }) == 0)
        return true;

    // 2. Java 25
    QString javac = findFile(base + QStringLiteral("/java"), QStringLiteral("javac.exe"));
    if (javac.isEmpty()) {
        window.step(QStringLiteral("2/4 Mengunduh Java 25..."));
        const QString meta = cache + QStringLiteral("/java.json");
        QFile::remove(meta);
        QJsonDocument doc;
        const QString api = QStringLiteral(
            "https://api.adoptium.net/v3/assets/latest/25/hotspot?architecture=x64&image_type=jdk&os=windows&vendor=eclipse");
        if (!getJson(net, window, { api, meta, {} }, doc, error))
            return false;
        const QJsonObject package = doc.array().at(0).toObject()[QStringLiteral("binary")].toObject()[QStringLiteral("package")].toObject();
        const QString zip = cache + QStringLiteral("/jdk25.zip");
        const QByteArray sum = package[QStringLiteral("checksum")].toString().toLatin1();
        if (sum.isEmpty() || !download(net, window, { { package[QStringLiteral("link")].toString(), zip, sum } }, error)) {
            if (error.isEmpty())
                error = QStringLiteral("Java 25 tidak ditemukan.");
            return false;
        }
        window.label->setText(QStringLiteral("2/4 Mengekstrak Java, tunggu sebentar..."));
        QCoreApplication::processEvents();
        static_cast<void>(MMCZip::extractDir(zip, base + QStringLiteral("/java")));
        javac = findFile(base + QStringLiteral("/java"), QStringLiteral("javac.exe"));
        if (javac.isEmpty()) {
            error = QStringLiteral("Java gagal diekstrak.");
            return false;
        }
    }

    // 3. File Minecraft resmi
    window.step(QStringLiteral("3/4 Mengunduh Minecraft ") + version + QStringLiteral(" dari Mojang..."));
    const QString manifestPath = cache + QStringLiteral("/manifest.json");
    QFile::remove(manifestPath);
    QJsonDocument manifest;
    if (!getJson(net, window, { QStringLiteral("https://piston-meta.mojang.com/mc/game/version_manifest_v2.json"), manifestPath, {} }, manifest,
                 error))
        return false;
    Item versionItem;
    for (const auto& value : manifest.object()[QStringLiteral("versions")].toArray()) {
        const QJsonObject entry = value.toObject();
        if (entry[QStringLiteral("id")].toString() == version) {
            versionItem = { entry[QStringLiteral("url")].toString(),
                            game + QStringLiteral("/versions/%1/%1.json").arg(version),
                            entry[QStringLiteral("sha1")].toString().toLatin1() };
        }
    }
    if (versionItem.url.isEmpty()) {
        error = QStringLiteral("Versi tidak ada di server Mojang: ") + version;
        return false;
    }
    QJsonDocument versionDoc;
    if (!getJson(net, window, versionItem, versionDoc, error))
        return false;
    const QJsonObject info = versionDoc.object();
    const QJsonObject downloads = info[QStringLiteral("downloads")].toObject();
    const QJsonObject clientJar = downloads[QStringLiteral("client")].toObject();
    const QJsonObject serverJar = downloads[QStringLiteral("server")].toObject();
    const QString server = cache + QStringLiteral("/server-") + version + QStringLiteral(".jar");

    QList<Item> files;
    files.append({ clientJar[QStringLiteral("url")].toString(), game + QStringLiteral("/versions/%1/%1.jar").arg(version),
                   clientJar[QStringLiteral("sha1")].toString().toLatin1() });
    files.append({ serverJar[QStringLiteral("url")].toString(), server, serverJar[QStringLiteral("sha1")].toString().toLatin1() });
    for (const auto& value : info[QStringLiteral("libraries")].toArray()) {
        const QJsonObject library = value.toObject();
        const QJsonObject artifact = library[QStringLiteral("downloads")].toObject()[QStringLiteral("artifact")].toObject();
        if (allowed(library) && !artifact.isEmpty()) {
            files.append({ artifact[QStringLiteral("url")].toString(),
                           game + QStringLiteral("/libraries/") + artifact[QStringLiteral("path")].toString(),
                           artifact[QStringLiteral("sha1")].toString().toLatin1() });
        }
    }
    const QJsonObject index = info[QStringLiteral("assetIndex")].toObject();
    QJsonDocument assets;
    if (!getJson(net, window,
                 { index[QStringLiteral("url")].toString(),
                   game + QStringLiteral("/assets/indexes/") + index[QStringLiteral("id")].toString() + QStringLiteral(".json"),
                   index[QStringLiteral("sha1")].toString().toLatin1() },
                 assets, error))
        return false;
    const QJsonObject objects = assets.object()[QStringLiteral("objects")].toObject();
    for (auto it = objects.begin(); it != objects.end(); ++it) {
        const QString hash = it.value().toObject()[QStringLiteral("hash")].toString();
        const QString path = hash.left(2) + QStringLiteral("/") + hash;
        files.append({ QStringLiteral("https://resources.download.minecraft.net/") + path,
                       game + QStringLiteral("/assets/objects/") + path, hash.toLatin1() });
    }
    window.bar->setValue(0);
    if (!download(net, window, files, error))
        return false;

    // 4. Menyiapkan data untuk mesin Rust
    window.step(QStringLiteral("4/4 Menyiapkan data game (bisa beberapa menit)..."));
    QProcess process;
    QByteArray errors, reported;
    QEventLoop loop;
    QObject::connect(&process, &QProcess::readyReadStandardOutput, &window.dialog, [&] {
        while (process.canReadLine()) {
            const QJsonObject line = QJsonDocument::fromJson(process.readLine()).object();
            if (line.contains(QStringLiteral("fraction")))
                window.bar->setValue(static_cast<int>(line[QStringLiteral("fraction")].toDouble() * 1000));
            if (line.contains(QStringLiteral("message")))
                window.label->setText(QStringLiteral("4/4 ") + line[QStringLiteral("message")].toString());
            if (line.contains(QStringLiteral("error")))
                reported = line[QStringLiteral("error")].toString().toUtf8();
        }
    });
    QObject::connect(&process, &QProcess::readyReadStandardError, &window.dialog,
                     [&] { errors = (errors + process.readAllStandardError()).right(1500); });
    QObject::connect(&process, &QProcess::finished, &loop, &QEventLoop::quit);
    QObject::connect(&window.dialog, &QDialog::rejected, &process, &QProcess::kill);
    process.start(preparer, { QStringLiteral("--prepare"), QStringLiteral("--minecraft-dir"), game, QStringLiteral("--server-jar"), server,
                              QStringLiteral("--java-home"), QFileInfo(javac).absolutePath() + QStringLiteral("/.."),
                              QStringLiteral("--output"), resources, QStringLiteral("--complete"), QStringLiteral("--progress"),
                              QStringLiteral("json") });
    if (!process.waitForStarted()) {
        error = QStringLiteral("Penyiapan data tidak bisa dijalankan.");
        return false;
    }
    if (process.state() != QProcess::NotRunning)
        loop.exec();
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        error = QStringLiteral("Penyiapan gagal:\n") + QString::fromUtf8(reported.isEmpty() ? errors : reported);
        return false;
    }
    return !window.canceled;
}

inline void startRustMode(QWidget* parent, QNetworkAccessManager* net)
{
    static bool running = false;
    if (running)
        return;
    const QString title = QStringLiteral("Mesin Rust");
    auto account = APPLICATION->accounts()->defaultAccount();
    if (!account || account->accountType() != AccountType::MSA) {
        QMessageBox::information(parent, title,
                                 QStringLiteral("Login akun Microsoft lewat menu Accounts, lalu jadikan akun default."));
        return;
    }
    running = true;
    struct Guard {
        ~Guard() { running = false; }
    } guard;

    Window window(parent);
    window.step(QStringLiteral("Memeriksa akun Microsoft..."));
    {
        auto task = account->refresh();
        QEventLoop loop;
        bool finished = false;
        QObject::connect(task.get(), &Task::finished, &loop, [&] {
            finished = true;
            loop.quit();
        });
        QObject::connect(&window.dialog, &QDialog::rejected, &loop, &QEventLoop::quit);
        if (!task->isRunning())
            task->start();
        if (!finished)
            loop.exec();
    }
    if (window.canceled)
        return;
    if (!account->ownsMinecraft() || !account->hasProfile() || account->accountState() != AccountState::Online) {
        QMessageBox::warning(parent, title,
                             QStringLiteral("Akun tidak bisa diverifikasi memiliki Minecraft Java. Cek internet atau login ulang."));
        return;
    }

    const QString base = QCoreApplication::applicationDirPath() + QStringLiteral("/rust-engine");
    QString client, resources, error;
    if (!prepare(net, window, base, client, resources, error)) {
        if (!window.canceled)
            QMessageBox::warning(parent, title, error);
        return;
    }

    const QString instance = base + QStringLiteral("/instance");
    QDir().mkpath(instance);
    const QString session = base + QStringLiteral("/session.json");
    const QJsonObject data{ { QStringLiteral("name"), account->profileName() },
                            { QStringLiteral("uuid"), account->profileId() },
                            { QStringLiteral("access_token"), account->accessToken() },
                            { QStringLiteral("user_type"), QStringLiteral("msa") } };
    QFile::remove(session);
    QFile file(session);
    const bool written = file.open(QIODevice::WriteOnly) && file.write(QJsonDocument(data).toJson()) > 0;
    file.close();
    if (!written ||
        !QProcess::startDetached(client,
                                 { QStringLiteral("--resources"), resources, QStringLiteral("--game-dir"), instance,
                                   QStringLiteral("--home"), instance, QStringLiteral("--session-file"), session },
                                 QFileInfo(client).absolutePath())) {
        QFile::remove(session);
        QMessageBox::warning(parent, title, QStringLiteral("Game gagal dijalankan."));
    }
}

}  // namespace rv
