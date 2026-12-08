#include "Account.h"
#include "Pages.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

// ---------- helpers ----------

// Label above a text box, used in every form on this file.
static QLineEdit* addField(QVBoxLayout* layout, const QString& label, bool isPassword = false) {
    QLabel* text = new QLabel(label);
    text->setObjectName("FieldLabel");
    QLineEdit* field = new QLineEdit;
    if (isPassword) {
        field->setEchoMode(QLineEdit::Password);
    }
    layout->addWidget(text);
    layout->addWidget(field);
    layout->addSpacing(8);
    return field;
}

static QLabel* makeMessageLabel() {
    QLabel* label = new QLabel;
    label->setWordWrap(true);
    return label;
}

// Shows a message in green (ok) or red (problem).
static void showMessage(QLabel* label, const QString& text, bool ok) {
    label->setText(text);
    label->setStyleSheet(ok ? "color: #2e7d4f;" : "color: #b3261e;");
}

static QFrame* makePanel(QVBoxLayout*& inside, const QString& title) {
    QFrame* panel = new QFrame;
    panel->setObjectName("Panel");
    inside = new QVBoxLayout(panel);
    inside->setContentsMargins(20, 16, 20, 16);
    inside->setSpacing(4);

    QLabel* label = new QLabel(title);
    label->setObjectName("Section");
    QFrame* line = new QFrame;
    line->setObjectName("Divider");
    line->setFixedHeight(1);
    inside->addWidget(label);
    inside->addWidget(line);
    inside->addSpacing(8);
    return panel;
}

// =====================================================================
// Login / sign up window
// =====================================================================

LoginDialog::LoginDialog(DataStore& data, QWidget* parent) : QDialog(parent), m_data(data) {
    setWindowTitle("Beyond the Classroom");
    setFixedSize(720, 470);

    // Navy panel on the left
    QFrame* brand = new QFrame;
    brand->setObjectName("Brand");
    brand->setFixedWidth(260);
    QVBoxLayout* brandLayout = new QVBoxLayout(brand);
    brandLayout->setContentsMargins(30, 40, 30, 30);

    QLabel* appName = new QLabel("Beyond the\nClassroom");
    appName->setObjectName("BrandTitle");
    QFrame* bar = new QFrame;
    bar->setObjectName("TitleBar");
    bar->setFixedSize(44, 3);
    QLabel* tagline = new QLabel("Find clubs, RSVP to events and keep up with campus news at BMCC.");
    tagline->setObjectName("BrandText");
    tagline->setWordWrap(true);
    QLabel* school = new QLabel("Borough of Manhattan\nCommunity College, CUNY");
    school->setObjectName("BrandSmall");

    brandLayout->addWidget(appName);
    brandLayout->addSpacing(10);
    brandLayout->addWidget(bar);
    brandLayout->addSpacing(18);
    brandLayout->addWidget(tagline);
    brandLayout->addStretch();
    brandLayout->addWidget(school);

    // Log in tab
    QWidget* loginTab = new QWidget;
    QVBoxLayout* login = new QVBoxLayout(loginTab);
    login->setContentsMargins(4, 18, 4, 4);
    login->setSpacing(4);
    m_loginUser = addField(login, "Username");
    m_loginPassword = addField(login, "Password", true);
    m_loginError = makeMessageLabel();
    QPushButton* loginButton = new QPushButton("Log in");
    loginButton->setObjectName("Primary");
    login->addWidget(m_loginError);
    login->addSpacing(6);
    login->addWidget(loginButton);
    login->addStretch();

    // Sign up tab
    QWidget* signTab = new QWidget;
    QVBoxLayout* sign = new QVBoxLayout(signTab);
    sign->setContentsMargins(4, 12, 4, 4);
    sign->setSpacing(2);
    m_signName = addField(sign, "Full name");
    m_signMajor = addField(sign, "Major (optional)");
    m_signUser = addField(sign, "Username");

    // The two password boxes side by side to save space
    QHBoxLayout* passwords = new QHBoxLayout;
    QVBoxLayout* left = new QVBoxLayout;
    QVBoxLayout* right = new QVBoxLayout;
    m_signPassword = addField(left, "Password (6+ characters)", true);
    m_signPassword2 = addField(right, "Repeat password", true);
    passwords->addLayout(left);
    passwords->addLayout(right);
    sign->addLayout(passwords);

    m_signError = makeMessageLabel();
    QPushButton* signButton = new QPushButton("Create account");
    signButton->setObjectName("Primary");
    sign->addWidget(m_signError);
    sign->addWidget(signButton);
    sign->addStretch();

    QTabWidget* tabs = new QTabWidget;
    tabs->addTab(loginTab, "Log in");
    tabs->addTab(signTab, "Sign up");

    QVBoxLayout* formSide = new QVBoxLayout;
    formSide->setContentsMargins(34, 30, 34, 26);
    formSide->addWidget(tabs);

    QHBoxLayout* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(brand);
    layout->addLayout(formSide, 1);

    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::logIn);
    connect(m_loginPassword, &QLineEdit::returnPressed, this, &LoginDialog::logIn);
    connect(signButton, &QPushButton::clicked, this, &LoginDialog::signUp);
    connect(m_signPassword2, &QLineEdit::returnPressed, this, &LoginDialog::signUp);
}

void LoginDialog::logIn() {
    QString error;
    if (m_data.logIn(m_loginUser->text(), m_loginPassword->text(), error)) {
        accept();   // closes the dialog, main() then opens the main window
    } else {
        showMessage(m_loginError, error, false);
        m_loginPassword->clear();
    }
}

