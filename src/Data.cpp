#include "Data.h"

#include <cctype>
#include <cstdlib>
#include <fstream>

// ---------- helpers ----------

// Splits "a|b|c" into {"a", "b", "c"}.
static std::vector<std::string> splitLine(const std::string& line, char separator) {
    std::vector<std::string> parts;
    std::string current;
    for (size_t i = 0; i < line.size(); i++) {
        if (line[i] == separator) {
            parts.push_back(current);
            current = "";
        } else {
            current += line[i];
        }
    }
    parts.push_back(current);
    return parts;
}

static std::string toLower(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        result[i] = (char)std::tolower((unsigned char)result[i]);
    }
    return result;
}

// '|' separates fields and each record is one line, so neither can appear in a field.
static std::string cleanField(const std::string& text) {
    std::string result = text;
    for (size_t i = 0; i < result.size(); i++) {
        if (result[i] == '|') {
            result[i] = '/';
        } else if (result[i] == '\n' || result[i] == '\r') {
            result[i] = ' ';
        }
    }
    return result;
}

// Reads the lines of a data file, skipping blank lines and # comments.
static bool readLines(const std::string& path, std::vector<std::string>& lines) {
    std::ifstream file(path);
    if (!file) {
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        // Files edited on Windows end lines with \r\n.
        if (!line.empty() && line[line.size() - 1] == '\r') {
            line.erase(line.size() - 1);
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        lines.push_back(line);
    }
    return true;
}

// ---------- loading ----------

bool DataStore::load(const std::string& folder) {
    m_folder = folder;
    m_clubs.clear();
    m_events.clear();
    m_announcements.clear();
    return loadClubs() && loadEvents() && loadAnnouncements();
}

bool DataStore::loadClubs() {
    std::vector<std::string> lines;
    if (!readLines(m_folder + "/clubs.txt", lines)) {
        return false;
    }
    for (size_t i = 0; i < lines.size(); i++) {
        std::vector<std::string> f = splitLine(lines[i], '|');
        if (f.size() != 9) {
            continue;   // skip broken lines
        }
        Club club;
        club.id = std::atoi(f[0].c_str());
        club.name = f[1];
        club.category = f[2];
        club.members = std::atoi(f[3].c_str());
        club.meetingTime = f[4];
        club.room = f[5];
        club.contact = f[6];
        club.joined = (f[7] == "1");
        club.description = f[8];
        m_clubs.push_back(club);
    }
    return true;
}

bool DataStore::loadEvents() {
    std::vector<std::string> lines;
    if (!readLines(m_folder + "/events.txt", lines)) {
        return false;
    }
    for (size_t i = 0; i < lines.size(); i++) {
        std::vector<std::string> f = splitLine(lines[i], '|');
        if (f.size() != 9) {
            continue;
        }
        Event event;
        event.id = std::atoi(f[0].c_str());
        event.clubId = std::atoi(f[1].c_str());
        event.title = f[2];
        event.date = f[3];
        event.time = f[4];
        event.location = f[5];
        event.going = std::atoi(f[6].c_str());
        event.capacity = std::atoi(f[7].c_str());
        event.attending = (f[8] == "1");
        m_events.push_back(event);
    }
    return true;
}

bool DataStore::loadAnnouncements() {
    std::vector<std::string> lines;
    if (!readLines(m_folder + "/announcements.txt", lines)) {
        return false;
    }
    for (size_t i = 0; i < lines.size(); i++) {
        std::vector<std::string> f = splitLine(lines[i], '|');
        if (f.size() != 4) {
            continue;
        }
        Announcement a;
        a.clubId = std::atoi(f[0].c_str());
        a.date = f[1];
        a.title = f[2];
        a.body = f[3];
        m_announcements.push_back(a);
    }
    return true;
}

// ---------- saving ----------

void DataStore::saveClubs() const {
    std::ofstream file(m_folder + "/clubs.txt");
    file << "# id|name|category|members|meeting time|room|contact|joined|description\n";
    for (size_t i = 0; i < m_clubs.size(); i++) {
        const Club& c = m_clubs[i];
        file << c.id << '|' << c.name << '|' << c.category << '|' << c.members << '|'
             << c.meetingTime << '|' << c.room << '|' << c.contact << '|'
             << (c.joined ? 1 : 0) << '|' << c.description << '\n';
    }
}

void DataStore::saveEvents() const {
    std::ofstream file(m_folder + "/events.txt");
    file << "# id|club id|title|date|time|location|going|capacity|attending\n";
    for (size_t i = 0; i < m_events.size(); i++) {
        const Event& e = m_events[i];
        file << e.id << '|' << e.clubId << '|' << e.title << '|' << e.date << '|'
             << e.time << '|' << e.location << '|' << e.going << '|' << e.capacity << '|'
             << (e.attending ? 1 : 0) << '\n';
    }
}

void DataStore::saveAnnouncements() const {
    std::ofstream file(m_folder + "/announcements.txt");
    file << "# club id|date|title|text\n";
    for (size_t i = 0; i < m_announcements.size(); i++) {
        const Announcement& a = m_announcements[i];
        file << a.clubId << '|' << a.date << '|' << a.title << '|' << a.body << '\n';
    }
}

// ---------- queries ----------

const Club* DataStore::findClub(int clubId) const {
    for (size_t i = 0; i < m_clubs.size(); i++) {
        if (m_clubs[i].id == clubId) {
            return &m_clubs[i];
        }
    }
    return nullptr;
}

std::vector<std::string> DataStore::categories() const {
    std::vector<std::string> result;
    for (size_t i = 0; i < m_clubs.size(); i++) {
        bool alreadyAdded = false;
        for (size_t j = 0; j < result.size(); j++) {
            if (result[j] == m_clubs[i].category) {
                alreadyAdded = true;
            }
        }
        if (!alreadyAdded) {
            result.push_back(m_clubs[i].category);
        }
    }
    return result;
}

std::vector<int> DataStore::searchClubs(const std::string& text, const std::string& category,
                                        bool onlyJoined) const {
    std::string word = toLower(text);
    std::vector<int> result;

    for (size_t i = 0; i < m_clubs.size(); i++) {
        const Club& c = m_clubs[i];

        if (onlyJoined && !c.joined) {
            continue;
        }
        if (!category.empty() && c.category != category) {
            continue;
        }
        if (!word.empty()) {
            std::string searchable = toLower(c.name + " " + c.category + " " + c.description);
            if (searchable.find(word) == std::string::npos) {
                continue;
            }
        }
        result.push_back((int)i);
    }
    return result;
}

// ---------- changes ----------

void DataStore::setJoined(int clubId, bool joined) {
    for (size_t i = 0; i < m_clubs.size(); i++) {
        Club& c = m_clubs[i];
        if (c.id == clubId && c.joined != joined) {
            c.joined = joined;
            c.members += joined ? 1 : -1;
            saveClubs();
            return;
        }
    }
}

bool DataStore::setAttending(int eventId, bool attending) {
    for (size_t i = 0; i < m_events.size(); i++) {
        Event& e = m_events[i];
        if (e.id != eventId || e.attending == attending) {
            continue;
        }
        if (attending && e.going >= e.capacity) {
            return false;
        }
        e.attending = attending;
        e.going += attending ? 1 : -1;
        saveEvents();
        return true;
    }
    return true;
}

void DataStore::addAnnouncement(const Announcement& announcement) {
    Announcement a = announcement;
    a.title = cleanField(a.title);
    a.body = cleanField(a.body);
    m_announcements.push_back(a);
    saveAnnouncements();
}
