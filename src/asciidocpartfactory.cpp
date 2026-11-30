// SPDX-FileCopyrightText: 2026 Richard Bennett
// SPDX-License-Identifier: LGPL-2.1-or-later
#include "asciidocpartfactory.hpp"
#include "asciidocpart.hpp"

QObject *AsciiDocPartFactory::create(const char *iface, QWidget *parentWidget,
                                     QObject *parent, const QVariantList &args)
{
    Q_UNUSED(iface)
    Q_UNUSED(args)
    return new AsciiDocPart(parentWidget, parent, metaData());
}
