#pragma once

#include "chl.h"
#include "model.h"

#include <QObject>
#include <QTimer>
#include <QAbstractItemModel>
#include <QByteArray>
#include <QPair>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QVariant>
#include <QVector>
#include <memory>

class QNetworkAccessManager;
class QNetworkReply;

class QmlController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString filePath READ filePath NOTIFY filePathChanged)
    Q_PROPERTY(QString fileName READ fileName NOTIFY filePathChanged)
    Q_PROPERTY(QString piconFolder READ piconFolder NOTIFY piconFolderChanged)
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY modeChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY categoryChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(int sortColumn READ sortColumn NOTIFY sortChanged)
    Q_PROPERTY(int sortOrder READ sortOrder NOTIFY sortChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY darkChanged)
    Q_PROPERTY(bool underWine READ underWine CONSTANT)
    Q_PROPERTY(double uiScale READ uiScale WRITE setUiScale NOTIFY uiScaleChanged)
    Q_PROPERTY(int totalCount READ totalCount NOTIFY countsChanged)
    Q_PROPERTY(int visibleCount READ visibleCount NOTIFY countsChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusChanged)
    Q_PROPERTY(bool hasSelection READ hasSelection NOTIFY selectionChanged)
    Q_PROPERTY(QAbstractItemModel* tableModel READ tableModelObj NOTIFY modelChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY undoChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY undoChanged)
    Q_PROPERTY(int windowX READ windowX NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowY READ windowY NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowWidth READ windowWidth NOTIFY windowGeometryChanged)
    Q_PROPERTY(int windowHeight READ windowHeight NOTIFY windowGeometryChanged)
    Q_PROPERTY(bool windowMaximized READ windowMaximized NOTIFY windowGeometryChanged)
    Q_PROPERTY(double sidebarWidth READ sidebarWidth WRITE setSidebarWidth NOTIFY layoutChanged)
    Q_PROPERTY(double inspectorHeight READ inspectorHeight WRITE setInspectorHeight NOTIFY layoutChanged)
    Q_PROPERTY(double inspectorWidth READ inspectorWidth WRITE setInspectorWidth NOTIFY layoutChanged)
    Q_PROPERTY(double summaryHeight READ summaryHeight WRITE setSummaryHeight NOTIFY layoutChanged)
    Q_PROPERTY(QVariantList aiAgents READ aiAgents NOTIFY aiSettingsChanged)
    Q_PROPERTY(int aiRetryLimit READ aiRetryLimit NOTIFY aiSettingsChanged)

public:
    explicit QmlController(QObject* parent = nullptr);

    struct AiAgent {
        QString id;
        QString name;
        QString preset;
        QString baseUrl;
        QString model;
        QString apiKey;
        bool enabled = true;
    };

    struct DocState {
        std::shared_ptr<ChlDocument> doc;
        std::shared_ptr<ChlTableModel> model;
        std::shared_ptr<UndoStack> undo;
        std::shared_ptr<DocumentController> controller;
        EditorMode mode = EditorMode::Channels;
        QString category = QStringLiteral("all");
        QString searchText;
        int sortColumn = -1;
        Qt::SortOrder sortOrder = Qt::AscendingOrder;
        QVector<int> selectedRows;
    };

    DocState* current();
    const DocState* current() const;

    ChlTableModel* model() const;
    QAbstractItemModel* tableModelObj() const { return model(); }

    QString filePath() const;
    QString fileName() const;
    QString piconFolder() const { return m_piconFolder; }
    int mode() const;
    QString category() const;
    QString searchText() const { return m_searchText; }
    int sortColumn() const { return m_sortColumn; }
    int sortOrder() const { return static_cast<int>(m_sortOrder); }
    bool dark() const { return m_dark; }
    bool underWine() const;
    double uiScale() const { return m_scale; }
    int totalCount() const;
    int visibleCount() const;
    QString statusText() const { return m_statusText; }
    bool hasSelection() const { return !m_selectedRows.isEmpty(); }
    bool canUndo() const;
    bool canRedo() const;
    int windowX() const { return m_windowX; }
    int windowY() const { return m_windowY; }
    int windowWidth() const { return m_windowWidth; }
    int windowHeight() const { return m_windowHeight; }
    bool windowMaximized() const { return m_windowMaximized; }
    double sidebarWidth() const { return m_sidebarWidth; }
    double inspectorHeight() const { return m_inspectorHeight; }
    double inspectorWidth() const { return m_inspectorWidth; }
    double summaryHeight() const { return m_summaryHeight; }
    QVariantList aiAgents() const;
    int aiRetryLimit() const { return m_aiRetryLimit; }

    Q_INVOKABLE bool openFile(const QString& path);
    Q_INVOKABLE bool saveFile(const QString& path = QString());
    Q_INVOKABLE void newFile();
    Q_INVOKABLE void closeTab(int index = -1);
    Q_INVOKABLE void setActiveTab(int index);
    Q_INVOKABLE void setMode(int mode);
    Q_INVOKABLE void setCategory(const QString& category);
    Q_INVOKABLE void setSearchText(const QString& text);
    Q_INVOKABLE void setDark(bool dark);
    Q_INVOKABLE void setUiScale(double scale);
    Q_INVOKABLE void sortByColumn(int column);
    Q_INVOKABLE void selectRows(const QVariantList& rows);
    Q_INVOKABLE void deleteSelection();
    Q_INVOKABLE void duplicateSelection();
    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();
    Q_INVOKABLE void renumber();
