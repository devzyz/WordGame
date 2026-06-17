import QtQuick 2.15
import "../commonUI"
import "../basic"

/*
    左侧的菜单栏
*/

Rectangle {
    id: leftMenuItem

    Item {
        id: leftMenuBottomItem
        anchors.fill: parent

        Column {
            spacing: 10
            anchors.fill: parent

            // home
            Item {
                height: 30
                width: 40

                ShaderImage {
                    id: homeImg
                    anchors.centerIn: parent
                    source: "qrc:/img/leftMenuPage/home.png"
                    effectColor: "white"

                    onClicked: {
                        AppRouter.openHomePage()
                    }
                }
            }

            // practice
            Item {
                height: 30
                width: 40

                ShaderImage {
                    id: practiceImg
                    anchors.centerIn: parent
                    source: "qrc:/img/leftMenuPage/practice.png"
                    effectColor: "white"

                    onClicked: {
                        AppRouter.openPracticePage()
                    }
                }
            }

            // competition
            Item {
                height: 30
                width: 40

                ShaderImage {
                    id: competitionImg
                    anchors.centerIn: parent
                    source: "qrc:/img/leftMenuPage/competition.png"
                    effectColor: "white"

                    onClicked: {
                        AppRouter.openCompetitionPage()
                    }
                }
            }

            // setting
            Item {
                height: 30
                width: 40

                ShaderImage {
                    id: settingImg
                    anchors.centerIn: parent
                    source: "qrc:/img/leftMenuPage/setting.png"
                    effectColor: "white"

                    onClicked: {
                        AppRouter.openSettingPage()
                    }
                }
            }

            // help
            Item {
                height: 30
                width: 40

                ShaderImage {
                    id: helpImg
                    anchors.centerIn: parent
                    source: "qrc:/img/leftMenuPage/help.png"
                    effectColor: "white"

                    onClicked: {
                        console.log("待实现？？？")
                    }
                }
            }
        }
    }
}
