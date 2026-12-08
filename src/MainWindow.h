#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "Data.h"

#include <QMainWindow>

class QLabel;
class QListWidget;
class QStackedWidget;
class ClubsPage;
class EventsPage;
class AnnouncementsPage;
class SearchPage;
class AccountPage;

// Navy sidebar on the left, the selected page on the right.
class MainWindow : public QMainWindow {
public:
    MainWindow(DataStore& data, QWidget* parent = nullptr);

    // main() checks this after the window closes: log out means show the login again.
    bool loggedOut() const { return m_loggedOut; }

private:
    // Sidebar rows, in order
    enum Page { Clubs, Events, Announcements, Search, Account };

    void openPage(int index);
    void showClub(int clubId);
    void logOut();

    DataStore& m_data;
    bool m_loggedOut = false;

    QListWidget* m_sidebar;
    QStackedWidget* m_pages;
    QLabel* m_userLabel;
    ClubsPage* m_clubsPage;
    EventsPage* m_eventsPage;
    AnnouncementsPage* m_announcementsPage;
    SearchPage* m_searchPage;
    AccountPage* m_accountPage;
};

#endif
