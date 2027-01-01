#pragma once

#include <QSortFilterProxyModel>
#include <QString>

namespace music::app
{
    inline constexpr int CrateAlbumIdRole = Qt::UserRole + 1;
    inline constexpr int CrateReleaseYearRole = Qt::UserRole + 2;
    inline constexpr int CrateArtistNamesRole = Qt::UserRole + 3;

    class CrateSortFilterProxyModel : public QSortFilterProxyModel
    {
    public:
        explicit CrateSortFilterProxyModel(QObject* parent = nullptr);

        void setSearchQuery(const QString& query);
        const QString& searchQuery() const;
        void sort(int column, Qt::SortOrder order) override;

    protected:
        bool filterAcceptsRow(
            int sourceRow,
            const QModelIndex& sourceParent) const override;
        bool lessThan(
            const QModelIndex& left,
            const QModelIndex& right) const override;

    private:
        QString searchQuery_;
        Qt::SortOrder activeSortOrder_ = Qt::AscendingOrder;
    };
}
