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
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>

// ---------- helpers shared by all pages ----------

QString niceDate(const QString& isoDate) {
    QDate date = QDate::fromString(isoDate, Qt::ISODate);
    if (!date.isValid()) {
        return isoDate;
    }
    return date.toString("ddd, MMM d");
}

void addPageTitle(QVBoxLayout* layout, const QString& title, const QString& subtitle) {
    QLabel* titleLabel = new QLabel(title);
    titleLabel->setObjectName("Title");
    layout->addWidget(titleLabel);

    // Short orange bar under the title
    QFrame* bar = new QFrame;
    bar->setObjectName("TitleBar");
    bar->setFixedSize(44, 3);
    layout->addWidget(bar);
    layout->addSpacing(8);

    QLabel* subtitleLabel = new QLabel(subtitle);
    subtitleLabel->setObjectName("Muted");
    layout->addWidget(subtitleLabel);
    layout->addSpacing(16);
}

// Bold section name with a thin line under it, used inside panels.
static void addSectionHeader(QVBoxLayout* layout, const QString& text) {
    QLabel* label = new QLabel(text);
    label->setObjectName("Section");
    layout->addWidget(label);

    QFrame* line = new QFrame;
    line->setObjectName("Divider");
    line->setFixedHeight(1);
    layout->addWidget(line);
    layout->addSpacing(6);
}

// Small round dot, used to mark joined clubs in the list.
static QIcon dotIcon(const QColor& color) {
    QPixmap pixmap(12, 12);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(color);
    painter.drawEllipse(2, 2, 8, 8);
    painter.end();

    // Same picture for normal and selected rows, otherwise Qt tints it when selected.
    QIcon icon;
    icon.addPixmap(pixmap, QIcon::Normal);
    icon.addPixmap(pixmap, QIcon::Selected);
    return icon;
}

// =====================================================================
// Clubs
// =====================================================================

