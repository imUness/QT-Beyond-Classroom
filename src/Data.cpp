#include "Data.h"

#include <QCryptographicHash>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

// ---------- JSON helpers ----------

// Reads a file that contains a JSON array, like [ {...}, {...} ].
static bool readJsonArray(const QString& path, QJsonArray& array, QString& error) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = "Could not open " + path;
        return false;
    }
    QJsonParseError parseError;
    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        error = path + "\nJSON error at character " + QString::number(parseError.offset)
                + ": " + parseError.errorString();
        return false;
    }
    if (!document.isArray()) {
        error = path + "\nThe file must contain a JSON array [ ... ].";
        return false;
    }
    array = document.array();
    return true;
}

static void writeJsonArray(const QString& path, const QJsonArray& array) {
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
    }
}

static QJsonArray intsToJson(const std::vector<int>& numbers) {
    QJsonArray array;
    for (size_t i = 0; i < numbers.size(); i++) {
        array.append(numbers[i]);
    }
    return array;
}

static std::vector<int> intsFromJson(const QJsonArray& array) {
    std::vector<int> numbers;
    for (int i = 0; i < array.size(); i++) {
        numbers.push_back(array[i].toInt());
    }
    return numbers;
}

static bool containsInt(const std::vector<int>& numbers, int value) {
    for (size_t i = 0; i < numbers.size(); i++) {
        if (numbers[i] == value) {
            return true;
        }
    }
    return false;
}

static void removeInt(std::vector<int>& numbers, int value) {
    for (size_t i = 0; i < numbers.size(); i++) {
        if (numbers[i] == value) {
            numbers.erase(numbers.begin() + i);
            return;
        }
    }
}

// Passwords are stored as a SHA-256 hash of "username:password".
// Adding the username means two people with the same password get different hashes.
static QString hashPassword(const QString& username, const QString& password) {
    QByteArray text = (username.toLower() + ":" + password).toUtf8();
    return QCryptographicHash::hash(text, QCryptographicHash::Sha256).toHex();
}

// ---------- loading ----------

bool DataStore::load(const QString& folder, QString& error) {
    m_folder = folder;
    m_clubs.clear();
    m_events.clear();
    m_announcements.clear();
    m_users.clear();
    m_currentUser = -1;

    QJsonArray array;

    if (!readJsonArray(folder + "/clubs.json", array, error)) {
        return false;
    }
    for (int i = 0; i < array.size(); i++) {
        QJsonObject o = array[i].toObject();
        Club c;
        c.id = o["id"].toInt();
        c.name = o["name"].toString();
        c.category = o["category"].toString();
        c.members = o["members"].toInt();
        c.meetingTime = o["meetingTime"].toString();
        c.room = o["room"].toString();
        c.contact = o["contact"].toString();
        c.description = o["description"].toString();
        m_clubs.push_back(c);
    }

    if (!readJsonArray(folder + "/events.json", array, error)) {
        return false;
    }
    for (int i = 0; i < array.size(); i++) {
        QJsonObject o = array[i].toObject();
        Event e;
        e.id = o["id"].toInt();
        e.clubId = o["clubId"].toInt();
        e.title = o["title"].toString();
        e.date = o["date"].toString();
        e.time = o["time"].toString();
        e.location = o["location"].toString();
        e.going = o["going"].toInt();
        e.capacity = o["capacity"].toInt();
        m_events.push_back(e);
    }

    if (!readJsonArray(folder + "/announcements.json", array, error)) {
        return false;
    }
    for (int i = 0; i < array.size(); i++) {
        QJsonObject o = array[i].toObject();
        Announcement a;
        a.clubId = o["clubId"].toInt();
        a.date = o["date"].toString();
        a.title = o["title"].toString();
        a.body = o["body"].toString();
        a.author = o["author"].toString();
        m_announcements.push_back(a);
    }

    // users.json is created the first time someone signs up.
    if (QFile::exists(folder + "/users.json")) {
        if (!readJsonArray(folder + "/users.json", array, error)) {
            return false;
        }
        for (int i = 0; i < array.size(); i++) {
            QJsonObject o = array[i].toObject();
            User u;
            u.username = o["username"].toString();
            u.name = o["name"].toString();
            u.major = o["major"].toString();
            u.passwordHash = o["passwordHash"].toString();
            u.joinedClubs = intsFromJson(o["joinedClubs"].toArray());
            u.events = intsFromJson(o["events"].toArray());
            m_users.push_back(u);
        }
    }
    return true;
}

