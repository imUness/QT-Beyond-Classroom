#include "Pages.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDate>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

// ---------- small helpers used by all pages ----------

static QString toQt(const std::string& text) {
    return QString::fromStdString(text);
}

// "2026-12-09" -> "Wed, Dec 9"
static QString niceDate(const std::string& isoDate) {
    QDate date = QDate::fromString(toQt(isoDate), Qt::ISODate);
    if (!date.isValid()) {
        return toQt(isoDate);
    }
    return date.toString("ddd, MMM d");
}

static void addPageTitle(QVBoxLayout* layout, const QString& title, const QString& subtitle) {
    QLabel* titleLabel = new QLabel(title);
    titleLabel->setObjectName("Title");
    layout->addWidget(titleLabel);

    QLabel* subtitleLabel = new QLabel(subtitle);
    subtitleLabel->setObjectName("Muted");
    layout->addWidget(subtitleLabel);
    layout->addSpacing(14);
}

// =====================================================================
// Clubs
// =====================================================================

ClubsPage::ClubsPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    addPageTitle(layout, "Clubs", "Search BMCC clubs and join the ones you like.");

    // Search row
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Search clubs, for example \"robotics\" or \"transfer\"");
    m_search->setClearButtonEnabled(true);

    m_category = new QComboBox;
    m_category->addItem("All categories");
    std::vector<std::string> categories = m_data.categories();
    for (size_t i = 0; i < categories.size(); i++) {
        m_category->addItem(toQt(categories[i]));
    }

    m_onlyMine = new QCheckBox("Only my clubs");

    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_category);
    searchRow->addSpacing(8);
    searchRow->addWidget(m_onlyMine);
    layout->addLayout(searchRow);
    layout->addSpacing(10);

    // Club list on the left
    m_list = new QListWidget;
    m_list->setWordWrap(true);

    // Details on the right
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(22, 18, 22, 18);

    m_name = new QLabel;
    m_name->setObjectName("Heading");
    m_name->setWordWrap(true);
    m_details = new QLabel;
    m_details->setTextFormat(Qt::RichText);
    m_description = new QLabel;
    m_description->setWordWrap(true);
    m_joinButton = new QPushButton;
    m_joinButton->setObjectName("Primary");

    panelLayout->addWidget(m_name);
    panelLayout->addSpacing(8);
    panelLayout->addWidget(m_description);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_details);
    panelLayout->addSpacing(14);
    panelLayout->addWidget(m_joinButton, 0, Qt::AlignLeft);
    panelLayout->addStretch();

    QHBoxLayout* body = new QHBoxLayout;
    body->addWidget(m_list, 3);
    body->addWidget(panel, 2);
    layout->addLayout(body, 1);

    // Any change to the search options rebuilds the list.
    connect(m_search, &QLineEdit::textChanged, this, &ClubsPage::refresh);
    connect(m_category, &QComboBox::currentIndexChanged, this, &ClubsPage::refresh);
    connect(m_onlyMine, &QCheckBox::toggled, this, &ClubsPage::refresh);
    connect(m_list, &QListWidget::currentRowChanged, this, &ClubsPage::showSelectedClub);
    connect(m_joinButton, &QPushButton::clicked, this, &ClubsPage::joinOrLeave);

    refresh();
}

int ClubsPage::selectedClubId() const {
    int row = m_list->currentRow();
    if (row < 0 || row >= (int)m_shown.size()) {
        return -1;
    }
    return m_data.clubs()[m_shown[row]].id;
}

void ClubsPage::refresh() {
    int keepSelected = selectedClubId();

    std::string category;
    if (m_category->currentIndex() > 0) {
        category = m_category->currentText().toStdString();
    }
    m_shown = m_data.searchClubs(m_search->text().trimmed().toStdString(), category,
                                 m_onlyMine->isChecked());

    m_list->clear();
    int rowToSelect = 0;
    for (size_t i = 0; i < m_shown.size(); i++) {
        const Club& club = m_data.clubs()[m_shown[i]];
        QString text = toQt(club.name) + "\n" + toQt(club.category) + ", "
                       + QString::number(club.members) + " members";
        if (club.joined) {
            text += ", joined";
        }
        m_list->addItem(text);
        if (club.id == keepSelected) {
            rowToSelect = (int)i;
        }
    }

    if (m_shown.empty()) {
        showSelectedClub();
    } else {
        m_list->setCurrentRow(rowToSelect);
    }
}

