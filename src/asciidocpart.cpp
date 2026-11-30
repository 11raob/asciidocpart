// SPDX-FileCopyrightText: 2026 Richard Bennett
// SPDX-License-Identifier: LGPL-2.1-or-later
#include "asciidocpart.hpp"

#include <KActionCollection>
#include <KPluginMetaData>
#include <KStandardAction>
#include <QAction>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QProcess>
#include <QTextBrowser>
#include <QTextDocument>
#include <QScrollBar>
#include <QTimer>
#include <QUrl>
#include <QSet>
#include <QTextBlock>
#include <QTextFragment>
#include <QTextImageFormat>

namespace
{
QStringList missingImageDiagnostics(QTextDocument *document)
{
    QStringList warnings;
    QSet<QString> checkedPaths;

    const QUrl baseUrl = document->baseUrl();

    for (QTextBlock block = document->begin();
         block.isValid();
         block = block.next()) {

        for (QTextBlock::iterator it = block.begin();
             !it.atEnd();
             ++it) {

            const QTextFragment fragment = it.fragment();

            if (!fragment.isValid() ||
                !fragment.charFormat().isImageFormat()) {
                continue;
            }

            const QString imageName =
                fragment.charFormat().toImageFormat().name();

            if (imageName.isEmpty() ||
                imageName.startsWith(QStringLiteral(":/"))) {
                continue;
            }

            const QUrl imageUrl = baseUrl.resolved(QUrl(imageName));

            // Only diagnose local files, not remote URLs or embedded images.
            if (!imageUrl.isLocalFile()) {
                continue;
            }

            const QString path =
                QDir::cleanPath(imageUrl.toLocalFile());

            if (checkedPaths.contains(path)) {
                continue;
            }

            checkedPaths.insert(path);

            if (!QFileInfo(path).isFile()) {
                warnings.append(
                    QStringLiteral("WARNING: Image file not found\n"
                                   "Image: %1\n"
                                   "Resolved path: %2")
                        .arg(imageName, path));
            }
        }
    }

    return warnings;
}
}

AsciiDocPart::AsciiDocPart(QWidget *parentWidget, QObject *parent,
                           const KPluginMetaData &metadata)
    : KParts::ReadOnlyPart(parent, metadata)
    , m_view(new QTextBrowser(parentWidget))
{
    m_view->setOpenExternalLinks(false);
    m_view->setOpenLinks(false);
    setWidget(m_view);

    // Collapse a burst of document changes into a single Asciidoctor invocation.
    m_debounceTimer = new QTimer(this);
    m_debounceTimer->setSingleShot(true);
    m_debounceTimer->setInterval(500);
    connect(m_debounceTimer, &QTimer::timeout, this, &AsciiDocPart::startRender);

    // Let Kate route its Copy shortcut to the preview rather than the source editor.
    auto *copyAction = KStandardAction::copy(m_view, &QTextBrowser::copy, actionCollection());
    copyAction->setEnabled(false);
    connect(m_view, &QTextBrowser::copyAvailable, copyAction, &QAction::setEnabled);
    m_view->addAction(copyAction);

    m_view->setHtml(QStringLiteral("<h2>AsciiDoc preview</h2><p>Open an AsciiDoc document to render it.</p>"));
}

AsciiDocPart::~AsciiDocPart()
{
    m_debounceTimer->stop();
    cancelRender();
}

bool AsciiDocPart::openFile()
{
    QFile file(localFilePath());
    if (!file.open(QIODevice::ReadOnly)) {
        showError(QStringLiteral("Cannot read document"), file.errorString());
        return false;
    }
    return renderAsciiDoc(file.readAll());
}

bool AsciiDocPart::doOpenStream(const QString &mimeType)
{
    const auto mime = QMimeDatabase().mimeTypeForName(mimeType);
    if (!mime.isValid() || mime.name() != QStringLiteral("text/asciidoc")) {
        return false;
    }
    m_streamedData.clear();
    return true;
}

bool AsciiDocPart::doWriteStream(const QByteArray &data)
{
    m_streamedData.append(data);
    return true;
}

bool AsciiDocPart::doCloseStream()
{
    const bool scheduled = renderAsciiDoc(m_streamedData);
    m_streamedData.clear();
    return scheduled;
}

bool AsciiDocPart::closeUrl()
{
    // KParts may close/reopen a stream as part of a refresh. Do not erase the
    // current HTML here: keep it visible until the new render is complete.
    m_debounceTimer->stop();
    cancelRender();
    m_streamedData.clear();
    m_pendingSource.clear();
    m_pendingBaseDirectory.clear();
    return KParts::ReadOnlyPart::closeUrl();
}

