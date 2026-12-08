#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "Data.h"

#include <QMainWindow>

class QListWidget;
class QStackedWidget;
class ClubsPage;
class EventsPage;
class AnnouncementsPage;

// Sidebar on the left, the selected page on the right.
class MainWindow : public QMainWindow {
public:
    MainWindow(DataStore& data, QWidget* parent = nullptr);

private:
    void openPage(int index);

    QListWidget* m_sidebar;
    QStackedWidget* m_pages;
    ClubsPage* m_clubsPage;
    EventsPage* m_eventsPage;
    AnnouncementsPage* m_announcementsPage;
};

#endif
