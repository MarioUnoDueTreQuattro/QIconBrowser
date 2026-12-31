#include "IconModel.h"

#include <QIcon>
#include <QMimeData>
#include <QFile>
#include <QUrl>
#include <QFileInfo>
namespace qib
{

IconModel::IconModel(QObject *parent) : QAbstractItemModel(parent) {}

QString IconModel::bestPreviewPath(const IconEntry &e)
{
    // Priorità:
    // 1. SVG/SVGZ non-symbolic
    // 2. SVG/SVGZ (anche symbolic)
    // 3. PNG/XPM più grande (non-symbolic)
    // 4. PNG/XPM più grande (anche symbolic)
    // 5. absolutePath

    struct Candidate {
        QString path;
        int priority;   // più basso = meglio
        int size;       // per tie-break tra PNG
    };
    QList<Candidate> cands;

    for (const QString &p : e.allPaths) {
        const QFileInfo fi(p);
        const QString ext = fi.suffix().toLower();
        const bool isSvg = (ext == QStringLiteral("svg")
                            || ext == QStringLiteral("svgz"));
        const bool isSymbolic = fi.completeBaseName()
                                    .endsWith(QStringLiteral("-symbolic"));

        int prio;
        if (isSvg && !isSymbolic)      prio = 0;
        else if (isSvg && isSymbolic)  prio = 1;
        else if (!isSymbolic)          prio = 2;
        else                           prio = 3;

        // Per PNG, stimiamo la taglia dal nome della directory
        // (es. ".../48/foo.png" → 48). Se non troviamo un numero,
        // usiamo la dimensione del file come proxy.
        int sz = 0;
        const QString parentDir = fi.absolutePath().section('/', -1);
        bool ok = false;
        const int parsed = parentDir.toInt(&ok);
        if (ok) sz = parsed;
        else sz = int(fi.size() / 1024); // proxy grezzo

        cands.append({p, prio, sz});
    }

    std::sort(cands.begin(), cands.end(),
              [](const Candidate &a, const Candidate &b) {
                  if (a.priority != b.priority) return a.priority < b.priority;
                  return a.size > b.size;
              });

    return cands.isEmpty() ? e.absolutePath : cands.first().path;
}

void IconModel::setEntries(QList<IconEntry> entries)
{
    beginResetModel();
    m_entries = std::move(entries);
    for (IconEntry &e : m_entries)
    {
        std::sort(e.sizes.begin(), e.sizes.end());
        // 0 (scalable) in fondo
        auto it = std::find(e.sizes.begin(), e.sizes.end(), 0);
        if (it != e.sizes.end() && it != e.sizes.end() - 1)
        {
            e.sizes.erase(it);
            e.sizes.append(0);
        }
    }
    m_iconCache.clear();
    endResetModel();
}

QModelIndex IconModel::index(int row, int column,
    const QModelIndex &parent) const
{
    if (parent.isValid() || row < 0 || row >= m_entries.size() || column != 0)
        return {};
    return createIndex(row, column, nullptr);
}

QModelIndex IconModel::parent(const QModelIndex &) const { return {}; }

int IconModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

int IconModel::columnCount(const QModelIndex &) const { return 1; }

QVariant IconModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size())
        return {};
    const IconEntry &e = m_entries.at(index.row());
    switch (role)
    {
        case Qt::DisplayRole:
            return e.name;
        case Qt::DecorationRole:
            {
                auto it = m_iconCache.find(index.row());
                if (it != m_iconCache.end())
                    return *it;
                // Carica l'icona lazy dal tema. QIcon::fromTheme cercherà nel
                // tema corrente, che l'utente può cambiare dalla UI.
                QIcon icon = QIcon::fromTheme(e.name);
                if (icon.isNull())
                    icon = QIcon(e.absolutePath); // fallback: file diretto
                m_iconCache.insert(index.row(), icon);
                return icon;
            }
        case Qt::ToolTipRole:
            return e.name;
        case NameRole:
            return e.name;
        case CategoryRole:
            return e.category;
        case ContextRole:
            return e.context;
        case ThemeRole:
            return e.theme;
        case RelativePathRole:
            return e.relativePath;
        case AbsolutePathRole:
            return e.absolutePath;
        case ExtensionRole:
            return e.extension;
        case SizesRole:
            {
                QVariantList list;
                for (int s : e.sizes) list << s;
                return list;
            }
        case FormatsRole:
            return QStringList(e.formats.cbegin(), e.formats.cend());
        case ScalableRole:
            return e.scalable;
        case SymbolicRole:
            return e.symbolic;
        case IndexedRole:
            return e.indexed;
        // case EntryRole:
        //     return QVariant::fromValue(&e);
        case EntryRole:
            return index.row();
        default:
            return {};
    }
}

QHash<int, QByteArray> IconModel::roleNames() const
{
    return
    {
        {NameRole, "name"},
        {CategoryRole, "category"},
        {ScalableRole, "scalable"},
        {SymbolicRole, "symbolic"},
    };
}

// IconModel.cpp
QStringList IconModel::mimeTypes() const
{
    return
    {
        QStringLiteral("text/plain"),
        QStringLiteral("text/uri-list"),
        QStringLiteral("image/png"),
        QStringLiteral("image/svg+xml"),
    };
}

QMimeData *IconModel::mimeData(const QModelIndexList &indexes) const
{
    if (indexes.isEmpty())
        return nullptr;
    const QModelIndex &idx = indexes.first();
    if (!idx.isValid() || idx.row() >= m_entries.size())
        return nullptr;
    const IconEntry &e = m_entries.at(idx.row());

    auto *md = new QMimeData;
    md->setText(e.name);

    // URL del file: è quello che i file manager usano per il drop.
    md->setUrls({QUrl::fromLocalFile(e.absolutePath)});

    // Byte dell'icona per editor grafici / altri target.
    QFile f(e.absolutePath);
    if (f.open(QIODevice::ReadOnly)) {
        const QByteArray data = f.readAll();
        if (e.extension == QStringLiteral("svg")
            || e.extension == QStringLiteral("svgz")) {
            md->setData(QStringLiteral("image/svg+xml"), data);
        } else {
            md->setData(QStringLiteral("image/png"), data);
        }
    }
    return md;
}

Qt::ItemFlags IconModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QAbstractItemModel::flags(index);
    if (index.isValid())
        f |= Qt::ItemIsDragEnabled;
    return f;
}
} // namespace qib