Q_INVOKABLE QVariantList columnLabels();
    Q_INVOKABLE QString cellText(int row, int column);
    Q_INVOKABLE QVariantMap rowDetails(int row);
    Q_INVOKABLE QVariantMap objectForEdit(int row);
    Q_INVOKABLE QVariantMap transponderDetails(int index);
    Q_INVOKABLE QVariantList tabs();
    Q_INVOKABLE bool isRowSelected(int row);
    Q_INVOKABLE QVariantList satellites();
    Q_INVOKABLE QVariantList allTransponders();
    Q_INVOKABLE void addChannel();
    Q_INVOKABLE void addSatellite();
    Q_INVOKABLE void addTransponder();
    Q_INVOKABLE void addFavorite();
    Q_INVOKABLE bool applyObjectEdit(int row, const QVariantMap& fields);
    Q_INVOKABLE void setFlag(const QString& key, int value);
    Q_INVOKABLE void moveSelection(int delta);
    Q_INVOKABLE bool exportCsv(const QString& path);
    Q_INVOKABLE QString openFileDialog();
    Q_INVOKABLE QString saveFileDialog();
    Q_INVOKABLE QString exportFileDialog();
    Q_INVOKABLE QUrl piconUrl(int row) const;
    Q_INVOKABLE void ensurePiconFolderChosenOnFirstRun();
    Q_INVOKABLE QVariantMap choosePiconForChannel(int row);
    Q_INVOKABLE void choosePiconFolder();
    Q_INVOKABLE void clearPiconFolder();
    Q_INVOKABLE QVariantMap convertEnigma2Picons();
    Q_INVOKABLE void startLyngsatDownload(bool includeTv, bool includeRadio,
                                          bool overwriteExisting,
                                          const QVariantList& satelliteIndices = QVariantList());
    Q_INVOKABLE void cancelLyngsatDownload();
    Q_INVOKABLE QString validate();
    Q_INVOKABLE void reload();
    Q_INVOKABLE QVariantMap t2miSummaryMap();
    Q_INVOKABLE void setMultistream(int tpIndex, int plsNumber, int msTp, int msIsid,
                                    int tsnTp, int tsnId);
    Q_INVOKABLE void setT2mi(int tpIndex, int pg, int plp, int pid, bool enable,
                             bool allOnTransponder);
    Q_INVOKABLE QVariantList categories();
    Q_INVOKABLE QVariantMap stats();
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void rebuild();
    Q_INVOKABLE void updateStatus();
    Q_INVOKABLE void saveWindowGeometry(int x, int y, int width, int height, bool maximized);
    Q_INVOKABLE void setSidebarWidth(double width);
    Q_INVOKABLE void setInspectorHeight(double height);
    Q_INVOKABLE void setInspectorWidth(double width);
    Q_INVOKABLE void setSummaryHeight(double height);
    Q_INVOKABLE void moveSatellite(int satIndex, int delta);
    Q_INVOKABLE void sortSatellites(const QString& mode);
    Q_INVOKABLE void sortChannels(const QString& mode);
    Q_INVOKABLE QVariantList aiPresets() const;
    Q_INVOKABLE QVariantList activeAiAgents() const;
    Q_INVOKABLE QString aiConfigFilePath() const;
    Q_INVOKABLE bool saveAiSettings(const QVariantList& agents, int retryLimit);
    Q_INVOKABLE void testAiConnection(const QString& baseUrl, const QString& model,
                                      const QString& apiKey, const QString& requestId);
    Q_INVOKABLE QVariantMap nameTranslationStats();
    Q_INVOKABLE void startNameTranslation();
    Q_INVOKABLE void cancelNameTranslation();
    Q_INVOKABLE bool applyNameTranslations(const QVariantMap& translations);

