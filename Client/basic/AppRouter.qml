pragma Singleton
import QtQuick 2.15

QtObject {
    signal sig_open_home_page()
    signal sig_openp_practice_page()
    signal sig_open_competition_page()
    signal sig_open_setting_page()
    signal sig_open_login_popup()
    signal sig_open_wordgame_page(var bookId, var category, var state, var allowEdit)

    property var backHandlers: []

    function clearBackHandlers() {
        backHandlers = []
    }

    function pushBackHandler(handler) {
        var handlers = backHandlers.slice()
        handlers.push(handler)
        backHandlers = handlers
    }

    function back() {
        if (backHandlers.length === 0) {
            return false
        }

        var handlers = backHandlers.slice()
        var handler = handlers.pop()
        backHandlers = handlers
        handler()
        return true
    }

    function openHomePage() {
        sig_open_home_page()
    }

    function openPracticePage() {
        sig_openp_practice_page()
    }

    function openCompetitionPage() {
        sig_open_competition_page()
    }

    function openSettingPage() {
        sig_open_setting_page()
    }

    function openLoginPopup() {
        sig_open_login_popup()
    }

    function openWordGamePage(bookId, category, state, allowEdit) {
        sig_open_wordgame_page(bookId, category, state, allowEdit)
    }
}
