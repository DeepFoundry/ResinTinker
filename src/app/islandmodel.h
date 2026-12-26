#pragma once

#include "resintinker/core/islands.hpp"

#include <QAbstractListModel>
#include <vector>

// Islands of the current slice result for the Checks list (layer, height of the layer top in mm, area in mm²),
// bottom first as `findIslands` sorts them.
class IslandModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role { LayerRole = Qt::UserRole + 1, HeightRole, AreaRole };
    using QAbstractListModel::QAbstractListModel;

    void reset(const std::vector<resintinker::core::Island>& islands, double layerHeightMm);
    int count() const { return int(m_rows.size()); }
    int rowCount(const QModelIndex& parent = {}) const override { return parent.isValid() ? 0 : count(); }
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void countChanged();

private:
    struct Row
    {
        int layer;
        double heightMm;
        double areaMm2;
    };
    std::vector<Row> m_rows;
};
