#pragma once

#include "chl.h"

#include <QAbstractTableModel>
#include <QColor>
#include <QSet>
#include <functional>
#include <memory>

enum class EditorMode { Channels, Transponders, Favourites };

namespace TableColumns {
QStringList forMode(EditorMode mode);
QSet<int> centered(EditorMode mode);
QString inlineKey(EditorMode mode, int column);
}

struct T2MiCount {
    int count = 0;
    qlonglong pg = 0;
    qlonglong plp = 0;
    qlonglong pid = 0;
};

class TableData {
public:
    std::shared_ptr<ChlDocument> doc;
    EditorMode mode = EditorMode::Channels;
    QHash<qlonglong, int> channelsByTp;
    QHash<qlonglong, int> tpsBySat;
    QHash<qlonglong, int> channelsBySat;
    QHash<qlonglong, T2MiCount> t2miByTp;

    void rebuild(const std::shared_ptr<ChlDocument>& doc, EditorMode mode);
    QString value(const JObjectPtr& object, int column, int rowIndex) const;
    QString searchText(const JObjectPtr& object, int rowIndex) const;
};

class ChlTableModel : public QAbstractTableModel {
public:
    explicit ChlTableModel(QObject* parent = nullptr);

    void prepare(const std::shared_ptr<ChlDocument>& doc, EditorMode mode);
    void setRows(const QVector<JObjectPtr>& rows);
    JObjectPtr objectAt(int row) const;
    int visibleCount() const { return m_rows.size(); }
    EditorMode mode() const { return m_mode; }

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    int columnCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;

    std::function<bool(const JObjectPtr&, const QString&, const QString&)> inlineEdit;
    TableData table;
    bool dark = true;

private:
    QVector<JObjectPtr> m_rows;
    EditorMode m_mode = EditorMode::Channels;
};

class UndoCommand {
public:
    virtual ~UndoCommand() = default;
    virtual void undo() = 0;
    virtual void redo() = 0;
    virtual QString text() const = 0;
};

class UndoStack {
public:
    void push(const std::shared_ptr<UndoCommand>& command);
    bool undo();
    bool redo();
    bool canUndo() const { return m_index > 0; }
    bool canRedo() const { return m_index < m_commands.size(); }
    void setClean() { m_cleanIndex = m_index; }
    bool isClean() const { return m_index == m_cleanIndex; }
    void clear();
    QString undoText() const;
    QString redoText() const;
    int count() const { return m_commands.size(); }

private:
    QVector<std::shared_ptr<UndoCommand>> m_commands;
    int m_index = 0;
    int m_cleanIndex = 0;
};

class DocumentController {
public:
    DocumentController(const std::shared_ptr<ChlDocument>& doc,
                       EditorMode mode,
                       std::shared_ptr<ChlTableModel> model,
                       std::shared_ptr<UndoStack> undo);

    std::shared_ptr<ChlDocument> doc() const { return m_doc; }
    ChlTableModel* model() const { return m_model.get(); }
    UndoStack* undoStack() const { return m_undo.get(); }
    EditorMode editorMode() const { return m_editorMode; }
    qlonglong nextIndex(const QString& kind = TV) const { return m_doc->nextIndex(kind); }

    QString category;
    int sortColumn = -1;
    Qt::SortOrder sortOrder = Qt::AscendingOrder;
    QString searchText;
    QString flagFilter;

    void setCategory(const QString& category);
    void sortBy(int column, Qt::SortOrder order);
    void resetSort();
    void setSearch(const QString& text);
    void setFlagFilter(const QString& flag);
    void rebuildRows();
    void rebuildFromDocument();

    QVector<JObjectPtr> objectsForCategory() const;
    QHash<QString, int> categoryCounts() const;
    QString categoryLabel(const QString& category) const;

    void editObject(const JObjectPtr& object,
                    const QVector<QPair<QString, JValue>>& updates,
                    const QString& text = QStringLiteral("Edit"));
    void editObjects(const QVector<QPair<JObjectPtr, QVector<QPair<QString, JValue>>>>& edits,
                     const QString& text = QStringLiteral("Edit"));
    void addObject(const JObjectPtr& object, const QString& text = QStringLiteral("Add"));
    void deleteObjects(const QVector<JObjectPtr>& objects, const QString& text = QStringLiteral("Delete"));
    void moveObject(const JObjectPtr& object, const JObjectPtr& target,
                    const QString& text = QStringLiteral("Move"));
    void normalize();
    void setFlags(const QVector<JObjectPtr>& objects, const QString& key, int value);
    JObjectPtr duplicateChannel(const JObjectPtr& object);

    void undo();
    void redo();
    bool canUndo() const { return m_undo->canUndo(); }
    bool canRedo() const { return m_undo->canRedo(); }
    bool isModified() const { return !m_undo->isClean(); }
    void markSaved();

    bool save(const QString& target, QString* error = nullptr);

    std::function<void()> changed;
    JObjectPtr takePendingSelection();

private:
    void afterChange();
    void notifyChanged();

    std::shared_ptr<ChlDocument> m_doc;
    EditorMode m_editorMode = EditorMode::Channels;
    std::shared_ptr<ChlTableModel> m_model;
    std::shared_ptr<UndoStack> m_undo;
    JObjectPtr m_pendingSelection;
};