void LoginDialog::signUp() {
    if (m_signPassword->text() != m_signPassword2->text()) {
        showMessage(m_signError, "The two passwords are not the same.", false);
        return;
    }
    QString error;
    if (m_data.signUp(m_signUser->text(), m_signName->text(), m_signMajor->text(),
                      m_signPassword->text(), error)) {
        accept();   // signUp() also logs the new user in
    } else {
        showMessage(m_signError, error, false);
    }
}

// =====================================================================
// Account page
// =====================================================================

AccountPage::AccountPage(DataStore& data, QWidget* parent) : QWidget(parent), m_data(data) {
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(32, 26, 32, 26);
    layout->setSpacing(0);

    // Title on the left, Log out button on the right
    QHBoxLayout* top = new QHBoxLayout;
    QVBoxLayout* titleBox = new QVBoxLayout;
    titleBox->setSpacing(0);
    addPageTitle(titleBox, "Account", "Your profile, your clubs and your events.");
    QPushButton* logOutButton = new QPushButton("Log out");
    top->addLayout(titleBox, 1);
    top->addWidget(logOutButton, 0, Qt::AlignTop);
    layout->addLayout(top);

    // ----- left column: profile + password -----
    QVBoxLayout* profile;
    QFrame* profilePanel = makePanel(profile, "Profile");
    m_username = new QLabel;
    m_username->setObjectName("Muted");
    profile->addWidget(m_username);
    profile->addSpacing(8);
    m_name = addField(profile, "Full name");
    m_major = addField(profile, "Major");
    m_profileMessage = makeMessageLabel();
    QPushButton* saveButton = new QPushButton("Save profile");
    saveButton->setObjectName("Primary");
    QHBoxLayout* saveRow = new QHBoxLayout;
    saveRow->addWidget(m_profileMessage, 1);
    saveRow->addWidget(saveButton);
    profile->addLayout(saveRow);

    QVBoxLayout* password;
    QFrame* passwordPanel = makePanel(password, "Change password");
    m_oldPassword = addField(password, "Current password", true);
    m_newPassword = addField(password, "New password", true);
    m_passwordMessage = makeMessageLabel();
    QPushButton* passwordButton = new QPushButton("Change password");
    QHBoxLayout* passwordRow = new QHBoxLayout;
    passwordRow->addWidget(m_passwordMessage, 1);
    passwordRow->addWidget(passwordButton);
    password->addLayout(passwordRow);

    QVBoxLayout* leftColumn = new QVBoxLayout;
    leftColumn->setSpacing(14);
    leftColumn->addWidget(profilePanel);
    leftColumn->addWidget(passwordPanel);
    leftColumn->addStretch();

    // ----- right column: clubs + events -----
    QVBoxLayout* clubs;
    QFrame* clubsPanel = makePanel(clubs, "Clubs you joined");
    m_clubs = new QListWidget;
    m_clubs->setSelectionMode(QAbstractItemView::NoSelection);
    clubs->addWidget(m_clubs);

    QVBoxLayout* events;
    QFrame* eventsPanel = makePanel(events, "Events you're going to");
    m_events = new QListWidget;
    m_events->setSelectionMode(QAbstractItemView::NoSelection);
    events->addWidget(m_events);

    QVBoxLayout* rightColumn = new QVBoxLayout;
    rightColumn->setSpacing(14);
    rightColumn->addWidget(clubsPanel, 1);
    rightColumn->addWidget(eventsPanel, 1);

    QHBoxLayout* columns = new QHBoxLayout;
    columns->setSpacing(14);
    columns->addLayout(leftColumn, 1);
    columns->addLayout(rightColumn, 1);
    layout->addLayout(columns, 1);

    connect(logOutButton, &QPushButton::clicked, this, &AccountPage::logOutRequested);
    connect(saveButton, &QPushButton::clicked, this, &AccountPage::saveProfile);
    connect(passwordButton, &QPushButton::clicked, this, &AccountPage::changePassword);

    refresh();
}

void AccountPage::refresh() {
    const User* user = m_data.currentUser();
    if (user == nullptr) {
        return;
    }
    m_username->setText("Signed in as @" + user->username);
    m_name->setText(user->name);
    m_major->setText(user->major);
    m_profileMessage->clear();
    m_passwordMessage->clear();

    m_clubs->clear();
    for (size_t i = 0; i < user->joinedClubs.size(); i++) {
        const Club* club = m_data.findClub(user->joinedClubs[i]);
        if (club != nullptr) {
            m_clubs->addItem(club->name + "\n" + club->meetingTime + ", " + club->room);
        }
    }
    if (m_clubs->count() == 0) {
        m_clubs->addItem("No clubs yet. Find some on the Clubs page.");
    }

    m_events->clear();
    for (size_t i = 0; i < user->events.size(); i++) {
        const Event* event = m_data.findEvent(user->events[i]);
        if (event != nullptr) {
            m_events->addItem(event->title + "\n" + niceDate(event->date) + ", " + event->time);
        }
    }
    if (m_events->count() == 0) {
        m_events->addItem("No RSVPs yet.");
    }
}

void AccountPage::saveProfile() {
    if (m_name->text().trimmed().isEmpty()) {
        showMessage(m_profileMessage, "Name can't be empty.", false);
        return;
    }
    m_data.updateProfile(m_name->text(), m_major->text());
    showMessage(m_profileMessage, "Saved.", true);
}

void AccountPage::changePassword() {
    QString error;
    if (m_data.changePassword(m_oldPassword->text(), m_newPassword->text(), error)) {
        showMessage(m_passwordMessage, "Password changed.", true);
        m_oldPassword->clear();
        m_newPassword->clear();
    } else {
        showMessage(m_passwordMessage, error, false);
    }
}
