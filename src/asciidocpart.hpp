// SPDX-FileCopyrightText: 2026 Richard Bennett
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <KParts/ReadOnlyPart>
#include <QByteArray>

class KPluginMetaData;
class QProcess;
class QTextBrowser;
class QTimer;

class AsciiDocPart final : public KParts::ReadOnlyPart
{
    Q_OBJECT

public:
    AsciiDocPart(QWidget *parentWidget, QObject *parent, const KPluginMetaData &metadata);
    ~AsciiDocPart() override;

protected:
    bool openFile() override;
    bool doOpenStream(const QString &mimeType) override;
    bool doWriteStream(const QByteArray &data) override;
    bool doCloseStream() override;
    bool closeUrl() override;

private:
    bool renderAsciiDoc(const QByteArray &source);
    void cancelRender();
    void startRender();
    void showError(const QString &heading, const QString &detail);

    QTextBrowser *m_view;
    QByteArray m_streamedData;
    QProcess *m_process = nullptr;
    QTimer *m_debounceTimer = nullptr;
    QByteArray m_pendingSource;
    QString m_pendingBaseDirectory;
};
