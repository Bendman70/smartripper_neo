#pragma once

#include <QString>
#include <QHash>

namespace LanguageUtils {

inline QString getLanguageName(const QString &isoCode) {
    static const QHash<QString, QString> langMap = {
        {"de", "Deutsch"},
        {"en", "Englisch"},
        {"fr", "Französisch"},
        {"es", "Spanisch"},
        {"it", "Italienisch"},
        {"ja", "Japanisch"},
        {"zh", "Chinesisch"},
        {"ru", "Russisch"},
        {"nl", "Niederländisch"},
        {"pl", "Polnisch"},
        {"pt", "Portugiesisch"},
        {"sv", "Schwedisch"},
        {"da", "Dänisch"},
        {"fi", "Finnisch"},
        {"no", "Norwegisch"},
        {"el", "Griechisch"},
        {"tr", "Türkisch"},
        {"cs", "Tschechisch"},
        {"hu", "Ungarisch"},
        {"ro", "Rumänisch"},
        {"ko", "Koreanisch"},
        {"ar", "Arabisch"},
        {"hi", "Hindi"},
        {"hr", "Kroatisch"},
        {"sr", "Serbisch"},
        {"sk", "Slowakisch"},
        {"sl", "Slowenisch"},
        {"uk", "Ukrainisch"},
        {"he", "Hebräisch"},
        {"vi", "Vietnamesisch"},
        {"th", "Thailändisch"}
    };

    QString lowerCode = isoCode.toLower().trimmed();
    return langMap.value(lowerCode, isoCode.toUpper());
}

} // namespace LanguageUtils