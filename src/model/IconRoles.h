#pragma once

#include <Qt>

namespace qib {

    enum IconRole : int {
        NameRole = Qt::UserRole + 1,
        CategoryRole,
        ContextRole,
        ThemeRole,
        RelativePathRole,
        AbsolutePathRole,
        ExtensionRole,
        SizesRole,
        FormatsRole,
        ScalableRole,
        SymbolicRole,
        IndexedRole,
        EntryRole,          // QVariant che trasporta IconEntry* (per dettaglio)
    };

} // namespace qib