// ---------- saving ----------

void DataStore::saveClubs() const {
    QJsonArray array;
    for (size_t i = 0; i < m_clubs.size(); i++) {
        const Club& c = m_clubs[i];
        QJsonObject o;
        o["id"] = c.id;
        o["name"] = c.name;
        o["category"] = c.category;
        o["members"] = c.members;
        o["meetingTime"] = c.meetingTime;
        o["room"] = c.room;
        o["contact"] = c.contact;
        o["description"] = c.description;
        array.append(o);
    }
    writeJsonArray(m_folder + "/clubs.json", array);
}

void DataStore::saveEvents() const {
    QJsonArray array;
    for (size_t i = 0; i < m_events.size(); i++) {
        const Event& e = m_events[i];
        QJsonObject o;
        o["id"] = e.id;
        o["clubId"] = e.clubId;
        o["title"] = e.title;
        o["date"] = e.date;
        o["time"] = e.time;
        o["location"] = e.location;
        o["going"] = e.going;
        o["capacity"] = e.capacity;
        array.append(o);
    }
    writeJsonArray(m_folder + "/events.json", array);
}

void DataStore::saveAnnouncements() const {
    QJsonArray array;
    for (size_t i = 0; i < m_announcements.size(); i++) {
        const Announcement& a = m_announcements[i];
        QJsonObject o;
        o["clubId"] = a.clubId;
        o["date"] = a.date;
        o["title"] = a.title;
        o["body"] = a.body;
        o["author"] = a.author;
        array.append(o);
    }
    writeJsonArray(m_folder + "/announcements.json", array);
}

void DataStore::saveUsers() const {
    QJsonArray array;
    for (size_t i = 0; i < m_users.size(); i++) {
        const User& u = m_users[i];
        QJsonObject o;
        o["username"] = u.username;
        o["name"] = u.name;
        o["major"] = u.major;
        o["passwordHash"] = u.passwordHash;
        o["joinedClubs"] = intsToJson(u.joinedClubs);
        o["events"] = intsToJson(u.events);
        array.append(o);
    }
    writeJsonArray(m_folder + "/users.json", array);
}

// ---------- accounts ----------

bool DataStore::signUp(const QString& username, const QString& name, const QString& major,
                       const QString& password, QString& error) {
    QString user = username.trimmed();

    if (user.length() < 3) {
        error = "Username must be at least 3 characters.";
        return false;
    }
    for (int i = 0; i < user.length(); i++) {
        if (!user[i].isLetterOrNumber() && user[i] != '_') {
            error = "Username can only use letters, numbers and _.";
            return false;
        }
    }
    if (name.trimmed().isEmpty()) {
        error = "Please enter your name.";
        return false;
    }
    if (password.length() < 6) {
        error = "Password must be at least 6 characters.";
        return false;
    }
    for (size_t i = 0; i < m_users.size(); i++) {
        if (m_users[i].username.compare(user, Qt::CaseInsensitive) == 0) {
            error = "That username is already taken.";
            return false;
        }
    }

    User u;
    u.username = user;
    u.name = name.trimmed();
    u.major = major.trimmed();
    u.passwordHash = hashPassword(user, password);
    m_users.push_back(u);
    m_currentUser = (int)m_users.size() - 1;
    saveUsers();
    return true;
}

bool DataStore::logIn(const QString& username, const QString& password, QString& error) {
    for (size_t i = 0; i < m_users.size(); i++) {
        if (m_users[i].username.compare(username.trimmed(), Qt::CaseInsensitive) == 0) {
            if (m_users[i].passwordHash == hashPassword(m_users[i].username, password)) {
                m_currentUser = (int)i;
                return true;
            }
            break;
        }
    }
    // Same message for both cases, so nobody can guess which usernames exist.
    error = "Wrong username or password.";
    return false;
}

void DataStore::logOut() {
    m_currentUser = -1;
}

const User* DataStore::currentUser() const {
    if (m_currentUser < 0) {
        return nullptr;
    }
    return &m_users[m_currentUser];
}

User* DataStore::currentUserForEdit() {
    if (m_currentUser < 0) {
        return nullptr;
    }
    return &m_users[m_currentUser];
}

void DataStore::updateProfile(const QString& name, const QString& major) {
    User* u = currentUserForEdit();
    if (u == nullptr || name.trimmed().isEmpty()) {
        return;
    }
    u->name = name.trimmed();
    u->major = major.trimmed();
    saveUsers();
}