signals:
    void filePathChanged();
    void piconFolderChanged();
    void lyngsatProgress(int done, int total, const QString& message);
    void lyngsatFinished(const QVariantMap& result);
    void aiSettingsChanged();
    void aiTestFinished(bool ok, const QString& message, const QString& requestId);
    void translationProgress(int done, int total, const QString& message);
    void translationFinished(const QVariantList& rows, const QString& error);
    void modeChanged();
    void windowGeometryChanged();
    void layoutChanged();
    void categoryChanged();
    void searchTextChanged();
    void sortChanged();
    void darkChanged();
    void uiScaleChanged();
    void countsChanged();
    void statusChanged();
    void selectionChanged();
    void undoChanged();
    void tabsChanged();
    void modelChanged();
    void errorOccurred(const QString& message);

private:
    struct LyngsatPageTask {
        QString url;
        bool radio = false;
        QVector<JObjectPtr> channels;
    };
    struct LyngsatDownloadItem {
        QString stem;
        QString logoUrl;
    };

    void connectCurrent();
    void saveSettings() const;
    void rebuildPiconIndex();
    bool currentTabPristine() const;
    void lyngsatFetchNextPage();
    void lyngsatOnPageFinished(QNetworkReply* reply);
    void lyngsatStartNextLogo();
    void lyngsatOnLogoFinished(QNetworkReply* reply);
    void lyngsatSaveLogo(const LyngsatDownloadItem& item, const QByteArray& bytes);
    void lyngsatFinish(const QString& error = QString());
    bool lyngsatPiconExists(const QString& stem) const;
    void sendTranslationBatch();
    void onTranslationReply(QNetworkReply* reply);
    void finishTranslation(const QString& error);
    void handleTranslationFailure(const QString& error, bool retryable);
    void loadAiConfig();
    bool saveAiConfig() const;

    QVector<DocState> m_tabs;
    int m_activeTab = -1;
    bool m_dark = true;
    QString m_piconFolder;
    bool m_piconFolderConfigured = false;
    QHash<QString, QString> m_piconFiles;

    QNetworkAccessManager* m_network = nullptr;
    QNetworkReply* m_lyngsatReply = nullptr;
    std::shared_ptr<ChlDocument> m_lyngsatDoc;
    bool m_lyngsatRunning = false;
    bool m_lyngsatCancelled = false;
    bool m_lyngsatOverwrite = false;
    QVector<LyngsatPageTask> m_lyngsatPages;
    QVector<LyngsatDownloadItem> m_lyngsatItems;
    QSet<QString> m_lyngsatScheduledStems;
    QHash<QString, QByteArray> m_lyngsatLogoCache;
    QVariantMap m_lyngsatResult;
    int m_lyngsatPageIndex = 0;
    int m_lyngsatItemIndex = 0;
    int m_lyngsatCandidates = 0;
    int m_lyngsatMatched = 0;
    int m_lyngsatCreated = 0;
    int m_lyngsatAlreadyExists = 0;
    int m_lyngsatNoMatch = 0;
    int m_lyngsatDownloadFailed = 0;
    int m_lyngsatPageFailures = 0;
    QVector<AiAgent> m_aiAgents;
    int m_aiRetryLimit = 2;
    QNetworkReply* m_aiTestReply = nullptr;
    QNetworkReply* m_translateReply = nullptr;
    QVector<AiAgent> m_translateAgents;
    int m_translateAgentIndex = 0;
    int m_translateRetryCount = 0;
    QTimer m_translateRetryTimer;
    bool m_translateRunning = false;
    bool m_translateCancelled = false;
    std::shared_ptr<ChlDocument> m_translateDoc;
    QVector<QPair<JObjectPtr, QString>> m_translateTargets;
    QStringList m_translateUniqueNames;
    QVector<QString> m_translateTranslations;
    int m_translateNextIndex = 0;
    int m_translateDoneCount = 0;
    int m_translateTotal = 0;

    double m_scale = 1.0;
    QString m_statusText = QStringLiteral("Ready");
    QString m_searchText;
    int m_sortColumn = -1;
    Qt::SortOrder m_sortOrder = Qt::AscendingOrder;
    QVector<int> m_selectedRows;
    QString m_category = QStringLiteral("all");
    int m_windowX = 80;
    int m_windowY = 60;
    int m_windowWidth = 1680;
    int m_windowHeight = 1020;
    bool m_windowMaximized = false;
    double m_sidebarWidth = 320.0;
    double m_inspectorHeight = 200.0;
    double m_inspectorWidth = 312.0;
    double m_summaryHeight = 112.0;
    // Debounces saveSettings() so a slider/splitter drag does not hammer the
    // disk (or the Windows registry) on every mouse move.  The UI itself stays
    // live via the property signals; only the settings write is deferred.
    QTimer m_settingsSaveTimer;
};
