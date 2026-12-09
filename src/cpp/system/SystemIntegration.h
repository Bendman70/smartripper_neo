#pragma once

#include <QObject>
#include <QString>

class SystemIntegration : public QObject {
    Q_OBJECT
public:
    virtual ~SystemIntegration() override;

    virtual void suppressAutoPlay() = 0;
    virtual void restoreAutoPlay() = 0;
    virtual bool ejectMedium(const QString &mountPointOrDevice) = 0;

    /**
     * @brief Factory-Methode zur Erstellung der passenden Plattform-Instanz.
     * @param parent QObject Elternobjekt.
     * @return Zeiger auf die erstellte SystemIntegration-Instanz.
     */
    static SystemIntegration* createInstance(QObject *parent = nullptr);

    /**
     * @brief Liefert die globale Singleton-Instanz der SystemIntegration.
     */
    static SystemIntegration* instance();

#ifdef SMARTRIPPER_TESTING
    using TestInstanceFactory = SystemIntegration* (*)(QObject *parent);
    static void setTestInstanceFactory(TestInstanceFactory factory);
#endif

protected:
    /**
     * @brief Geschützter Konstruktor, damit Instanzen nur über die Factory erstellt werden können.
     * @param parent QObject Elternobjekt.
     */
    explicit SystemIntegration(QObject *parent = nullptr);

private:
    // Kopierschutz für Singletons
    SystemIntegration(const SystemIntegration&) = delete;
    SystemIntegration& operator=(const SystemIntegration&) = delete;
};