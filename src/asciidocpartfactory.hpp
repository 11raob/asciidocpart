// SPDX-FileCopyrightText: 2026 Richard Bennett
// SPDX-License-Identifier: LGPL-2.1-or-later
#pragma once

#include <KPluginFactory>

class AsciiDocPartFactory final : public KPluginFactory
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "org.kde.KPluginFactory" FILE "asciidocpart.json")
    Q_INTERFACES(KPluginFactory)

public:
    AsciiDocPartFactory() = default;
    ~AsciiDocPartFactory() override = default;

protected:
    QObject *create(const char *iface, QWidget *parentWidget, QObject *parent,
                    const QVariantList &args) override;
};
