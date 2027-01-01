#include "app/CrateSortFilterProxyModel.h"

#include <QStandardItem>
#include <QStandardItemModel>
#include <QStringList>
#include <QtTest/QtTest>
#include <QVariant>

namespace
{
    using music::app::CrateAlbumIdRole;
    using music::app::CrateArtistNamesRole;
    using music::app::CrateReleaseYearRole;
    using music::app::CrateSortFilterProxyModel;

    QStringList allArtistNames(const QModelIndex& sourceIndex)
    {
        return sourceIndex.siblingAtColumn(1)
            .data(CrateArtistNamesRole)
            .toStringList();
    }

    void appendAlbum(
        QStandardItemModel& model,
        qlonglong id,
        const QString& title,
        const QStringList& artistNames,
        const QString& genreName,
        const QVariant& releaseYear)
    {
        auto* titleItem = new QStandardItem(title);
        titleItem->setData(id, CrateAlbumIdRole);

        auto* artistItem = new QStandardItem(artistNames.join(", "));
        artistItem->setData(artistNames, CrateArtistNamesRole);

        auto* yearItem = new QStandardItem(
            releaseYear.isValid()
                ? releaseYear.toString()
                : QStringLiteral("\u2014"));
        yearItem->setData(releaseYear, CrateReleaseYearRole);

        model.appendRow({
            titleItem,
            artistItem,
            yearItem,
            new QStandardItem(genreName)});
    }
}

class CrateSortFilterProxyModelTests : public QObject
{
    Q_OBJECT

private slots:
    void init()
    {
        sourceModel_.clear();
        sourceModel_.setHorizontalHeaderLabels({
            QStringLiteral("Album"),
            QStringLiteral("Artist(s)"),
            QStringLiteral("Release year"),
            QStringLiteral("Genre(s)")});

        appendAlbum(
            sourceModel_,
            101,
            QStringLiteral("blue train"),
            {QStringLiteral("John Coltrane"), QStringLiteral("Miles Davis")},
            QStringLiteral("Hard Bop"),
            9);
        appendAlbum(
            sourceModel_,
            102,
            QStringLiteral("Kind of Blue"),
            {QStringLiteral("Miles Davis")},
            QStringLiteral("Modal Jazz"),
            100);
        appendAlbum(
            sourceModel_,
            103,
            QStringLiteral("The Summer"),
            {QStringLiteral("Aiko"), QStringLiteral("Tanaka")},
            QStringLiteral("Ambient"),
            2000);
        appendAlbum(
            sourceModel_,
            104,
            QStringLiteral("Night"),
            {QStringLiteral("Night Train")},
            QStringLiteral("Rock"),
            QVariant());
        appendAlbum(
            sourceModel_,
            105,
            QStringLiteral("Solo"),
            {},
            QStringLiteral("Ambient Jazz"),
            1999);
        appendAlbum(
            sourceModel_,
            106,
            QStringLiteral("Echo"),
            {QStringLiteral("Blue Note")},
            QStringLiteral("Hidden Genre"),
            2022);

        proxyModel_.setSourceModel(&sourceModel_);
        proxyModel_.setSearchQuery(QString());
        proxyModel_.sort(0, Qt::AscendingOrder);
    }