ClubsPage::ClubsPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 26, 32, 26);
    layout->setSpacing(0);
    addPageTitle(layout, "Clubs", "Browse BMCC clubs and join the ones you like.");

    // Search row
    m_search = new QLineEdit;
    m_search->setPlaceholderText("Filter clubs, for example \"robotics\" or \"transfer\"");
    m_search->setClearButtonEnabled(true);

    m_category = new QComboBox;
    m_category->addItem("All categories");
    m_category->addItems(m_data.categories());

    m_onlyMine = new QCheckBox("Only my clubs");

    QHBoxLayout* searchRow = new QHBoxLayout;
    searchRow->setSpacing(10);
    searchRow->addWidget(m_search, 1);
    searchRow->addWidget(m_category);
    searchRow->addSpacing(6);
    searchRow->addWidget(m_onlyMine);
    layout->addLayout(searchRow);
    layout->addSpacing(14);

    // Club list on the left
    m_list = new QListWidget;
    m_list->setWordWrap(true);
    m_list->setIconSize(QSize(12, 12));

    // Details on the right
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(24, 20, 24, 20);
    panelLayout->setSpacing(0);

    m_categoryTag = new QLabel;
    m_categoryTag->setObjectName("Tag");
    m_name = new QLabel;
    m_name->setObjectName("Heading");
    m_name->setWordWrap(true);
    m_description = new QLabel;
    m_description->setWordWrap(true);
    m_details = new QLabel;
    m_details->setTextFormat(Qt::RichText);
    m_joinButton = new QPushButton;

    panelLayout->addWidget(m_categoryTag, 0, Qt::AlignLeft);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_name);
    panelLayout->addSpacing(10);
    panelLayout->addWidget(m_description);
    panelLayout->addSpacing(18);
    addSectionHeader(panelLayout, "Details");
    panelLayout->addWidget(m_details);
    panelLayout->addSpacing(18);
    panelLayout->addWidget(m_joinButton, 0, Qt::AlignLeft);
    panelLayout->addStretch();

    QHBoxLayout* body = new QHBoxLayout;
    body->setSpacing(14);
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

    QString category;
    if (m_category->currentIndex() > 0) {
        category = m_category->currentText();
    }
    m_shown = m_data.searchClubs(m_search->text(), category, m_onlyMine->isChecked());

    m_list->clear();
    int rowToSelect = 0;
    for (size_t i = 0; i < m_shown.size(); i++) {
        const Club& club = m_data.clubs()[m_shown[i]];
        bool joined = m_data.isJoined(club.id);

        QString text = club.name + "\n" + club.category + ", "
                       + QString::number(club.members) + " members";
        if (joined) {
            text += ", joined";
        }
        QListWidgetItem* item = new QListWidgetItem(text);
        // Orange dot for joined clubs, empty space for the rest so names line up.
        item->setIcon(dotIcon(joined ? ORANGE : Qt::transparent));
        m_list->addItem(item);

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

void ClubsPage::selectClub(int clubId) {
    // Clear the filters so the club is in the list, then select it.
    m_search->clear();
    m_category->setCurrentIndex(0);
    m_onlyMine->setChecked(false);
    refresh();
    for (size_t i = 0; i < m_shown.size(); i++) {
        if (m_data.clubs()[m_shown[i]].id == clubId) {
            m_list->setCurrentRow((int)i);
        }
    }
}

void ClubsPage::showSelectedClub() {
    const Club* club = m_data.findClub(selectedClubId());
    if (club == nullptr) {
        m_categoryTag->hide();
        m_name->setText("No club selected");
        m_description->setText(m_shown.empty() ? "No clubs match your search." : "");
        m_details->clear();
        m_joinButton->hide();
        return;
    }

    m_categoryTag->setText(club->category);
    m_categoryTag->show();
    m_name->setText(club->name);
    m_description->setText(club->description);

    // Small two-column table: label, value.
    QString rows[4][2] = {
        {"Meets", club->meetingTime},
        {"Room", club->room},
        {"Members", QString::number(club->members)},
        {"Contact", club->contact},
    };
    QString html = "<table cellspacing='0' cellpadding='4'>";
    for (int i = 0; i < 4; i++) {
        html += "<tr><td style='color:" + MUTED.name() + "; padding-right:16px'>" + rows[i][0]
                + "</td><td>" + rows[i][1].toHtmlEscaped() + "</td></tr>";
    }
    html += "</table>";
    m_details->setText(html);

    // Navy "Join club" button, or a plain "Leave club" button if already joined.
    bool joined = m_data.isJoined(club->id);
    m_joinButton->setText(joined ? "Leave club" : "Join club");
    m_joinButton->setObjectName(joined ? "" : "Primary");
    m_joinButton->style()->unpolish(m_joinButton);   // re-read the stylesheet,
    m_joinButton->style()->polish(m_joinButton);     // because the object name changed
    m_joinButton->show();
}

void ClubsPage::joinOrLeave() {
    int clubId = selectedClubId();
    if (clubId < 0) {
        return;
    }
    m_data.setJoined(clubId, !m_data.isJoined(clubId));
    refresh();
}

// =====================================================================
// Events
// =====================================================================

EventsPage::EventsPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 26, 32, 26);
    layout->setSpacing(0);
    addPageTitle(layout, "Events", "Upcoming club events. Select one to RSVP.");

    m_onlyMine = new QCheckBox("Only events from my clubs");
    layout->addWidget(m_onlyMine);
    layout->addSpacing(12);

    m_table = new QTableWidget(0, 6);
    m_table->setHorizontalHeaderLabels({"Date", "Time", "Event", "Club", "Spots", "You"});
    m_table->verticalHeader()->hide();
    m_table->verticalHeader()->setDefaultSectionSize(38);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->setWordWrap(false);
    m_table->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    m_table->horizontalHeader()->resizeSection(3, 230);
    layout->addWidget(m_table, 1);
    layout->addSpacing(14);

    // Selected event + RSVP button in a panel under the table
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    QHBoxLayout* bottom = new QHBoxLayout(panel);
    bottom->setContentsMargins(20, 14, 20, 14);

    m_message = new QLabel;
    m_message->setWordWrap(true);
    m_rsvpButton = new QPushButton;
    m_rsvpButton->setMinimumWidth(130);

    bottom->addWidget(m_message, 1);
    bottom->addWidget(m_rsvpButton);
    layout->addWidget(panel);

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
        if (m_onlyMine->isChecked() && !m_data.isJoined(events[i].clubId)) {
            continue;
        }
        m_shown.push_back((int)i);
    }

    m_table->setRowCount((int)m_shown.size());
    for (size_t row = 0; row < m_shown.size(); row++) {
        const Event& e = events[m_shown[row]];
        const Club* club = m_data.findClub(e.clubId);
        bool going = m_data.isAttending(e.id);

        QString values[6] = {
            niceDate(e.date),
            e.time,
            e.title,
            club != nullptr ? club->name : "",
            QString::number(e.going) + " / " + QString::number(e.capacity),
            going ? "Going" : "",
        };
        for (int col = 0; col < 6; col++) {
            QTableWidgetItem* item = new QTableWidgetItem(values[col]);
            item->setToolTip(values[col]);
            m_table->setItem((int)row, col, item);
        }

        // Orange "Going", grey spots when the event is full
        if (going) {
            m_table->item((int)row, 5)->setForeground(ORANGE);
            QFont bold = m_table->font();
            bold.setBold(true);
            m_table->item((int)row, 5)->setFont(bold);
        }
        if (e.going >= e.capacity) {
            m_table->item((int)row, 4)->setForeground(MUTED);
            m_table->item((int)row, 4)->setText("Full");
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
    m_message->setText("<b>" + e.title.toHtmlEscaped() + "</b><br>"
                       + niceDate(e.date) + ", " + e.time + " at " + e.location.toHtmlEscaped());

    bool attending = m_data.isAttending(e.id);
    bool full = e.going >= e.capacity;
    if (attending) {
        m_rsvpButton->setText("Cancel RSVP");
        m_rsvpButton->setObjectName("");
        m_rsvpButton->setEnabled(true);
    } else if (full) {
        m_rsvpButton->setText("Event is full");
        m_rsvpButton->setObjectName("Accent");
        m_rsvpButton->setEnabled(false);
    } else {
        m_rsvpButton->setText("RSVP");
        m_rsvpButton->setObjectName("Accent");
        m_rsvpButton->setEnabled(true);
    }
    m_rsvpButton->style()->unpolish(m_rsvpButton);   // re-read the stylesheet,
    m_rsvpButton->style()->polish(m_rsvpButton);     // because the object name changed
    m_rsvpButton->show();
}

void EventsPage::rsvp() {
    int row = m_table->currentRow();
    if (row < 0 || row >= (int)m_shown.size()) {
        return;
    }
    int eventId = m_data.events()[m_shown[row]].id;
    if (!m_data.setAttending(eventId, !m_data.isAttending(eventId))) {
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
    layout->setContentsMargins(32, 26, 32, 26);
    layout->setSpacing(0);
    addPageTitle(layout, "Announcements", "News from clubs, newest first.");

    m_onlyMine = new QCheckBox("Only from my clubs");
    layout->addWidget(m_onlyMine);
    layout->addSpacing(12);

    m_list = new QListWidget;
    m_list->setWordWrap(true);
    m_list->setSelectionMode(QAbstractItemView::NoSelection);
    layout->addWidget(m_list, 1);
    layout->addSpacing(14);

    // Form for posting a new announcement
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    QVBoxLayout* form = new QVBoxLayout(panel);
    form->setContentsMargins(20, 16, 20, 16);
    form->setSpacing(8);

    addSectionHeader(form, "Post an announcement for a club you joined");
    m_club = new QComboBox;
    m_club->setMinimumWidth(220);
    m_title = new QLineEdit;
    m_title->setPlaceholderText("Title");
    m_body = new QPlainTextEdit;
    m_body->setPlaceholderText("What do members need to know?");
    m_body->setFixedHeight(70);
    m_postButton = new QPushButton("Post");
    m_postButton->setObjectName("Primary");

    QHBoxLayout* topRow = new QHBoxLayout;
    topRow->addWidget(m_club);
    topRow->addWidget(m_title, 1);

    form->addLayout(topRow);
    form->addWidget(m_body);
    form->addWidget(m_postButton, 0, Qt::AlignRight);
    layout->addWidget(panel);

    connect(m_onlyMine, &QCheckBox::toggled, this, &AnnouncementsPage::refresh);
    connect(m_postButton, &QPushButton::clicked, this, &AnnouncementsPage::post);

    refresh();
}

void AnnouncementsPage::refresh() {
    m_list->clear();
    std::vector<int> found = m_data.searchAnnouncements("");   // all of them, newest first
    for (size_t i = 0; i < found.size(); i++) {
        const Announcement& a = m_data.announcements()[found[i]];
        if (m_onlyMine->isChecked() && !m_data.isJoined(a.clubId)) {
            continue;
        }
        const Club* club = m_data.findClub(a.clubId);
        QString clubName = club != nullptr ? club->name : "Unknown club";
        QString line2 = clubName + ", " + niceDate(a.date);
        if (!a.author.isEmpty()) {
            line2 += ", posted by " + a.author;
        }
        m_list->addItem(a.title + "\n" + line2 + "\n" + a.body);
    }
    if (m_list->count() == 0) {
        m_list->addItem("No announcements yet.");
    }

    // Only joined clubs can be picked in the form.
    m_club->clear();
    const std::vector<Club>& clubs = m_data.clubs();
    for (size_t i = 0; i < clubs.size(); i++) {
        if (m_data.isJoined(clubs[i].id)) {
            m_club->addItem(clubs[i].name, clubs[i].id);
        }
    }
    bool canPost = m_club->count() > 0;
    if (!canPost) {
        m_club->addItem("Join a club first");
    }
    m_club->setEnabled(canPost);
    m_title->setEnabled(canPost);
    m_body->setEnabled(canPost);
    m_postButton->setEnabled(canPost);
}

void AnnouncementsPage::post() {
    QString title = m_title->text().simplified();
    QString body = m_body->toPlainText().simplified();   // simplified() also removes line breaks
    if (title.isEmpty() || body.isEmpty()) {
        QMessageBox::warning(this, "Missing text", "Please fill in both the title and the text.");
        return;
    }

    Announcement a;
    a.clubId = m_club->currentData().toInt();
    a.date = QDate::currentDate().toString(Qt::ISODate);
    a.title = title;
    a.body = body;
    a.author = m_data.currentUser()->name;
    m_data.addAnnouncement(a);

    m_title->clear();
    m_body->clear();
    refresh();
}
