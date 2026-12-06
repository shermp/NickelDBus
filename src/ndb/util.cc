#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <NickelHook.h>
#include "util.h"

extern __attribute__((visibility("hidden"))) int qInitResources();

namespace NDB {

void resolveSymbol(void* libnickel, const char *name, void **fn) {
    if (!(*fn = dlsym(libnickel, name))) {
        nh_log("info... could not load %s", name);
    }
}

void resolveSymbolRTLD(const char *name, void **fn) {
    if (!(*fn = dlsym(RTLD_DEFAULT, name))) {
        nh_log("info... could not load %s", name);
    }
}

void initEmbeddedResources() {
    qInitResources();
}

QByteArray readEmbeddedResource(const char *resourcePath) {
    QFile src(QString::fromLatin1(resourcePath));
    if (!src.open(QIODevice::ReadOnly)) {
        nh_log("NickelDBus: failed to open embedded resource %s", resourcePath);
        return QByteArray();
    }
    return src.readAll();
}

ResourceInstallResult installEmbeddedResource(const char *resourcePath, const char *destPath, mode_t mode) {
    QByteArray desired = readEmbeddedResource(resourcePath);
    if (desired.isEmpty()) {
        return ResourceInstallResult::Error;
    }

    QString dstQPath = QString::fromLatin1(destPath);
    struct stat st;
    if (lstat(destPath, &st) == 0 && S_ISREG(st.st_mode)) {
        QFile dst(dstQPath);
        if (dst.size() == desired.size() && dst.open(QIODevice::ReadOnly)) {
            QByteArray current = dst.readAll();
            dst.close();
            if (current == desired) {
                if ((st.st_mode & 0777) != mode && chmod(destPath, mode) != 0) {
                    nh_log("NickelDBus: failed to chmod %s (%m)", destPath);
                    return ResourceInstallResult::Error;
                }
                return ResourceInstallResult::Unchanged;
            }
        }
    }

    QFileInfo fi(dstQPath);
    QString dirPath = fi.absolutePath();
    QStringList missingDirs;
    for (QString d = dirPath; !d.isEmpty() && d != QStringLiteral("/") && !QFileInfo::exists(d); d = QFileInfo(d).absolutePath()) {
        if (missingDirs.contains(d)) {
            break;
        }
        missingDirs.prepend(d);
    }
    if (!QDir().mkpath(dirPath)) {
        nh_log("NickelDBus: failed to create directory %s", dirPath.toUtf8().constData());
        return ResourceInstallResult::Error;
    }
    for (const QString &d : missingDirs) {
        chmod(d.toUtf8().constData(), 0755);
    }

    QByteArray tmpBytes = QStringLiteral("%1/.%2.tmp").arg(fi.absolutePath(), fi.fileName()).toUtf8();
    const char *tmpPath = tmpBytes.constData();
    int fd = open(tmpPath, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, mode);
    if (fd < 0) {
        nh_log("NickelDBus: failed to create %s (%m)", tmpPath);
        return ResourceInstallResult::Error;
    }
    const char *p = desired.constData();
    ssize_t rem = desired.size();
    bool writeOk = true;
    while (rem > 0) {
        ssize_t n = write(fd, p, static_cast<size_t>(rem));
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            writeOk = false;
            break;
        }
        if (n == 0) {
            writeOk = false;
            break;
        }
        p += n;
        rem -= n;
    }
    if (writeOk && fsync(fd) != 0) {
        writeOk = false;
    }
    if (close(fd) != 0) {
        writeOk = false;
    }
    if (!writeOk || chmod(tmpPath, mode) != 0 || rename(tmpPath, destPath) != 0) {
        nh_log("NickelDBus: failed to install %s to %s (%m)", resourcePath, destPath);
        unlink(tmpPath);
        return ResourceInstallResult::Error;
    }
    nh_log("NickelDBus: provisioned %s (%d bytes)", destPath, static_cast<int>(desired.size()));
    return ResourceInstallResult::Installed;
}

} // namespace NDB
