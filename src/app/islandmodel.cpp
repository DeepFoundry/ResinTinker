#include "islandmodel.h"

void IslandModel::reset(const std::vector<resintinker::core::Island>& islands, double layerHeightMm)
{
    const int before = count();
    beginResetModel();
    m_rows.clear();
    m_rows.reserve(islands.size());
    for (const auto& i : islands) {
        m_rows.push_back({i.layer, (i.layer + 1) * layerHeightMm, i.areaMm2});
    }
    endResetModel();
    if (before != count()) {
        emit countChanged();
    }
}

QVariant IslandModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= count()) {
        return {};
    }
    const Row& r = m_rows[std::size_t(index.row())];
    switch (role) {
    case LayerRole:
        return r.layer;
    case HeightRole:
        return r.heightMm;
    case AreaRole:
        return r.areaMm2;
    default:
        return {};
    }
}

QHash<int, QByteArray> IslandModel::roleNames() const
{
    return {{LayerRole, "layerNo"}, {HeightRole, "heightMm"}, {AreaRole, "areaMm2"}};
}
