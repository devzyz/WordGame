import QtQuick 2.15
import QtQuick.Controls
import "../basic"
import "../commonUI"

Rectangle {
    id: rightMainItem

    function showRootPage(pageUrl) {
        AppRouter.clearBackHandlers()
        rightMainStackView.clear(StackView.Immediate)
        rightMainStackView.push(pageUrl, {}, StackView.Immediate)
    }

    Connections {
        target: AppRouter

        function onSig_open_home_page() {
            rightMainItem.showRootPage("rightPage/HomePage.qml")
        }

        function onSig_openp_practice_page() {
            rightMainItem.showRootPage("rightPage/PracticePage.qml")
        }

        function onSig_open_competition_page() {
            rightMainItem.showRootPage("rightPage/CompetitionPage.qml")
        }

        function onSig_open_setting_page() {
            rightMainItem.showRootPage("rightPage/SettingPage.qml")
        }

        function onSig_open_wordgame_page(bookId, category, state, allowEdit) {
            rightMainStackView.push("WordGamePage.qml", {
                                        "bookId": bookId,
                                        "category": category,
                                        "state": state,
                                        "allowEdit": allowEdit === true
                                    })
            AppRouter.pushBackHandler(function() {
                if (rightMainStackView.depth > 1) {
                    rightMainStackView.pop()
                }
            })
        }
    }

    StackView {
        id: rightMainStackView
        anchors.fill: parent
        clip: true
        initialItem: "rightPage/HomePage.qml"
    }
}
