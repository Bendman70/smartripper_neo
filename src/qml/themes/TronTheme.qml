pragma Singleton
import QtQuick

QtObject {
    // Farben (Tron-Design)
    readonly property color backgroundColor: "#0a0a0c"
    readonly property color surfaceColor: "#12141a"
    readonly property color controlBackgroundColor: "#1a1e28"
    readonly property color neonCyan: "#00f0ff"
    readonly property color neonBlue: "#0077ff"
    readonly property color textLight: "#a6e3e9"       // Ein kühles, sanftes Hellblau statt hartem Weiß
    readonly property color textSelected: "#00f0ff"    // Leuchtendes Cyan für selektierte Texte

    // Zusätzliche UI- & Rahmenfarben (für Dialoge & Schattierungen)
    readonly property color headerBackgroundColor: "#1b2436"
    readonly property color pressedBackgroundColor: "#090d14"
    readonly property color borderColor: "#2f4268"
    readonly property color topShadeColor: "#2f4268"
    readonly property color bottomShadeColor: "#04060a"

    // Kategorie-Gruppenboxen & Selektion (Cyberpunk Cyan/Blau statt Braun/Orange)
    readonly property color categoryBackground: "#09121a"     // Sehr dunkles Blau
    readonly property color categoryBorder: "#0077ff"         // Neon-Blau
    readonly property color categoryText: "#00f0ff"           // Neon-Cyan
    readonly property color itemSelectionBackground: "#122a38" // Kühler, dunkler Selektions-Hintergrund
    readonly property color itemSelectionBorder: "#00f0ff"     // Leuchtender Cyan-Rahmen

    // Rahmen & Radien
    readonly property int borderWidth: 1
    readonly property int uiRadius: 4
/*
    //Textfarben
    readonly property color textCyan: "#a6e3e9"       // Ein kühles, sanftes Hellblau statt hartem Weiß
    readonly property color textBlue: "#a6e3e9"       // Ein kühles, sanftes Hellblau statt hartem Weiß
    readonly property color textGreen: "#a6e3e9"       // Ein kühles, sanftes Hellblau statt hartem Weiß
    readonly property color textOrange: "#a6e3e9"       // Ein kühles, sanftes Hellblau statt hartem Weiß
    readonly property color textSelected: "#00f0ff"    // Leuchtendes Cyan für selektierte Texte

    readonly property color colBackground: "#07090e"
    readonly property color colNeonCyan: "#00f0ff"
    readonly property color colNeonBlue: "#0077ff"
    readonly property color colTextLight: "#e0e6ed"
    readonly property color colTextDark: "#07090e"
    */
}