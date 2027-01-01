#include "CrateSortFilterProxyModel.h"

#include <QStringList>
#include <QVariant>

namespace music::app
{
    CrateSortFilterProxyModel::CrateSortFilterProxyModel(QObject* parent)
        : QSortFilterProxyModel(parent)
    {
        setDynamicSortFilter(true);
    }

    void CrateSortFilterProxyModel::setSearchQuery(const QString& query)
    {
        const QString normalizedQuery = query.trimmed();
        if (searchQuery_ == normalizedQuery)
        {
            return;
        }

        searchQuery_ = normalizedQuery;
        invalidate();
    }

    const QString& CrateSortFilterProxyModel::searchQuery() const
    {
        return searchQuery_;
    }

    void CrateSortFilterProxyModel::sort(
        int column,
        Qt::SortOrder order)
    {
        if (column < 0 || column > 2)
        {
            return;
        }

        activeSortOrder_ = order;
        QSortFilterProxyModel::sort(column, order);
    }

    bool CrateSortFilterProxyModel::filterAcceptsRow(
        int sourceRow,
        const QModelIndex& sourceParent) const
    {
        if (searchQuery_.isEmpty())
        {
            return true;
        }

        const QModelIndex titleIndex =
            sourceModel()->index(sourceRow, 0, sourceParent);
        if (titleIndex.data(Qt::DisplayRole)
                .toString()
                .contains(searchQuery_, Qt::CaseInsensitive))
        {
            return true;
        }

        const QModelIndex artistIndex =
            sourceModel()->index(sourceRow, 1, sourceParent);
        const QStringList artistNames =
            artistIndex.data(CrateArtistNamesRole).toStringList();
        for (const QString& artistName : artistNames)
        {
            if (artistName.contains(searchQuery_, Qt::CaseInsensitive))
            {
                return true;
            }
        }

        return false;
    }

    bool CrateSortFilterProxyModel::lessThan(
        const QModelIndex& left,
        const QModelIndex& right) const
    {
        if (left.column() == 2)
        {
            const QVariant leftYear = left.data(CrateReleaseYearRole);
            const QVariant rightYear = right.data(CrateReleaseYearRole);
            const bool leftIsMissing = !leftYear.isValid();
            const bool rightIsMissing = !rightYear.isValid();

            if (leftIsMissing != rightIsMissing)
            {
                if (activeSortOrder_ == Qt::AscendingOrder)
                {
                    return !leftIsMissing;
                }

                return leftIsMissing;
            }

            if (leftIsMissing)
            {
                return false;
            }

            return leftYear.toInt() < rightYear.toInt();
        }

        const QString leftText = left.data(Qt::DisplayRole).toString();
        const QString rightText = right.data(Qt::DisplayRole).toString();
        return QString::compare(
            leftText,
            rightText,
            Qt::CaseInsensitive) < 0;
    }
}
