#ifndef DATA_H
#define DATA_H

#include <QString>
#include <QStringList>
#include <vector>

// All app data. Everything is stored as JSON files in the data/ folder.

struct Club {
    int id;
    QString name;
    QString category;
    int members;
    QString meetingTime;
    QString room;
    QString contact;
    QString description;
};

struct Event {
    int id;
    int clubId;
    QString title;
    QString date;      // YYYY-MM-DD
    QString time;
    QString location;
    int going;
    int capacity;
};

struct Announcement {
    int clubId;
    QString date;      // YYYY-MM-DD
    QString title;
    QString body;
    QString author;    // name of the student who posted it
};

struct User {
    QString username;
    QString name;
    QString major;
    QString passwordHash;          // SHA-256, the real password is never saved
    std::vector<int> joinedClubs;  // club ids
    std::vector<int> events;       // event ids the user RSVP'd to
};

class DataStore {
public:
    // Reads every JSON file. On failure, error says which file and why.
    bool load(const QString& folder, QString& error);

    // ----- accounts -----
    bool signUp(const QString& username, const QString& name, const QString& major,
                const QString& password, QString& error);
    bool logIn(const QString& username, const QString& password, QString& error);
    void logOut();
    const User* currentUser() const;
    void updateProfile(const QString& name, const QString& major);
    bool changePassword(const QString& oldPassword, const QString& newPassword, QString& error);

    // ----- reading -----
    const std::vector<Club>& clubs() const { return m_clubs; }
    const std::vector<Event>& events() const { return m_events; }
    const std::vector<Announcement>& announcements() const { return m_announcements; }

    const Club* findClub(int clubId) const;
    const Event* findEvent(int eventId) const;
    QStringList categories() const;
    bool isJoined(int clubId) const;
    bool isAttending(int eventId) const;

    // Search functions return positions in clubs(), events() or announcements().
    std::vector<int> searchClubs(const QString& text, const QString& category,
                                 bool onlyJoined) const;
    std::vector<int> searchEvents(const QString& text) const;
    std::vector<int> searchAnnouncements(const QString& text) const;

    // ----- changes (saved to disk right away) -----
    void setJoined(int clubId, bool joined);
    bool setAttending(int eventId, bool attending);   // false if the event is full
    void addAnnouncement(const Announcement& announcement);

private:
    User* currentUserForEdit();
    void saveClubs() const;
    void saveEvents() const;
    void saveAnnouncements() const;
    void saveUsers() const;

    QString m_folder;
    std::vector<Club> m_clubs;
    std::vector<Event> m_events;
    std::vector<Announcement> m_announcements;
    std::vector<User> m_users;
    int m_currentUser = -1;   // position in m_users, -1 when nobody is logged in
};

#endif
