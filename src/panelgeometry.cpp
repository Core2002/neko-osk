// SPDX-License-Identifier: MIT
#include "panelgeometry.h"

#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QTextStream>

namespace
{
struct PanelThickness {
    int thickness = 0;
    int defaultsThickness = 0;
};

// Plasma stores panel containment configuration in KConfig's
// [Containments][<id>] sections.  Only top-level containment sections matter
// here; sub-sections such as [Applets] are skipped.
QSet<QString> bottomPanelIds(const QString &appletsRcPath)
{
    QSet<QString> ids;
    QFile file(appletsRcPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return ids;
    }

    const QRegularExpression containmentHeader(
        QStringLiteral("^\\[Containments\\]\\[(\\d+)\\]$"));
    QTextStream stream(&file);
    QString currentId;
    QString plugin;
    int location = -1;
    bool inTopLevelContainment = false;

    const auto finishPanel = [&]() {
        if (inTopLevelContainment && !currentId.isEmpty()
            && plugin == QLatin1String("org.kde.panel") && location == 4) {
            ids.insert(currentId);
        }
    };

    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            finishPanel();
            inTopLevelContainment = false;
            plugin.clear();
            location = -1;
            currentId.clear();

            const QRegularExpressionMatch match = containmentHeader.match(line);
            if (match.hasMatch()) {
                currentId = match.captured(1);
                inTopLevelContainment = true;
            }
            continue;
        }

        if (!inTopLevelContainment) {
            continue;
        }

        const int equals = line.indexOf(QLatin1Char('='));
        if (equals <= 0) {
            continue;
        }
        const QString key = line.left(equals).trimmed();
        const QString value = line.mid(equals + 1).trimmed();
        if (key == QLatin1String("plugin")) {
            plugin = value;
        } else if (key == QLatin1String("location")) {
            location = value.toInt();
        }
    }
    finishPanel();
    return ids;
}

QHash<QString, PanelThickness> panelThicknesses(const QString &shellRcPath)
{
    QHash<QString, PanelThickness> result;
    QFile file(shellRcPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return result;
    }

    const QRegularExpression baseHeader(
        QStringLiteral("^\\[PlasmaViews\\]\\[Panel (\\d+)\\]$"));
    const QRegularExpression defaultsHeader(
        QStringLiteral("^\\[PlasmaViews\\]\\[Panel (\\d+)\\]\\[Defaults\\]$"));

    QTextStream stream(&file);
    QString currentId;
    bool inDefaults = false;
    bool inPanel = false;

    while (!stream.atEnd()) {
        const QString line = stream.readLine().trimmed();
        if (line.startsWith(QLatin1Char('['))) {
            inPanel = false;
            inDefaults = false;
            currentId.clear();

            QRegularExpressionMatch match = defaultsHeader.match(line);
            if (match.hasMatch()) {
                currentId = match.captured(1);
                inDefaults = true;
                inPanel = true;
                continue;
            }
            match = baseHeader.match(line);
            if (match.hasMatch()) {
                currentId = match.captured(1);
                inPanel = true;
            }
            continue;
        }

        if (!inPanel) {
            continue;
        }
        const int equals = line.indexOf(QLatin1Char('='));
        if (equals <= 0 || line.left(equals).trimmed() != QLatin1String("thickness")) {
            continue;
        }
        const int thickness = line.mid(equals + 1).trimmed().toInt();
        if (thickness <= 0) {
            continue;
        }
        if (inDefaults) {
            result[currentId].defaultsThickness = thickness;
        } else {
            result[currentId].thickness = thickness;
        }
    }
    return result;
}
} // namespace

int PanelGeometry::bottomInset()
{
    const QString configDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (configDir.isEmpty()) {
        return 10;
    }

    const QString appletsRc = configDir + QStringLiteral("/plasma-org.kde.plasma.desktop-appletsrc");
    const QString shellRc = configDir + QStringLiteral("/plasmashellrc");

    const QSet<QString> bottomPanels = bottomPanelIds(appletsRc);
    if (bottomPanels.isEmpty()) {
        // No bottom panel: keep a small breathing room from the screen edge.
        return 10;
    }

    const QHash<QString, PanelThickness> thicknesses = panelThicknesses(shellRc);
    int panelThickness = 0;
    for (const QString &id : bottomPanels) {
        const PanelThickness info = thicknesses.value(id);
        const int value = info.defaultsThickness > 0 ? info.defaultsThickness : info.thickness;
        panelThickness = qMax(panelThickness, value);
    }

    // KDE's default panel thickness is a sane fallback if the config is
    // unavailable while Plasma is writing it.
    if (panelThickness <= 0) {
        panelThickness = 46;
    }
    return panelThickness + 8;
}
