#ifndef PAGES_H
#define PAGES_H

#include "Data.h"

#include <QWidget>
#include <vector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QTableWidget;

// Each page has refresh(), which MainWindow calls when the page is opened,
// so changes made on another page (like joining a club) show up.

class ClubsPage : public QWidget {
public:
    ClubsPage(DataStore& data, QWidget* parent = nullptr);
    void refresh();

private:
    void showSelectedClub();
    void joinOrLeave();
    int selectedClubId() const;

    DataStore& m_data;
    std::vector<int> m_shown;      // positions in m_data.clubs() of the listed clubs

    QLineEdit* m_search;
    QComboBox* m_category;
    QCheckBox* m_onlyMine;
    QListWidget* m_list;

    QLabel* m_name;
    QLabel* m_details;
    QLabel* m_description;
    QPushButton* m_joinButton;
};

class EventsPage : public QWidget {
public:
    EventsPage(DataStore& data, QWidget* parent = nullptr);
    void refresh();

private:
    void updateButton();
    void rsvp();

    DataStore& m_data;
    std::vector<int> m_shown;      // positions in m_data.events() of the listed events

    QCheckBox* m_onlyMine;
    QTableWidget* m_table;
    QPushButton* m_rsvpButton;
    QLabel* m_message;
};

class AnnouncementsPage : public QWidget {
public:
    AnnouncementsPage(DataStore& data, QWidget* parent = nullptr);
    void refresh();

private:
    void post();

    DataStore& m_data;

    QCheckBox* m_onlyMine;
    QListWidget* m_list;
    QComboBox* m_club;
    QLineEdit* m_title;
    QPlainTextEdit* m_body;
};

#endif