bool DataStore::changePassword(const QString& oldPassword, const QString& newPassword,
                               QString& error) {
    User* u = currentUserForEdit();
    if (u == nullptr) {
        return false;
    }
    if (u->passwordHash != hashPassword(u->username, oldPassword)) {
        error = "Your current password is not correct.";
        return false;
    }
    if (newPassword.length() < 6) {
        error = "New password must be at least 6 characters.";
        return false;
    }
    u->passwordHash = hashPassword(u->username, newPassword);
    saveUsers();
    return true;
}

// ---------- reading ----------

const Club* DataStore::findClub(int clubId) const {
    for (size_t i = 0; i < m_clubs.size(); i++) {
        if (m_clubs[i].id == clubId) {
            return &m_clubs[i];
        }
    }
    return nullptr;
}

const Event* DataStore::findEvent(int eventId) const {
    for (size_t i = 0; i < m_events.size(); i++) {
        if (m_events[i].id == eventId) {
            return &m_events[i];
        }
    }
    return nullptr;
}

QStringList DataStore::categories() const {
    QStringList result;
    for (size_t i = 0; i < m_clubs.size(); i++) {
        if (!result.contains(m_clubs[i].category)) {
            result.append(m_clubs[i].category);
        }
    }
    return result;
}

bool DataStore::isJoined(int clubId) const {
    const User* u = currentUser();
    return u != nullptr && containsInt(u->joinedClubs, clubId);
}

bool DataStore::isAttending(int eventId) const {
    const User* u = currentUser();
    return u != nullptr && containsInt(u->events, eventId);
}

std::vector<int> DataStore::searchClubs(const QString& text, const QString& category,
                                        bool onlyJoined) const {
    std::vector<int> result;
    for (size_t i = 0; i < m_clubs.size(); i++) {
        const Club& c = m_clubs[i];
        if (onlyJoined && !isJoined(c.id)) {
            continue;
        }
        if (!category.isEmpty() && c.category != category) {
            continue;
        }
        QString searchable = c.name + " " + c.category + " " + c.description;
        if (!searchable.contains(text.trimmed(), Qt::CaseInsensitive)) {
            continue;
        }
        result.push_back((int)i);
    }
    return result;
}

std::vector<int> DataStore::searchEvents(const QString& text) const {
    std::vector<int> result;
    for (size_t i = 0; i < m_events.size(); i++) {
        const Event& e = m_events[i];
        const Club* club = findClub(e.clubId);
        QString searchable = e.title + " " + e.location + " " + (club ? club->name : "");
        if (searchable.contains(text.trimmed(), Qt::CaseInsensitive)) {
            result.push_back((int)i);
        }
    }
    return result;
}

std::vector<int> DataStore::searchAnnouncements(const QString& text) const {
    std::vector<int> result;
    // Newest first: new posts are added at the end, so go backwards.
    for (int i = (int)m_announcements.size() - 1; i >= 0; i--) {
        const Announcement& a = m_announcements[i];
        QString searchable = a.title + " " + a.body;
        if (searchable.contains(text.trimmed(), Qt::CaseInsensitive)) {
            result.push_back(i);
        }
    }
    return result;
}

// ---------- changes ----------

void DataStore::setJoined(int clubId, bool joined) {
    User* u = currentUserForEdit();
    if (u == nullptr || isJoined(clubId) == joined) {
        return;
    }
    for (size_t i = 0; i < m_clubs.size(); i++) {
        if (m_clubs[i].id == clubId) {
            if (joined) {
                u->joinedClubs.push_back(clubId);
                m_clubs[i].members++;
            } else {
                removeInt(u->joinedClubs, clubId);
                m_clubs[i].members--;
            }
            saveClubs();
            saveUsers();
            return;
        }
    }
}

bool DataStore::setAttending(int eventId, bool attending) {
    User* u = currentUserForEdit();
    if (u == nullptr || isAttending(eventId) == attending) {
        return true;
    }
    for (size_t i = 0; i < m_events.size(); i++) {
        Event& e = m_events[i];
        if (e.id != eventId) {
            continue;
        }
        if (attending) {
            if (e.going >= e.capacity) {
                return false;
            }
            u->events.push_back(eventId);
            e.going++;
        } else {
            removeInt(u->events, eventId);
            e.going--;
        }
        saveEvents();
        saveUsers();
        return true;
    }
    return true;
}

void DataStore::addAnnouncement(const Announcement& announcement) {
    m_announcements.push_back(announcement);
    saveAnnouncements();
}
