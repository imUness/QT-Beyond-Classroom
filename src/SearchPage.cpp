#include "SearchPage.h"
#include "Pages.h"

#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QVBoxLayout>

SearchPage::SearchPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 26, 32, 26);
    layout->setSpacing(0);
    addPageTitle(layout, "Search", "Search clubs, events and announcements at the same time.");

    m_search = new QLineEdit;
    m_search->setObjectName("BigSearch");
    m_search->setPlaceholderText("Try \"C++\", \"transfer\", \"Fiterman\" or \"film\"");
    m_search->setClearButtonEnabled(true);
    layout->addWidget(m_search);
    layout->addSpacing(10);

    m_summary = new QLabel;
    m_summary->setObjectName("Muted");
    layout->addWidget(m_summary);
    layout->addSpacing(10);

    m_results = new QListWidget;
    m_results->setWordWrap(true);
    layout->addWidget(m_results, 1);

    connect(m_search, &QLineEdit::textChanged, this, &SearchPage::refresh);
    connect(m_results, &QListWidget::itemDoubleClicked, this, &SearchPage::resultDoubleClicked);

    refresh();
}

void SearchPage::refresh() {
    m_results->clear();
    QString text = m_search->text().trimmed();

    if (text.isEmpty()) {
        m_summary->setText("Type something to start. Double-click a result to open its club.");
        return;
    }

    std::vector<int> clubs = m_data.searchClubs(text, "", false);
    std::vector<int> events = m_data.searchEvents(text);
    std::vector<int> announcements = m_data.searchAnnouncements(text);

    int total = (int)(clubs.size() + events.size() + announcements.size());
    m_summary->setText(QString::number(total) + " results for \"" + text + "\"");

    if (!clubs.empty()) {
        addHeader("Clubs", (int)clubs.size());
        for (size_t i = 0; i < clubs.size(); i++) {
            const Club& c = m_data.clubs()[clubs[i]];
            addResult(c.name + "\n" + c.category + ", meets " + c.meetingTime, c.id);
        }
    }

    if (!events.empty()) {
        addHeader("Events", (int)events.size());
        for (size_t i = 0; i < events.size(); i++) {
            const Event& e = m_data.events()[events[i]];
            const Club* club = m_data.findClub(e.clubId);
            addResult(e.title + "\n" + niceDate(e.date) + ", " + e.time + ", "
                          + (club ? club->name : ""),
                      e.clubId);
        }
    }

    if (!announcements.empty()) {
        addHeader("Announcements", (int)announcements.size());
        for (size_t i = 0; i < announcements.size(); i++) {
            const Announcement& a = m_data.announcements()[announcements[i]];
            const Club* club = m_data.findClub(a.clubId);
            addResult(a.title + "\n" + (club ? club->name : "") + ", " + niceDate(a.date) + "\n"
                          + a.body,
                      a.clubId);
        }
    }

    if (total == 0) {
        QListWidgetItem* item = new QListWidgetItem("Nothing found. Try a shorter word.");
        item->setFlags(Qt::NoItemFlags);
        m_results->addItem(item);
    }
}

// Grey row with a bold navy title, like "CLUBS (3)". It can't be selected.
void SearchPage::addHeader(const QString& text, int count) {
    QListWidgetItem* item = new QListWidgetItem(text.toUpper() + "  (" + QString::number(count) + ")");
    item->setFlags(Qt::NoItemFlags);
    item->setBackground(QColor("#f2f0ea"));
    item->setForeground(NAVY);
    QFont font = item->font();
    font.setBold(true);
    item->setFont(font);
    m_results->addItem(item);
}

// Normal result row. The club id is stored in the item so we know what to open.
void SearchPage::addResult(const QString& text, int clubId) {
    QListWidgetItem* item = new QListWidgetItem(text);
    item->setData(Qt::UserRole, clubId);
    m_results->addItem(item);
}

void SearchPage::resultDoubleClicked(QListWidgetItem* item) {
    QVariant clubId = item->data(Qt::UserRole);
    if (clubId.isValid()) {
        emit openClub(clubId.toInt());
    }
}
