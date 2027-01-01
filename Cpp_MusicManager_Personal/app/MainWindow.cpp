#include "MainWindow.h"

#include "application/CatalogService.h"
#include "CrateSortFilterProxyModel.h"

#include <QAbstractButton>
#include <QAbstractItemView>
#include <QByteArray>
#include <QButtonGroup>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QFormLayout>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QItemSelection>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QModelIndex>
#include <QPushButton>
#include <QStandardItem>
#include <QStandardItemModel>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStringList>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>
#include <QWidget>

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace music::app
{
    namespace
    {
        QString toQString(const std::string& value)
        {
            return QString::fromUtf8(
                value.data(),
                static_cast<qsizetype>(value.size()));
        }

        std::string toStdString(const QString& value)
        {
            const QByteArray utf8 = value.toUtf8();
            return std::string(
                utf8.constData(),
                static_cast<std::size_t>(utf8.size()));
        }

        QString joinNames(const std::vector<std::string>& names)
        {
            if (names.empty())
            {
                return QString::fromUtf8("\xE2\x80\x94");
            }

            QStringList displayNames;
            for (const std::string& name : names)
            {
                displayNames.push_back(toQString(name));
            }

            return displayNames.join(", ");
        }

        std::optional<std::int64_t> selectedAlbumId(
            const QTableView* table,
            const CrateSortFilterProxyModel* proxyModel)
        {
            if (table == nullptr
                || table->selectionModel() == nullptr
                || proxyModel == nullptr)
            {
                return std::nullopt;
            }

            const QModelIndexList selectedRows =
                table->selectionModel()->selectedRows(0);
            if (selectedRows.size() != 1)
            {
                return std::nullopt;
            }

            const QModelIndex sourceIndex =
                proxyModel->mapToSource(selectedRows.front());
            if (!sourceIndex.isValid())
            {
                return std::nullopt;
            }

            bool idIsValid = false;
            const qlonglong albumId = sourceIndex
                .siblingAtColumn(0)
                .data(CrateAlbumIdRole)
                .toLongLong(&idIsValid);
            if (!idIsValid)
            {
                return std::nullopt;
            }

            return static_cast<std::int64_t>(albumId);
        }

        struct AssociationInputs
        {
            QListWidget* existingOptions;
            QListWidget* stagedNames;
        };

        AssociationInputs createAssociationInputs(
            QWidget* parent,
            QHBoxLayout* container,
            const QString& heading,
            const QString& newNamePlaceholder,
            const std::vector<music::application::CatalogEntityOption>& options)
        {
            auto* group = new QGroupBox(heading, parent);
            auto* layout = new QVBoxLayout(group);

            auto* existingOptions = new QListWidget(group);
            existingOptions->setSelectionMode(
                QAbstractItemView::ExtendedSelection);
            existingOptions->setMinimumHeight(120);
            for (const music::application::CatalogEntityOption& option : options)
            {
                auto* item = new QListWidgetItem(
                    toQString(option.displayName),
                    existingOptions);
                item->setData(
                    Qt::UserRole,
                    QVariant::fromValue<qlonglong>(
                        static_cast<qlonglong>(option.id)));
            }

            auto* newName = new QLineEdit(group);
            newName->setPlaceholderText(newNamePlaceholder);
            auto* stageButton = new QPushButton(QStringLiteral("Stage"), group);
            auto* newNameLayout = new QHBoxLayout;
            newNameLayout->addWidget(newName, 1);
            newNameLayout->addWidget(stageButton);

            auto* stagedNames = new QListWidget(group);
            stagedNames->setSelectionMode(QAbstractItemView::SingleSelection);
            stagedNames->setMinimumHeight(70);
            auto* removeButton = new QPushButton(
                QStringLiteral("Remove staged"),
                group);

            layout->addWidget(new QLabel(
                QStringLiteral("Existing (select any number)"),
                group));
            layout->addWidget(existingOptions, 1);
            layout->addLayout(newNameLayout);
            layout->addWidget(new QLabel(
                QStringLiteral("Staged new names"),
                group));
            layout->addWidget(stagedNames);
            layout->addWidget(removeButton);
            container->addWidget(group, 1);

            QObject::connect(
                stageButton,
                &QPushButton::clicked,
                group,
                [newName, stagedNames]()
                {
                    if (newName->text().isEmpty())
                    {
                        return;
                    }

                    stagedNames->addItem(newName->text());
                    newName->clear();
                });
            QObject::connect(
                removeButton,
                &QPushButton::clicked,
                group,
                [stagedNames]()
                {
                    const int row = stagedNames->currentRow();
                    if (row >= 0)
                    {
                        delete stagedNames->takeItem(row);
                    }
                });

            return {existingOptions, stagedNames};
        }

        std::vector<std::int64_t> selectedIds(const QListWidget* list)
        {
            std::vector<std::int64_t> ids;
            for (int row = 0; row < list->count(); ++row)
            {
                const QListWidgetItem* item = list->item(row);
                if (!item->isSelected())
                {
                    continue;
                }

                bool isValid = false;
                const qlonglong id =
                    item->data(Qt::UserRole).toLongLong(&isValid);
                if (isValid)
                {
                    ids.push_back(static_cast<std::int64_t>(id));
                }
            }
            return ids;
        }

        std::vector<std::string> stagedNames(const QListWidget* list)
        {
            std::vector<std::string> names;
            names.reserve(static_cast<std::size_t>(list->count()));
            for (int row = 0; row < list->count(); ++row)
            {
                names.push_back(toStdString(list->item(row)->text()));
            }
            return names;
        }

        QString idExhaustedMessage(music::application::EntityIdType entityType)
        {
            switch (entityType)
            {
            case music::application::EntityIdType::Album:
                return QStringLiteral("Album IDs are exhausted.");
            case music::application::EntityIdType::Artist:
                return QStringLiteral("Artist IDs are exhausted.");
            case music::application::EntityIdType::Genre:
                return QStringLiteral("Genre IDs are exhausted.");
            case music::application::EntityIdType::MoodTag:
                return QStringLiteral("MoodTag IDs are exhausted.");
            case music::application::EntityIdType::Song:
                return QStringLiteral("Song IDs are exhausted.");
            }
            return QStringLiteral("An entity's IDs are exhausted.");
        }

        QString domainRejectionMessage(
            const music::domain::AddAlbumBatchResult& result)
        {
            switch (result.status)
            {
            case music::domain::AddAlbumBatchStatus::ArtistRejected:
                if (result.artistResult.has_value())
                {
                    switch (result.artistResult.value())
                    {
                    case music::domain::AddArtistResult::Added:
                        break;
                    case music::domain::AddArtistResult::DuplicateId:
                        return QStringLiteral(
                            "A staged Artist conflicts with an existing Artist ID.");
                    case music::domain::AddArtistResult::EmptyName:
                        return QStringLiteral("An Artist name cannot be empty.");
                    }
                }
                return QStringLiteral("A staged Artist was rejected.");

            case music::domain::AddAlbumBatchStatus::GenreRejected:
                if (result.genreResult.has_value())
                {
                    switch (result.genreResult.value())
                    {
                    case music::domain::AddGenreResult::Added:
                        break;
                    case music::domain::AddGenreResult::DuplicateId:
                        return QStringLiteral(
                            "A staged Genre conflicts with an existing Genre ID.");
                    case music::domain::AddGenreResult::DuplicateName:
                        return QStringLiteral("That Genre name already exists.");
                    case music::domain::AddGenreResult::EmptyName:
                        return QStringLiteral("A Genre name cannot be empty.");
                    }
                }
                return QStringLiteral("A staged Genre was rejected.");

            case music::domain::AddAlbumBatchStatus::MoodTagRejected:
                if (result.moodTagResult.has_value())
                {
                    switch (result.moodTagResult.value())
                    {
                    case music::domain::AddMoodTagResult::Added:
                        break;
                    case music::domain::AddMoodTagResult::DuplicateId:
                        return QStringLiteral(
                            "A staged MoodTag conflicts with an existing MoodTag ID.");
                    case music::domain::AddMoodTagResult::DuplicateName:
                        return QStringLiteral(
                            "That MoodTag name already exists.");
                    case music::domain::AddMoodTagResult::EmptyName:
                        return QStringLiteral(
                            "A MoodTag name cannot be empty.");
                    }
                }
                return QStringLiteral("A staged MoodTag was rejected.");

            case music::domain::AddAlbumBatchStatus::AlbumRejected:
                if (result.albumResult.has_value())
                {
                    switch (result.albumResult.value())
                    {
                    case music::domain::AddAlbumResult::Added:
                        break;
                    case music::domain::AddAlbumResult::DuplicateId:
                        return QStringLiteral(
                            "An Album with this ID already exists.");
                    case music::domain::AddAlbumResult::DuplicateArtistId:
                        return QStringLiteral(
                            "The same Artist is associated more than once.");
                    case music::domain::AddAlbumResult::ArtistNotFound:
                        return QStringLiteral(
                            "A selected Artist is no longer available.");
                    case music::domain::AddAlbumResult::DuplicateGenreId:
                        return QStringLiteral(
                            "The same Genre is associated more than once.");
                    case music::domain::AddAlbumResult::GenreNotFound:
                        return QStringLiteral(
                            "A selected Genre is no longer available.");
                    case music::domain::AddAlbumResult::DuplicateMoodTagId:
                        return QStringLiteral(
                            "The same MoodTag is associated more than once.");
                    case music::domain::AddAlbumResult::MoodTagNotFound:
                        return QStringLiteral(
                            "A selected MoodTag is no longer available.");
                    case music::domain::AddAlbumResult::EmptyTitle:
                        return QStringLiteral("Enter an Album title.");
                    case music::domain::AddAlbumResult::InvalidReleaseYear:
                        return QStringLiteral(
                            "Release year must be between 1 and 9999.");
                    }
                }
                return QStringLiteral("The Album was rejected.");

            case music::domain::AddAlbumBatchStatus::Added:
                return QStringLiteral(
                    "The catalog did not report a domain rejection.");
            }
            return QStringLiteral("The Album could not be added.");
        }

        std::optional<std::int64_t> showAddAlbumDialog(
            QWidget* parent,
            music::application::CatalogService& catalogService)
        {
            QDialog dialog(parent);
            dialog.setWindowTitle(QStringLiteral("Add Album"));
            dialog.setModal(true);
            dialog.resize(900, 680);

            auto* layout = new QVBoxLayout(&dialog);
            auto* albumForm = new QFormLayout;
            auto* title = new QLineEdit(&dialog);
            title->setPlaceholderText(QStringLiteral("Album title"));
            albumForm->addRow(QStringLiteral("Album title *"), title);

            auto* releaseYearEnabled = new QCheckBox(
                QStringLiteral("Specify release year"),
                &dialog);
            auto* releaseYear = new QSpinBox(&dialog);
            releaseYear->setRange(1, 9999);
            releaseYear->setEnabled(false);
            QObject::connect(
                releaseYearEnabled,
                &QCheckBox::toggled,
                releaseYear,
                &QSpinBox::setEnabled);
            auto* yearLayout = new QHBoxLayout;
            yearLayout->addWidget(releaseYearEnabled);
            yearLayout->addWidget(releaseYear);
            yearLayout->addStretch();
            albumForm->addRow(QStringLiteral("Release year"), yearLayout);
            layout->addLayout(albumForm);

            auto* associationLayout = new QHBoxLayout;
            const AssociationInputs artists = createAssociationInputs(
                &dialog,
                associationLayout,
                QStringLiteral("Artists"),
                QStringLiteral("New Artist name"),
                catalogService.getArtistOptions());
            const AssociationInputs genres = createAssociationInputs(
                &dialog,
                associationLayout,
                QStringLiteral("Genres"),
                QStringLiteral("New Genre name"),
                catalogService.getGenreOptions());
            const AssociationInputs moodTags = createAssociationInputs(
                &dialog,
                associationLayout,
                QStringLiteral("MoodTags"),
                QStringLiteral("New MoodTag name"),
                catalogService.getMoodTagOptions());
            layout->addLayout(associationLayout, 1);

            auto* buttons = new QDialogButtonBox(
                QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
                &dialog);
            buttons->button(QDialogButtonBox::Ok)->setText(
                QStringLiteral("Add Album"));
            layout->addWidget(buttons);

            std::optional<std::int64_t> createdAlbumId;
            QObject::connect(
                buttons,
                &QDialogButtonBox::accepted,
                &dialog,
                [&]()
                {
                    music::application::AlbumCreationRequest request;
                    request.title = toStdString(title->text());
                    if (releaseYearEnabled->isChecked())
                    {
                        request.releaseYear = releaseYear->value();
                    }
                    request.artistIds = selectedIds(artists.existingOptions);
                    request.genreIds = selectedIds(genres.existingOptions);
                    request.moodTagIds =
                        selectedIds(moodTags.existingOptions);
                    request.newArtistNames = stagedNames(artists.stagedNames);
                    request.newGenreNames = stagedNames(genres.stagedNames);
                    request.newMoodTagNames =
                        stagedNames(moodTags.stagedNames);

                    const music::application::AlbumBatchCreationResult result =
                        catalogService.createAlbumWithNewEntities(
                            std::move(request));

                    if (result.status
                        == music::application::CatalogCreationStatus::Created)
                    {
                        if (!result.id.has_value())
                        {
                            QMessageBox::warning(
                                &dialog,
                                QStringLiteral("Album not added"),
                                QStringLiteral(
                                    "The Album was created without a returned ID."));
                            return;
                        }

                        createdAlbumId = result.id.value();
                        dialog.accept();
                        return;
                    }

                    if (result.status
                        == music::application::CatalogCreationStatus::IdExhausted)
                    {
                        const QString message =
                            result.exhaustedEntityType.has_value()
                            ? idExhaustedMessage(
                                result.exhaustedEntityType.value())
                            : QStringLiteral(
                                "An entity's IDs are exhausted.");
                        QMessageBox::warning(
                            &dialog,
                            QStringLiteral("Album not added"),
                            message);
                        return;
                    }

                    const QString message = result.domainResult.has_value()
                        ? domainRejectionMessage(result.domainResult.value())
                        : QStringLiteral(
                            "The catalog rejected this Album without details.");
                    QMessageBox::warning(
                        &dialog,
                        QStringLiteral("Album not added"),
                        message);
                });
            QObject::connect(
                buttons,
                &QDialogButtonBox::rejected,
                &dialog,
                &QDialog::reject);

            if (dialog.exec() == QDialog::Accepted)
            {
                return createdAlbumId;
            }
            return std::nullopt;
        }

        void showAlbumDetails(
            QWidget* parent,
            const music::application::AlbumDetails& details)
        {
            QDialog dialog(parent);
            dialog.setWindowTitle(QStringLiteral("Album Details"));
            dialog.setModal(true);

            auto* layout = new QFormLayout(&dialog);
            layout->addRow(
                QStringLiteral("Album"),
                new QLabel(toQString(details.title), &dialog));
            layout->addRow(
                QStringLiteral("Artist(s)"),
                new QLabel(joinNames(details.artistNames), &dialog));
            layout->addRow(
                QStringLiteral("Release year"),
                new QLabel(
                    details.releaseYear.has_value()
                        ? QString::number(details.releaseYear.value())
                        : QString::fromUtf8("\xE2\x80\x94"),
                    &dialog));
            layout->addRow(
                QStringLiteral("Genre(s)"),
                new QLabel(joinNames(details.genreNames), &dialog));
            layout->addRow(
                QStringLiteral("Mood tags"),
                new QLabel(joinNames(details.moodTagNames), &dialog));

            dialog.exec();
        }

        QWidget* createPage(const QString& heading, const QString& description)
        {
            auto* page = new QWidget;
            auto* layout = new QVBoxLayout(page);
            layout->setContentsMargins(40, 36, 40, 36);
            layout->setSpacing(12);

            auto* title = new QLabel(heading, page);
            title->setObjectName("pageTitle");
            auto* subtitle = new QLabel(description, page);
            subtitle->setObjectName("pageDescription");
            subtitle->setWordWrap(true);

            layout->addWidget(title);
            layout->addWidget(subtitle);
            layout->addStretch();
            return page;
        }

        QWidget* createCratePage(
            music::application::CatalogService& catalogService,
            const QString& heading,
            const QString& description)
        {
            auto* page = new QWidget;
            auto* layout = new QVBoxLayout(page);
            layout->setContentsMargins(40, 36, 40, 36);
            layout->setSpacing(12);

            auto* title = new QLabel(heading, page);
            title->setObjectName("pageTitle");
            auto* addAlbumButton = new QPushButton(
                QStringLiteral("Add Album"),
                page);
            addAlbumButton->setObjectName("addAlbumButton");
            auto* removeAlbumButton = new QPushButton(
                QStringLiteral("Remove Album"),
                page);
            removeAlbumButton->setObjectName("removeAlbumButton");
            removeAlbumButton->setEnabled(false);
            auto* headingLayout = new QHBoxLayout;
            headingLayout->addWidget(title);
            headingLayout->addStretch();
            headingLayout->addWidget(addAlbumButton);
            headingLayout->addWidget(removeAlbumButton);
            layout->addLayout(headingLayout);

            auto* subtitle = new QLabel(description, page);
            subtitle->setObjectName("pageDescription");
            subtitle->setWordWrap(true);
            layout->addWidget(subtitle);

            auto* searchInput = new QLineEdit(page);
            searchInput->setObjectName("crateSearchInput");
            searchInput->setPlaceholderText(
                QStringLiteral("Search Albums or Artists"));
            layout->addWidget(searchInput);

            auto* table = new QTableView(page);
            table->setObjectName("crateAlbumTable");
            auto* model = new QStandardItemModel(page);
            model->setHorizontalHeaderLabels({
                QStringLiteral("Album"),
                QStringLiteral("Artist(s)"),
                QStringLiteral("Release year"),
                QStringLiteral("Genre(s)")});
            auto* proxyModel = new CrateSortFilterProxyModel(page);
            proxyModel->setSourceModel(model);
            proxyModel->sort(0, Qt::AscendingOrder);
            table->setModel(proxyModel);
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->setSelectionBehavior(QAbstractItemView::SelectRows);
            table->setSelectionMode(QAbstractItemView::SingleSelection);
            QObject::connect(
                table->selectionModel(),
                &QItemSelectionModel::selectionChanged,
                page,
                [table, proxyModel, removeAlbumButton](
                    const QItemSelection&,
                    const QItemSelection&)
                {
                    removeAlbumButton->setEnabled(
                        selectedAlbumId(table, proxyModel).has_value());
                });
            table->verticalHeader()->setVisible(false);
            auto* header = table->horizontalHeader();
            header->setSectionResizeMode(
                0,
                QHeaderView::Stretch);
            header->setSectionResizeMode(
                1,
                QHeaderView::Stretch);
            header->setSectionResizeMode(
                2,
                QHeaderView::ResizeToContents);
            header->setSectionResizeMode(
                3,
                QHeaderView::Stretch);
            header->setSectionsClickable(true);
            header->setSortIndicatorShown(true);
            header->setSortIndicator(0, Qt::AscendingOrder);
            QObject::connect(
                header,
                &QHeaderView::sectionClicked,
                page,
                [proxyModel, header](int column)
                {
                    if (column < 0 || column > 2)
                    {
                        return;
                    }

                    const Qt::SortOrder order =
                        proxyModel->sortColumn() == column
                        && proxyModel->sortOrder() == Qt::AscendingOrder
                        ? Qt::DescendingOrder
                        : Qt::AscendingOrder;
                    proxyModel->sort(column, order);
                    header->setSortIndicator(column, order);
                });

            auto* emptyState = new QLabel(
                QStringLiteral("No albums in your Crate yet."),
                page);
            emptyState->setObjectName("pageDescription");
            emptyState->setAlignment(Qt::AlignCenter);
            layout->addWidget(table, 1);
            layout->addWidget(emptyState, 1);

            const auto updateEmptyState =
                [model, proxyModel, table, emptyState]()
                {
                    if (model->rowCount() == 0)
                    {
                        emptyState->setText(
                            QStringLiteral("No albums in your Crate yet."));
                        table->setVisible(false);
                        emptyState->setVisible(true);
                    }
                    else if (proxyModel->rowCount() == 0)
                    {
                        emptyState->setText(
                            QStringLiteral("No albums match your search."));
                        table->setVisible(false);
                        emptyState->setVisible(true);
                    }
                    else
                    {
                        table->setVisible(true);
                        emptyState->setVisible(false);
                    }
                };

            const auto refreshAlbumTable =
                [&catalogService,
                 model,
                 proxyModel,
                 table,
                 header,
                 searchInput,
                 updateEmptyState,
                 removeAlbumButton](
                    std::optional<std::int64_t> albumToSelect = std::nullopt)
                {
                    const QString activeQuery = searchInput->text();
                    const int activeSortColumn =
                        proxyModel->sortColumn() < 0
                        ? 0
                        : proxyModel->sortColumn();
                    const Qt::SortOrder activeSortOrder =
                        proxyModel->sortOrder();

                    table->clearSelection();
                    removeAlbumButton->setEnabled(false);
                    model->removeRows(0, model->rowCount());
                    const QString missingValue =
                        QString::fromUtf8("\xE2\x80\x94");
                    const auto summaries =
                        catalogService.getAlbumSummaries();
                    for (const music::application::AlbumSummary& summary
                         : summaries)
                    {
                        auto* albumItem =
                            new QStandardItem(toQString(summary.title));
                        albumItem->setData(
                            QVariant::fromValue<qlonglong>(
                                static_cast<qlonglong>(summary.id)),
                            CrateAlbumIdRole);

                        const QString releaseYear =
                            summary.releaseYear.has_value()
                            ? QString::number(summary.releaseYear.value())
                            : missingValue;

                        auto* artistItem =
                            new QStandardItem(joinNames(summary.artistNames));
                        QStringList individualArtistNames;
                        for (const std::string& artistName
                             : summary.artistNames)
                        {
                            individualArtistNames.push_back(
                                toQString(artistName));
                        }
                        artistItem->setData(
                            individualArtistNames,
                            CrateArtistNamesRole);

                        auto* releaseYearItem =
                            new QStandardItem(releaseYear);
                        if (summary.releaseYear.has_value())
                        {
                            releaseYearItem->setData(
                                summary.releaseYear.value(),
                                CrateReleaseYearRole);
                        }
                        else
                        {
                            releaseYearItem->setData(
                                QVariant(),
                                CrateReleaseYearRole);
                        }

                        model->appendRow({
                            albumItem,
                            artistItem,
                            releaseYearItem,
                            new QStandardItem(joinNames(summary.genreNames))});
                    }

                    proxyModel->setSearchQuery(activeQuery);
                    proxyModel->sort(activeSortColumn, activeSortOrder);
                    header->setSortIndicator(
                        activeSortColumn,
                        activeSortOrder);
                    updateEmptyState();

                    if (!albumToSelect.has_value())
                    {
                        return;
                    }

                    for (int row = 0; row < model->rowCount(); ++row)
                    {
                        bool idIsValid = false;
                        const QModelIndex sourceIndex = model->index(row, 0);
                        const qlonglong rowAlbumId = sourceIndex
                            .data(CrateAlbumIdRole)
                            .toLongLong(&idIsValid);
                        if (idIsValid
                            && rowAlbumId
                                == static_cast<qlonglong>(
                                    albumToSelect.value()))
                        {
                            const QModelIndex proxyIndex =
                                proxyModel->mapFromSource(sourceIndex);
                            if (!proxyIndex.isValid())
                            {
                                return;
                            }

                            table->selectRow(proxyIndex.row());
                            table->setCurrentIndex(proxyIndex);
                            table->scrollTo(proxyIndex);
                            return;
                        }
                    }
                };
            refreshAlbumTable();

            QObject::connect(
                searchInput,
                &QLineEdit::textChanged,
                page,
                [proxyModel,
                 table,
                 removeAlbumButton,
                 updateEmptyState](const QString& query)
                {
                    proxyModel->setSearchQuery(query);
                    table->clearSelection();
                    removeAlbumButton->setEnabled(false);
                    updateEmptyState();
                });

            QObject::connect(
                addAlbumButton,
                &QPushButton::clicked,
                page,
                [&catalogService, page, refreshAlbumTable]()
                {
                    const auto createdAlbumId =
                        showAddAlbumDialog(page, catalogService);
                    if (createdAlbumId.has_value())
                    {
                        refreshAlbumTable(createdAlbumId);
                    }
                });

            QObject::connect(
                removeAlbumButton,
                &QPushButton::clicked,
                page,
                [&catalogService,
                 page,
                 table,
                 proxyModel,
                 removeAlbumButton,
                 refreshAlbumTable]()
                {
                    const auto albumId =
                        selectedAlbumId(table, proxyModel);
                    if (!albumId.has_value())
                    {
                        QMessageBox::warning(
                            page,
                            QStringLiteral("Album unavailable"),
                            QStringLiteral(
                                "Select an Album before removing it."));
                        refreshAlbumTable();
                        return;
                    }

                    const auto details =
                        catalogService.getAlbumDetails(albumId.value());
                    if (!details.has_value())
                    {
                        QMessageBox::warning(
                            page,
                            QStringLiteral("Album unavailable"),
                            QStringLiteral(
                                "The selected Album could not be found. "
                                "The Crate has been refreshed."));
                        refreshAlbumTable();
                        return;
                    }

                    QStringList albumDescription;
                    albumDescription.push_back(
                        QStringLiteral("Album: %1")
                            .arg(toQString(details->title)));
                    if (!details->artistNames.empty())
                    {
                        albumDescription.push_back(
                            QStringLiteral("Artist(s): %1")
                                .arg(joinNames(details->artistNames)));
                    }
                    if (details->releaseYear.has_value())
                    {
                        albumDescription.push_back(
                            QStringLiteral("Release year: %1")
                                .arg(details->releaseYear.value()));
                    }

                    QString confirmationText = albumDescription.join('\n');
                    confirmationText += QStringLiteral(
                        "\n\nRemoving this Album also removes its associated "
                        "Song records. Artist, Genre, and MoodTag entities "
                        "will remain.");

                    QMessageBox confirmation(
                        QMessageBox::Question,
                        QStringLiteral("Remove Album"),
                        confirmationText,
                        QMessageBox::NoButton,
                        page);
                    QPushButton* confirmRemoval = confirmation.addButton(
                        QStringLiteral("Remove Album"),
                        QMessageBox::DestructiveRole);
                    QPushButton* cancel = confirmation.addButton(
                        QMessageBox::Cancel);
                    confirmation.setDefaultButton(cancel);
                    confirmation.setEscapeButton(cancel);
                    confirmation.exec();
                    if (confirmation.clickedButton() != confirmRemoval)
                    {
                        return;
                    }

                    const music::domain::RemoveAlbumResult result =
                        catalogService.removeAlbum(albumId.value());
                    if (result
                        == music::domain::RemoveAlbumResult::AlbumRemoved)
                    {
                        refreshAlbumTable();
                        table->clearSelection();
                        removeAlbumButton->setEnabled(false);
                        return;
                    }

                    QMessageBox::warning(
                        page,
                        QStringLiteral("Album not removed"),
                        QStringLiteral(
                            "The Album could not be found and may already "
                            "have been removed. The Crate has been refreshed."));
                    refreshAlbumTable();
                    table->clearSelection();
                    removeAlbumButton->setEnabled(false);
                });

            QObject::connect(
                table,
                &QTableView::doubleClicked,
                page,
                [&catalogService, page, proxyModel](
                    const QModelIndex& index)
                {
                    if (!index.isValid())
                    {
                        return;
                    }

                    const QModelIndex sourceIndex =
                        proxyModel->mapToSource(index.siblingAtColumn(0));
                    if (!sourceIndex.isValid())
                    {
                        QMessageBox::warning(
                            page,
                            QStringLiteral("Album unavailable"),
                            QStringLiteral(
                                "The selected Album could not be identified."));
                        return;
                    }

                    bool idIsValid = false;
                    const qlonglong albumId = sourceIndex
                        .data(CrateAlbumIdRole)
                        .toLongLong(&idIsValid);
                    if (!idIsValid)
                    {
                        QMessageBox::warning(
                            page,
                            QStringLiteral("Album unavailable"),
                            QStringLiteral(
                                "The selected Album could not be identified."));
                        return;
                    }

                    const auto details = catalogService.getAlbumDetails(
                        static_cast<std::int64_t>(albumId));
                    if (!details.has_value())
                    {
                        QMessageBox::warning(
                            page,
                            QStringLiteral("Album unavailable"),
                            QStringLiteral(
                                "This Album is no longer available in your Crate."));
                        return;
                    }

                    showAlbumDetails(page, details.value());
                });

            return page;
        }
    }

    MainWindow::MainWindow(
        music::application::CatalogService& catalogService,
        QWidget* parent)
        : QMainWindow(parent),
          catalogService_(catalogService),
          pageStack_(new QStackedWidget(this))
    {
        setWindowTitle("Music Crate");
        resize(1100, 720);
        setMinimumSize(820, 560);

        auto* centralWidget = new QWidget(this);
        auto* mainLayout = new QHBoxLayout(centralWidget);
        mainLayout->setContentsMargins(0, 0, 0, 0);
        mainLayout->setSpacing(0);

        auto* sidebar = new QFrame(centralWidget);
        sidebar->setObjectName("sidebar");
        sidebar->setFixedWidth(220);
        auto* sidebarLayout = new QVBoxLayout(sidebar);
        sidebarLayout->setContentsMargins(16, 24, 16, 20);
        sidebarLayout->setSpacing(8);

        auto* brand = new QLabel("MUSIC CRATE", sidebar);
        brand->setObjectName("brand");
        sidebarLayout->addWidget(brand);
        sidebarLayout->addSpacing(20);

        auto* navigationGroup = new QButtonGroup(this);
        navigationGroup->setExclusive(true);

        struct PageInfo
        {
            const char* name;
            const char* description;
        };

        const std::array<PageInfo, 5> pages = {{
            {"Discover", "Explore music and find your next favorite album."},
            {"The Crate", "Browse and organize your personal music catalog."},
            {"Wishlist", "Keep track of music you want to explore or acquire."},
            {"Listening Journal", "Record and revisit your listening experiences."},
            {"Settings", "Manage application preferences and data."}
        }};

        for (std::size_t index = 0; index < pages.size(); ++index)
        {
            const PageInfo& page = pages[index];
            auto* button = new QPushButton(QString::fromUtf8(page.name), sidebar);
            button->setObjectName("navigationButton");
            button->setCheckable(true);
            button->setCursor(Qt::PointingHandCursor);
            navigationGroup->addButton(button, static_cast<int>(index));
            sidebarLayout->addWidget(button);
            if (index == 1)
            {
                pageStack_->addWidget(createCratePage(
                    catalogService_,
                    QString::fromUtf8(page.name),
                    QString::fromUtf8(page.description)));
            }
            else
            {
                pageStack_->addWidget(createPage(
                    QString::fromUtf8(page.name),
                    QString::fromUtf8(page.description)));
            }
        }

        sidebarLayout->addStretch();

        mainLayout->addWidget(sidebar);
        mainLayout->addWidget(pageStack_, 1);
        setCentralWidget(centralWidget);

        connect(
            navigationGroup,
            &QButtonGroup::idClicked,
            this,
            [this](int index)
            {
                pageStack_->setCurrentIndex(index);
            });

        navigationGroup->button(0)->setChecked(true);
        pageStack_->setCurrentIndex(0);

        setStyleSheet(
            "QMainWindow, QWidget {"
            " background-color: #202226; color: #e7e8eb;"
            " font-family: 'Segoe UI'; font-size: 10pt;"
            "}"
            "#sidebar { background-color: #17191c; }"
            "#brand { color: #f0c674; font-size: 12pt; font-weight: 700;"
            " letter-spacing: 1px; padding: 4px 8px; }"
            "#navigationButton {"
            " background-color: transparent; border: 0; border-radius: 6px;"
            " color: #b7bbc2; text-align: left; padding: 11px 12px;"
            "}"
            "#navigationButton:hover { background-color: #292c31; color: #ffffff; }"
            "#navigationButton:checked {"
            " background-color: #343840; color: #ffffff; font-weight: 600;"
            "}"
            "#pageTitle { color: #f0c674; font-size: 24pt; font-weight: 600; }"
            "#pageDescription { color: #aeb3bb; font-size: 11pt; }"
        );
    }
}
