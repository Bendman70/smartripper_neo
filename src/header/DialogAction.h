#pragma once

#include <QObject>

/**
 * @file DialogAction.h
 * @brief Zentrales Namespace-Enum für systemweite UI-Dialog-Aktionen und Bestätigungen.
 */
namespace DialogTypes {
Q_NAMESPACE

/// Definiert die verschiedenen ausstehenden UI-Dialog-Aktionen
enum class Action {
    None,
    DriveRanking,
    ModeChange,
    RecoverySession,
    LoadSession,    // Neu: Session-Lade-Vorgang in der Warteschlange
    SaveSession
};
Q_ENUM_NS(Action)
}

// Bequemes Type-Alias zur direkten Verwendung im gesamten Projekt
using DialogAction = DialogTypes::Action;