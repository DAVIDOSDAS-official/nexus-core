import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.nexus.scene as Nexus

Kirigami.FormLayout {
    id: root
    twinFormLayouts: parentLayout

    property string cfg_Theme
    property int cfg_Level
    property alias formLayout: root

    Nexus.ThemeFolder {
        id: folder
        wanted: root.cfg_Theme
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Theme:")
        model: folder.themes
        textRole: "name"
        valueRole: "id"
        currentIndex: folder.themes.findIndex(theme => theme.id === folder.used)
        onActivated: root.cfg_Theme = currentValue
    }

    QQC2.ComboBox {
        Kirigami.FormData.label: i18n("Movement:")
        // The order is the number that is saved.
        model: [i18n("Still"), i18n("Balanced"), i18n("Full")]
        currentIndex: root.cfg_Level
        onActivated: root.cfg_Level = currentIndex
    }

    QQC2.Label {
        text: i18n("It stands still on battery, behind maximised and full-screen windows, and when animation speed is set to Instant.")
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        font: Kirigami.Theme.smallFont
    }

    QQC2.Label {
        visible: folder.problem !== ""
        text: i18n("The chosen theme cannot be used: %1", folder.problem)
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
    }
}