void ClubsPage::showSelectedClub() {
    const Club* club = m_data.findClub(selectedClubId());
    if (club == nullptr) {
        m_name->setText("No club selected");
        m_description->setText(m_shown.empty() ? "No clubs match your search." : "");
        m_details->clear();
        m_joinButton->hide();
        return;
    }

    m_name->setText(toQt(club->name));
    m_description->setText(toQt(club->description));

    // Small two-column table: label, value.
    QString rows[4][2] = {
        {"Meets", toQt(club->meetingTime)},
        {"Room", toQt(club->room)},
        {"Members", QString::number(club->members)},
        {"Contact", toQt(club->contact)},
    };
    QString html = "<table cellspacing='0' cellpadding='3'>";
    for (int i = 0; i < 4; i++) {
        html += "<tr><td style='color:#6e6b64; padding-right:14px'>" + rows[i][0] + "</td><td>"
                + rows[i][1].toHtmlEscaped() + "</td></tr>";
    }
    html += "</table>";
    m_details->setText(html);

    m_joinButton->setText(club->joined ? "Leave club" : "Join club");
    m_joinButton->show();
}

void ClubsPage::joinOrLeave() {
    const Club* club = m_data.findClub(selectedClubId());
    if (club == nullptr) {
        return;
    }
    m_data.setJoined(club->id, !club->joined);
    refresh();
}

// =====================================================================
// Events
// =====================================================================

EventsPage::EventsPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    addPageTitle(layout, "Events", "Upcoming club events. Select one to RSVP.");

    m_onlyMine = new QCheckBox("Only events from my clubs");
    layout->addWidget(m_onlyMine);
    layout->addSpacing(8);

    m_table = new QTableWidget(0, 6);
    m_table->setHorizontalHeaderLabels({"Date", "Time", "Event", "Club", "Spots", "You"});
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(34);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    m_table->horizontalHeader()->resizeSection(3, 230);
    layout->addWidget(m_table, 1);
    layout->addSpacing(10);

    // Selected event + RSVP button under the table
    m_message = new QLabel;
    m_message->setWordWrap(true);
    m_rsvpButton = new QPushButton;
    m_rsvpButton->setObjectName("Primary");
    m_rsvpButton->setMinimumWidth(120);

    QHBoxLayout* bottom = new QHBoxLayout;
    bottom->addWidget(m_message, 1);
    bottom->addWidget(m_rsvpButton);
    layout->addLayout(bottom);

    connect(m_onlyMine, &QCheckBox::toggled, this, &EventsPage::refresh);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, &EventsPage::updateButton);
    connect(m_rsvpButton, &QPushButton::clicked, this, &EventsPage::rsvp);

    refresh();
}

void EventsPage::refresh() {
    int keepRow = m_table->currentRow();

    m_shown.clear();
    const std::vector<Event>& events = m_data.events();
    for (size_t i = 0; i < events.size(); i++) {
        const Club* club = m_data.findClub(events[i].clubId);
        if (m_onlyMine->isChecked() && (club == nullptr || !club->joined)) {
            continue;
        }
        m_shown.push_back((int)i);
    }

    m_table->setRowCount((int)m_shown.size());
    for (size_t row = 0; row < m_shown.size(); row++) {
        const Event& e = events[m_shown[row]];
        const Club* club = m_data.findClub(e.clubId);

        QString values[6] = {
            niceDate(e.date),
            toQt(e.time),
            toQt(e.title),
            club != nullptr ? toQt(club->name) : "",
            QString::number(e.going) + " / " + QString::number(e.capacity),
            e.attending ? "Going" : "",
        };
        for (int col = 0; col < 6; col++) {
            QTableWidgetItem* item = new QTableWidgetItem(values[col]);
            item->setToolTip(values[col]);
            m_table->setItem((int)row, col, item);
        }
    }

    if (keepRow >= 0 && keepRow < m_table->rowCount()) {
        m_table->selectRow(keepRow);
    } else if (m_table->rowCount() > 0) {
        m_table->selectRow(0);
    }
    updateButton();
}

void EventsPage::updateButton() {
    int row = m_table->currentRow();
    if (row < 0 || row >= (int)m_shown.size()) {
        m_message->setText(m_shown.empty() ? "No events to show." : "");
        m_rsvpButton->hide();
        return;
    }

    const Event& e = m_data.events()[m_shown[row]];
    m_message->setText("<b>" + toQt(e.title).toHtmlEscaped() + "</b><br>"
                       + niceDate(e.date) + ", " + toQt(e.time) + " at "
                       + toQt(e.location).toHtmlEscaped());

    bool full = e.going >= e.capacity;
    if (e.attending) {
        m_rsvpButton->setText("Cancel RSVP");
        m_rsvpButton->setEnabled(true);
    } else if (full) {
        m_rsvpButton->setText("Event is full");
        m_rsvpButton->setEnabled(false);
    } else {
        m_rsvpButton->setText("RSVP");
        m_rsvpButton->setEnabled(true);
    }
    m_rsvpButton->show();
}