    void emptyWhitespaceAndClearedQueriesShowAllAlbums()
    {
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            101, 106, 102, 104, 105, 103}));

        proxyModel_.setSearchQuery(QStringLiteral(" \t\n "));
        QCOMPARE(proxyModel_.searchQuery(), QString());
        QCOMPARE(proxyModel_.rowCount(), 6);

        proxyModel_.setSearchQuery(QStringLiteral("no matching album"));
        QCOMPARE(proxyModel_.rowCount(), 0);

        proxyModel_.setSearchQuery(QString());
        QCOMPARE(proxyModel_.rowCount(), 6);
    }

    void titleSearchTrimsWhitespaceAndIgnoresCase()
    {
        proxyModel_.setSearchQuery(QStringLiteral("  LUE TR  "));
        QCOMPARE(proxyModel_.searchQuery(), QStringLiteral("LUE TR"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({101}));
    }

    void individualArtistNamesMatchCaseInsensitively()
    {
        proxyModel_.setSearchQuery(QStringLiteral("aIkO"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({103}));

        proxyModel_.setSearchQuery(QStringLiteral("TANAKA"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({103}));

        proxyModel_.setSearchQuery(QStringLiteral("cOlTrAnE"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({101}));
    }

    void anAlbumMatchesItsTitleOrAnyArtist()
    {
        proxyModel_.setSearchQuery(QStringLiteral("blue"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({101, 106, 102}));
    }

    void artistSearchDoesNotSpanSeparateNames()
    {
        proxyModel_.setSearchQuery(QStringLiteral("ko, Ta"));
        QCOMPARE(proxyModel_.rowCount(), 0);

        proxyModel_.setSearchQuery(QStringLiteral("solo"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({105}));
        QVERIFY(allArtistNames(sourceIndexForId(105)).isEmpty());
    }

    void genreAndReleaseYearAreNotSearched()
    {
        proxyModel_.setSearchQuery(QStringLiteral("Modal Jazz"));
        QCOMPARE(proxyModel_.rowCount(), 0);

        proxyModel_.setSearchQuery(QStringLiteral("2022"));
        QCOMPARE(proxyModel_.rowCount(), 0);
    }

    void titleSortingIsCaseInsensitiveInBothDirections()
    {
        proxyModel_.sort(0, Qt::AscendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            101, 106, 102, 104, 105, 103}));

        proxyModel_.sort(0, Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            103, 105, 104, 102, 106, 101}));
    }

    void artistSortingUsesCombinedDisplayedNames()
    {
        const QModelIndex summerIndex = sourceIndexForId(103);
        QVERIFY(summerIndex.isValid());
        QCOMPARE(
            summerIndex.siblingAtColumn(1).data().toString(),
            QStringLiteral("Aiko, Tanaka"));
        QCOMPARE(
            allArtistNames(summerIndex),
            QStringList({QStringLiteral("Aiko"), QStringLiteral("Tanaka")}));

        proxyModel_.sort(1, Qt::AscendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            105, 103, 106, 101, 102, 104}));

        proxyModel_.sort(1, Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            104, 102, 101, 106, 103, 105}));
    }

    void releaseYearAscendingSortIsNumericAndKeepsMissingLast()
    {
        const QModelIndex numericYearIndex = sourceIndexForId(101)
            .siblingAtColumn(2);
        const QVariant numericYear =
            numericYearIndex.data(CrateReleaseYearRole);
        QVERIFY(numericYear.isValid());
        QVERIFY(numericYear.canConvert<int>());
        QCOMPARE(numericYear.toInt(), 9);
        QVERIFY(!sourceIndexForId(104)
                     .siblingAtColumn(2)
                     .data(CrateReleaseYearRole)
                     .isValid());

        proxyModel_.sort(2, Qt::AscendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            101, 102, 105, 103, 106, 104}));
        QCOMPARE(
            proxyModel_.index(5, 2).data().toString(),
            QStringLiteral("\u2014"));
    }

    void releaseYearDescendingSortKeepsMissingLast()
    {
        proxyModel_.sort(2, Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            106, 103, 105, 102, 101, 104}));
        QCOMPARE(
            proxyModel_.index(5, 2).data().toString(),
            QStringLiteral("\u2014"));
    }

    void filteringAndSortingRemainComposed()
    {
        proxyModel_.setSearchQuery(QStringLiteral("blue"));
        proxyModel_.sort(2, Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({106, 102, 101}));

        proxyModel_.setSearchQuery(QString());
        QCOMPARE(proxyModel_.sortColumn(), 2);
        QCOMPARE(proxyModel_.sortOrder(), Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            106, 103, 105, 102, 101, 104}));

        proxyModel_.setSearchQuery(QStringLiteral("aiko"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({103}));

        proxyModel_.setSearchQuery(QString());
        QCOMPARE(proxyModel_.sortColumn(), 2);
        QCOMPARE(proxyModel_.sortOrder(), Qt::DescendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            106, 103, 105, 102, 101, 104}));
    }

    void genreColumnDoesNotChangeTheActiveSort()
    {
        proxyModel_.sort(0, Qt::AscendingOrder);
        proxyModel_.sort(3, Qt::DescendingOrder);

        QCOMPARE(proxyModel_.sortColumn(), 0);
        QCOMPARE(proxyModel_.sortOrder(), Qt::AscendingOrder);
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({
            101, 106, 102, 104, 105, 103}));
    }

    void proxyAndSourceIndexesPreserveAlbumIdentity()
    {
        proxyModel_.sort(0, Qt::DescendingOrder);
        const QModelIndex visibleIndex = proxyModel_.index(0, 0);
        QCOMPARE(visibleIndex.data(CrateAlbumIdRole).toLongLong(), 103LL);

        const QModelIndex sourceIndex = proxyModel_.mapToSource(visibleIndex);
        QVERIFY(sourceIndex.isValid());
        QCOMPARE(sourceIndex.data(CrateAlbumIdRole).toLongLong(), 103LL);
        QCOMPARE(proxyModel_.mapFromSource(sourceIndex), visibleIndex);

        proxyModel_.setSearchQuery(QStringLiteral("night"));
        QCOMPARE(visibleAlbumIds(), QList<qlonglong>({104}));
        const QModelIndex filteredOutSourceIndex = sourceIndexForId(103);
        QVERIFY(filteredOutSourceIndex.isValid());
        QVERIFY(!proxyModel_.mapFromSource(filteredOutSourceIndex).isValid());

        const QModelIndex nightProxyIndex = proxyModel_.index(0, 0);
        const QModelIndex nightSourceIndex =
            proxyModel_.mapToSource(nightProxyIndex);
        QCOMPARE(nightProxyIndex.data(CrateAlbumIdRole).toLongLong(), 104LL);
        QCOMPARE(nightSourceIndex.data(CrateAlbumIdRole).toLongLong(), 104LL);
    }

private:
    QList<qlonglong> visibleAlbumIds() const
    {
        QList<qlonglong> albumIds;
        for (int row = 0; row < proxyModel_.rowCount(); ++row)
        {
            albumIds.push_back(
                proxyModel_.index(row, 0)
                    .data(CrateAlbumIdRole)
                    .toLongLong());
        }
        return albumIds;
    }

    QModelIndex sourceIndexForId(qlonglong albumId) const
    {
        for (int row = 0; row < sourceModel_.rowCount(); ++row)
        {
            const QModelIndex sourceIndex = sourceModel_.index(row, 0);
            if (sourceIndex.data(CrateAlbumIdRole).toLongLong() == albumId)
            {
                return sourceIndex;
            }
        }
        return {};
    }

    QStandardItemModel sourceModel_;
    CrateSortFilterProxyModel proxyModel_;
};

QTEST_GUILESS_MAIN(CrateSortFilterProxyModelTests)

#include "CrateSortFilterProxyModelTests.moc"
