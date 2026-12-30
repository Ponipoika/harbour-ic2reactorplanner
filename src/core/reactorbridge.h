#ifndef IC2_REACTORBRIDGE_H
#define IC2_REACTORBRIDGE_H

#include <QObject>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QThread>
#include <atomic>

#include "core/generator.h"
#include "core/materials.h"

class GeneratorWorker : public QThread {
    Q_OBJECT
public:
    explicit GeneratorWorker(QObject *parent = nullptr) : QThread(parent), cancelFlag(false) {}
    ic2::GeneratorCriteria criteria;
    ic2::GeneratorResult result;
    std::atomic<bool> cancelFlag;

signals:
    void progress(int percent, int evaluated, int feasibleCount);

protected:
    void run() override;
};

class ReactorBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList versions READ versions NOTIFY versionsChanged)
    Q_PROPERTY(QStringList versionNames READ versionNames NOTIFY versionsChanged)
    Q_PROPERTY(int versionIndex READ versionIndex WRITE setVersionIndex NOTIFY versionIndexChanged)
    Q_PROPERTY(int chambers READ chambers WRITE setChambers NOTIFY chambersChanged)
    Q_PROPERTY(bool fluidMode READ fluidMode WRITE setFluidMode NOTIFY fluidModeChanged)
    Q_PROPERTY(QVariantList components READ components NOTIFY componentsChanged)
    Q_PROPERTY(QVariantList grid READ grid NOTIFY gridChanged)
    Q_PROPERTY(QVariantMap stats READ stats NOTIFY statsChanged)
    Q_PROPERTY(QVariantList details READ details NOTIFY statsChanged)
    Q_PROPERTY(QVariantList materials READ materials NOTIFY statsChanged)
    Q_PROPERTY(int selectedComponentId READ selectedComponentId WRITE setSelectedComponentId NOTIFY selectedComponentChanged)
    Q_PROPERTY(QString selectedComponentName READ selectedComponentName NOTIFY selectedComponentChanged)
    Q_PROPERTY(bool selectedStackable READ selectedStackable NOTIFY selectedComponentChanged)
    Q_PROPERTY(int selectedStackSize READ selectedStackSize WRITE setSelectedStackSize NOTIFY selectedStackSizeChanged)
    Q_PROPERTY(QString lastMessage READ lastMessage WRITE setLastMessage NOTIFY lastMessageChanged)
    Q_PROPERTY(bool generating READ generating NOTIFY generatingChanged)
    Q_PROPERTY(int generationProgress READ generationProgress NOTIFY generationProgressChanged)
    Q_PROPERTY(int generationAttempts READ generationAttempts NOTIFY generationAttemptsChanged)
    Q_PROPERTY(int generationTotalAttempts READ generationTotalAttempts NOTIFY generationTotalAttemptsChanged)
    Q_PROPERTY(QString generationStatus READ generationStatus NOTIFY generationStatusChanged)
    Q_PROPERTY(QVariantMap generatorSettings READ generatorSettings WRITE setGeneratorSettings NOTIFY generatorSettingsChanged)
    Q_PROPERTY(QVariantList schemas READ schemas NOTIFY schemasChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QVariantList languageOptions READ languageOptions NOTIFY languageChanged)