void EventsPage::rsvp() {
    int row = m_table->currentRow();
    if (row < 0 || row >= (int)m_shown.size()) {
        return;
    }
    const Event& e = m_data.events()[m_shown[row]];
    if (!m_data.setAttending(e.id, !e.attending)) {
        QMessageBox::information(this, "Event full", "Sorry, this event is already full.");
    }
    refresh();
}

// =====================================================================
// Announcements
// =====================================================================

AnnouncementsPage::AnnouncementsPage(DataStore& data, QWidget* parent)
    : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(28, 24, 28, 24);
    addPageTitle(layout, "Announcements", "News from clubs, newest first.");

    m_onlyMine = new QCheckBox("Only from my clubs");
    layout->addWidget(m_onlyMine);
    layout->addSpacing(8);

    m_list = new QListWidget;
    m_list->setWordWrap(true);
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(m_list, 1);
    layout->addSpacing(12);

    // Form for posting a new announcement
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    QVBoxLayout* form = new QVBoxLayout(panel);
    form->setContentsMargins(18, 14, 18, 14);

    QLabel* formTitle = new QLabel("Post an announcement for a club you joined");
    formTitle->setObjectName("Section");
    m_club = new QComboBox;
    m_title = new QLineEdit;
    m_title->setPlaceholderText("Title");
    m_body = new QPlainTextEdit;
    m_body->setPlaceholderText("What do members need to know?");
    m_body->setFixedHeight(64);
    QPushButton* postButton = new QPushButton("Post");
    postButton->setObjectName("Primary");

    QHBoxLayout* topRow = new QHBoxLayout;
    topRow->addWidget(m_club);
    topRow->addWidget(m_title, 1);

    form->addWidget(formTitle);
    form->addLayout(topRow);
    form->addWidget(m_body);
    form->addWidget(postButton, 0, Qt::AlignRight);
    layout->addWidget(panel);

    connect(m_onlyMine, &QCheckBox::toggled, this, &AnnouncementsPage::refresh);
    connect(postButton, &QPushButton::clicked, this, &AnnouncementsPage::post);

    refresh();
}

void AnnouncementsPage::refresh() {
    // List, newest first. New posts are added at the end of the file,
    // so going backwards gives newest first.
    m_list->clear();
    const std::vector<Announcement>& all = m_data.announcements();
    for (int i = (int)all.size() - 1; i >= 0; i--) {
        const Announcement& a = all[i];
        const Club* club = m_data.findClub(a.clubId);
        if (m_onlyMine->isChecked() && (club == nullptr || !club->joined)) {
            continue;
        }
        QString clubName = club != nullptr ? toQt(club->name) : "Unknown club";
        m_list->addItem(toQt(a.title) + "\n" + clubName + ", " + niceDate(a.date) + "\n"
                        + toQt(a.body));
    }
    if (m_list->count() == 0) {
        m_list->addItem("No announcements yet.");
    }

    // Only joined clubs can be picked in the form.
    m_club->clear();
    const std::vector<Club>& clubs = m_data.clubs();
    for (size_t i = 0; i < clubs.size(); i++) {
        if (clubs[i].joined) {
            m_club->addItem(toQt(clubs[i].name), clubs[i].id);
        }
    }
    bool canPost = m_club->count() > 0;
    if (!canPost) {
        m_club->addItem("Join a club first");
    }
    m_club->setEnabled(canPost);
}

void AnnouncementsPage::post() {
    if (!m_club->isEnabled()) {
        QMessageBox::information(this, "Join a club",
                                 "You can only post for clubs you have joined.");
        return;
    }
    QString title = m_title->text().trimmed();
    QString body = m_body->toPlainText().trimmed();
    if (title.isEmpty() || body.isEmpty()) {
        QMessageBox::warning(this, "Missing text", "Please fill in both the title and the text.");
        return;
    }

    Announcement a;
    a.clubId = m_club->currentData().toInt();
    a.date = QDate::currentDate().toString(Qt::ISODate).toStdString();
    a.title = title.toStdString();
    a.body = body.toStdString();
    m_data.addAnnouncement(a);

    m_title->clear();
    m_body->clear();
    refresh();
}
