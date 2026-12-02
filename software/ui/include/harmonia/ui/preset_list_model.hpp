#pragma once

#include "harmonia/audio/fluidsynth_engine.hpp"

#include <QAbstractListModel>
#include <QString>
#include <vector>

namespace harmonia::ui {

class PresetListModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY presetsChanged)

public:
    enum Roles {
        BankRole = Qt::UserRole + 1,
        ProgramRole,
        NameRole,
        CategoryRole
    };

    explicit PresetListModel(QObject* parent = nullptr);

    void setPresets(const std::vector<harmonia::audio::PresetInfo>& presets);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] QString filterText() const { return filter_text_; }
    void setFilterText(const QString& text);
    [[nodiscard]] int totalCount() const { return static_cast<int>(all_presets_.size()); }

    Q_INVOKABLE int findIndex(int bank, int program) const;
    Q_INVOKABLE QVariantMap get(int row) const;

signals:
    void filterTextChanged();
    void presetsChanged();

private:
    struct Entry {
        int bank{0};
        int program{0};
        QString name;
        QString category;
    };

    void rebuildFilter();
    static QString inferCategory(int bank, int program);

    std::vector<Entry> all_presets_;
    std::vector<Entry> filtered_;
    QString filter_text_;
};

} // namespace harmonia::ui