void AsciiDocPart::cancelRender()
{
    if (!m_process) {
        return;
    }

    QProcess *old = m_process;
    m_process = nullptr;
    // Disconnect callbacks that would otherwise update the preview with stale output.
    old->disconnect(this);
    if (old->state() != QProcess::NotRunning) {
        old->kill();
    }
    old->deleteLater();
}

void AsciiDocPart::showError(const QString &heading, const QString &detail)
{
    m_view->setHtml(QStringLiteral("<h2>%1</h2><pre style='white-space:pre-wrap'>%2</pre>")
                        .arg(heading.toHtmlEscaped(), detail.toHtmlEscaped()));
}

bool AsciiDocPart::renderAsciiDoc(const QByteArray &source)
{
    // Capture the URL now; Kate can reopen/replace streams later.
    const QUrl documentUrl = url();
    m_pendingBaseDirectory = documentUrl.isLocalFile()
        ? QFileInfo(documentUrl.toLocalFile()).absolutePath()
        : QDir::currentPath();
    m_pendingSource = source;

    // Cancel an outdated process immediately; delay the next invocation.
    cancelRender();
    m_debounceTimer->start();
    return true;
}

void AsciiDocPart::startRender()
{
    const QByteArray source = m_pendingSource;
    const QString baseDirectory = m_pendingBaseDirectory;
    m_pendingSource.clear();
    m_pendingBaseDirectory.clear();

    auto *process = new QProcess(this);
    m_process = process;
    process->setWorkingDirectory(baseDirectory);
    process->setProgram(QStringLiteral("asciidoctor"));
    process->setArguments({QStringLiteral("--safe-mode=safe"),
                           QStringLiteral("--embedded"),
                           QStringLiteral("-a"), QStringLiteral("showtitle"),
                           QStringLiteral("-B"), baseDirectory,
                           QStringLiteral("-o"), QStringLiteral("-"),
                           QStringLiteral("-")});

    // Retain the current source bytes until the process has actually started.
    connect(process, &QProcess::started, this, [this, process, source]() {
        if (m_process != process) {
            return;
        }
        if (process->write(source) < 0) {
            showError(QStringLiteral("Asciidoctor input failed"), process->errorString());
            cancelRender();
            return;
        }
        // EOF is delivered only after Qt flushes all queued input bytes.
        process->closeWriteChannel();
    });

    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (m_process != process) {
            return;
        }
        if (error == QProcess::FailedToStart) {
            showError(QStringLiteral("Unable to start Asciidoctor"), process->errorString());
            cancelRender();
        }
        // A process that starts but later fails is handled by finished().
    });

    // A timeout does not block Kate, even if Asciidoctor takes too long.
    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    timeout->setInterval(8000);
    connect(timeout, &QTimer::timeout, this, [this, process]() {
        if (m_process != process) {
            return;
        }
        showError(QStringLiteral("Asciidoctor timed out"),
                  QStringLiteral("Rendering exceeded eight seconds."));
        cancelRender();
    });

    connect(process, &QProcess::finished, this,
            [this, process, baseDirectory, timeout](int exitCode, QProcess::ExitStatus status) {
        if (m_process != process) {
            return;
        }
        timeout->stop();
        m_process = nullptr;
        const QString diagnostics = QString::fromUtf8(process->readAllStandardError()).trimmed();
        const QByteArray html = process->readAllStandardOutput();
        process->deleteLater();

        if (status != QProcess::NormalExit || exitCode != 0) {
            showError(QStringLiteral("Asciidoctor rendering failed"),
                      diagnostics.isEmpty() ? QStringLiteral("Asciidoctor exited with an error.") : diagnostics);
            return;
        }

        // Keep the original source file as the base for images and relative resources.
        const int oldScroll = m_view->verticalScrollBar()->value();

        m_view->document()->setBaseUrl(
            QUrl::fromLocalFile(baseDirectory + QLatin1Char('/')));

        m_view->setHtml(QString::fromUtf8(html));

        // Detect local image references whose files do not exist.
        const QStringList imageWarnings =
            missingImageDiagnostics(m_view->document());

        QStringList allDiagnostics;

        if (!diagnostics.isEmpty()) {
            allDiagnostics.append(diagnostics);
        }

        allDiagnostics.append(imageWarnings);

        if (!allDiagnostics.isEmpty()) {
            m_view->append(
                QStringLiteral(
                    "<hr/><p><b>Asciidoctor diagnostics</b></p>"
                    "<pre>%1</pre>")
                    .arg(allDiagnostics.join(QStringLiteral("\n\n"))
                             .toHtmlEscaped()));
        }

        m_view->verticalScrollBar()->setValue(oldScroll);
    });

    timeout->start();
    process->start();
}
