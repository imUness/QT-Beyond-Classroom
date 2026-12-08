#ifndef DATA_H
#define DATA_H

#include <string>
#include <vector>

// Plain C++ data layer. No Qt in this file or in Data.cpp.

struct Club {
    int id;
    std::string name;
    std::string category;
    int members;
    std::string meetingTime;
    std::string room;
    std::string contact;
    bool joined;
    std::string description;
};

struct Event {
    int id;
    int clubId;
    std::string title;
    std::string date;      // YYYY-MM-DD
    std::string time;
    std::string location;
    int going;
    int capacity;
    bool attending;
};

struct Announcement {
    int clubId;
    std::string date;      // YYYY-MM-DD
    std::string title;
    std::string body;
};

// Loads clubs, events and announcements from text files and saves
// changes back to the same files.
class DataStore {
public:
    bool load(const std::string& folder);

    const std::vector<Club>& clubs() const { return m_clubs; }
    const std::vector<Event>& events() const { return m_events; }
    const std::vector<Announcement>& announcements() const { return m_announcements; }

    const Club* findClub(int clubId) const;
    std::vector<std::string> categories() const;

    // Returns the positions (in clubs()) of the clubs that match.
    std::vector<int> searchClubs(const std::string& text, const std::string& category,
                                 bool onlyJoined) const;

    void setJoined(int clubId, bool joined);
    bool setAttending(int eventId, bool attending);   // false if the event is full
    void addAnnouncement(const Announcement& announcement);

private:
    bool loadClubs();
    bool loadEvents();
    bool loadAnnouncements();
    void saveClubs() const;
    void saveEvents() const;
    void saveAnnouncements() const;

    std::string m_folder;
    std::vector<Club> m_clubs;
    std::vector<Event> m_events;
    std::vector<Announcement> m_announcements;
};

#endif
