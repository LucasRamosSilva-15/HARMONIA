#include "harmonia/ui/preset_list_model.hpp"

namespace harmonia::ui {

PresetListModel::PresetListModel(QObject* parent)
    : QAbstractListModel(parent) {}

QString PresetListModel::inferCategory(int bank, int program) {
    if (bank == 128) return QStringLiteral("Percussao");
    if (program <= 7) return QStringLiteral("Piano");
    if (program <= 15) return QStringLiteral("Cromatica");
    if (program <= 23) return QStringLiteral("Orgao");
    if (program <= 31) return QStringLiteral("Guitarra");
    if (program <= 39) return QStringLiteral("Baixo");
    if (program <= 47) return QStringLiteral("Cordas");
    if (program <= 55) return QStringLiteral("Ensemble");
    if (program <= 63) return QStringLiteral("Metais");
    if (program <= 71) return QStringLiteral("Palhetas");
    if (program <= 79) return QStringLiteral("Sopros");
    if (program <= 95) return QStringLiteral("Synth");
    return QStringLiteral("Efeitos");
}

void PresetListModel::setPresets(const std::vector<harmonia::audio::PresetInfo>& presets) {
    all_presets_.clear();
    all_presets_.reserve(presets.size());
    for (const auto& p : presets) {
        all_presets_.push_back(Entry{
            p.bank,
            p.program,
            QString::fromStdString(p.name),
            inferCategory(p.bank, p.program)
        });
    }
    rebuildFilter();
    emit presetsChanged();
}

int PresetListModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return static_cast<int>(filtered_.size());
}

QVariant PresetListModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= static_cast<int>(filtered_.size())) {
        return {};
    }
    const auto& entry = filtered_[static_cast<std::size_t>(index.row())];
    switch (role) {
        case BankRole: return entry.bank;
        case ProgramRole: return entry.program;
        case NameRole: return entry.name;
        case CategoryRole: return entry.category;
        default: return {};
    }
}

QHash<int, QByteArray> PresetListModel::roleNames() const {
    return {
        {BankRole, "bank"},
        {ProgramRole, "program"},
        {NameRole, "name"},
        {CategoryRole, "category"}
    };
}

void PresetListModel::setFilterText(const QString& text) {
    if (filter_text_ == text) return;
    filter_text_ = text;
    rebuildFilter();
    emit filterTextChanged();
}

void PresetListModel::rebuildFilter() {
    beginResetModel();
    filtered_.clear();
    const QString needle = filter_text_.trimmed();
    for (const auto& e : all_presets_) {
        if (needle.isEmpty() ||
            e.name.contains(needle, Qt::CaseInsensitive) ||
            e.category.contains(needle, Qt::CaseInsensitive)) {
            filtered_.push_back(e);
        }
    }
    endResetModel();
}

int PresetListModel::findIndex(int bank, int program) const {
    for (std::size_t i = 0; i < filtered_.size(); ++i) {
        if (filtered_[i].bank == bank && filtered_[i].program == program) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

QVariantMap PresetListModel::get(int row) const {
    if (row < 0 || row >= static_cast<int>(filtered_.size())) {
        return {};
    }
    const auto& e = filtered_[static_cast<std::size_t>(row)];
    return {
        {"bank", e.bank},
        {"program", e.program},
        {"name", e.name},
        {"category", e.category}
    };
}

} // namespace harmonia::ui