public:
    explicit ReactorBridge(QObject *parent = nullptr);
    ~ReactorBridge() override;

    QVariantList versions() const;
    QStringList versionNames() const;
    int versionIndex() const { return m_versionIndex; }
    void setVersionIndex(int idx);
    int chambers() const { return m_chambers; }
    void setChambers(int c);
    bool fluidMode() const { return m_fluidMode; }
    void setFluidMode(bool b);
    QVariantList components() const { return m_components; }
    QVariantList grid() const { return m_grid; }
    QVariantMap stats() const { return m_statsMap; }
    QVariantList details() const { return m_details; }
    QVariantList materials() const { return m_materials; }
    int selectedComponentId() const { return m_selectedComponentId; }
    void setSelectedComponentId(int id);
    QString selectedComponentName() const { return m_selectedComponentName; }
    bool selectedStackable() const;
    int selectedStackSize() const { return m_selectedStackSize; }
    void setSelectedStackSize(int stack);
    QString lastMessage() const { return m_lastMessage; }
    void setLastMessage(const QString &msg);
    bool generating() const { return m_worker != nullptr; }
    int generationProgress() const { return m_progress; }
    int generationAttempts() const { return m_generationAttempts; }
    int generationTotalAttempts() const { return m_generationTotalAttempts; }
    QString generationStatus() const { return m_generationStatus; }
    QVariantMap generatorSettings() const { return m_generatorSettings; }
    void setGeneratorSettings(const QVariantMap &settings);
    QVariantList schemas() const { return m_schemas; }
    QString language() const { return m_language; }
    void setLanguage(const QString &code);
    QString effectiveLanguage() const;
    QVariantList languageOptions() const;
    Q_INVOKABLE void retranslate();

    Q_INVOKABLE void paintCell(int x, int y);
    Q_INVOKABLE void setCell(int x, int y, int compId);
    Q_INVOKABLE void setCellStack(int x, int y, int compId, int stackSize);
    Q_INVOKABLE void clearCell(int x, int y);
    Q_INVOKABLE void clearGrid();
    Q_INVOKABLE QVariantMap importToken(const QString &token);
    Q_INVOKABLE QVariantMap exportToken(const QString &format);
    Q_INVOKABLE QStringList fuelModes(int versionIndex) const;
    Q_INVOKABLE int attemptsForEffort(int effort) const;
    Q_INVOKABLE int restartsForEffort(int effort) const;
    Q_INVOKABLE void generate(const QVariantMap &criteria);
    Q_INVOKABLE void cancelGeneration();
    Q_INVOKABLE void runSimulation();
    Q_INVOKABLE void storeCurrentSchema();
    Q_INVOKABLE void loadSchemaEntry(const QString &id);
    Q_INVOKABLE void deleteSchemaEntry(const QString &id);

signals:
    void versionsChanged();
    void versionIndexChanged();
    void chambersChanged();
    void fluidModeChanged();
    void componentsChanged();
    void gridChanged();
    void statsChanged();
    void selectedComponentChanged();
    void selectedStackSizeChanged();
    void lastMessageChanged();
    void generatingChanged();
    void generationProgressChanged();
    void generationAttemptsChanged();
    void generationTotalAttemptsChanged();
    void generationStatusChanged();
    void generatorSettingsChanged();
    void schemasChanged();
    void languageChanged();
    void generationFinished(bool feasible, const QString &message);

private slots:
    void onWorkerFinished();

private:
    const ic2::VersionProfile *currentVersion() const;
    void rebuildComponents();
    void rebuildGrid();
    void rebuildDetailsAndStats();
    void simulate();
    void applyGeneratedResult(const ic2::GeneratorResult &result,
                              const ic2::GeneratorCriteria &criteria);
    QString formatTicks(double ticks) const;
    QString statsTextFor(const ic2::ComponentSpec &spec) const;
    QString schemaFilePath() const;
    QString configFilePath() const;
    void loadLanguagePreference();
    bool saveLanguagePreference();
    void loadSchemas();
    bool saveSchemas();
    void rebuildSchemasModel();
    bool addSchemaEntry(const ic2::Layout &layout, const ic2::SimStats &stats,
                        const ic2::VersionProfile &ver, const QString &source, const QString &title);
    void resetSelectedBrushIfUnavailable();
    QVariantMap schemaEntryFromLayout(const ic2::Layout &layout, const ic2::SimStats &stats,
                                      const ic2::VersionProfile &ver, const QString &source,
                                      const QString &title) const;

    int m_versionIndex;
    int m_chambers;
    bool m_fluidMode;
    ic2::Layout m_layout;
    ic2::SimStats m_sim;
    int m_selectedComponentId;
    QString m_selectedComponentName;
    int m_selectedStackSize;
    QString m_lastMessage;
    int m_progress;
    int m_generationAttempts;
    int m_generationTotalAttempts;
    QString m_generationStatus;
    QVariantMap m_generatorSettings;
    QVariantList m_components;
    QVariantList m_grid;
    QVariantMap m_statsMap;
    QVariantList m_details;
    QVariantList m_materials;
    GeneratorWorker *m_worker;
    ic2::GeneratorCriteria m_pendingCriteria;
    QVariantList m_recentRaw;
    QVariantList m_storedRaw;
    QVariantList m_schemas;
    int m_schemaSeq;
    QString m_language;
    bool m_lastMessageIsDefault;
};

#endif
